import asyncio
import time
from contextlib import contextmanager
from typing import Literal

import grpc

from tongsim.math import Transform, Vector3
from tongsim.type.rl_demo import RLDemoHandType, RLDemoOrientationMode
from tongsim_lite_protobuf.arena_pb2 import (
    DestroyActorInArenaRequest,
    DestroyArenaRequest,
    GetActorPoseLocalRequest,
    GetActorPoseLocalResponse,
    ListArenasRequest,
    ListArenasResponse,
    LoadArenaRequest,
    LoadArenaResponse,
    LocalToWorldRequest,
    LocalToWorldResponse,
    ResetArenaRequest,
    SetActorPoseLocalRequest,
    SetArenaVisibleRequest,
    SimpleMoveTowardsInArenaRequest,
    SimpleMoveTowardsInArenaResponse,
    SpawnActorInArenaRequest,
    SpawnActorInArenaResponse,
    WorldToLocalRequest,
    WorldToLocalResponse,
)
from tongsim_lite_protobuf.arena_pb2_grpc import ArenaServiceStub
from tongsim_lite_protobuf.common_pb2 import Empty
from tongsim_lite_protobuf.demo_rl_pb2 import (
    COLLISION_NO_COLLISION,
    COLLISION_PHYSICS_ONLY,
    COLLISION_QUERY_AND_PHYSICS,
    COLLISION_QUERY_ONLY,
    NavigateToLocationRequest,
    NavigateToLocationResponse,
    PickUpObjectRequest,
    PickUpObjectResponse,
    DropObjectRequest,
    DropObjectResponse,
    ActorState,
    BatchGetActorDataRequest,
    BatchMultiLineTraceByObjectRequest,
    BatchSetActorPhysicsRequest,
    BatchSingleLineTraceByObjectRequest,
    DemoRLState,
    DestroyActorRequest,
    ExecConsoleCommandRequest,
    ExecConsoleCommandResponse,
    GetActorStateRequest,
    GetActorStateResponse,
    GetActorTransformRequest,
    GetActorTransformResponse,
    GetStaticMeshBoundsRequest,
    GetStaticMeshBoundsResponse,
    QueryActorsByTagRequest,
    QueryNavigationPathRequest,
    QueryNavigationPathResponse,
    SampleNavigationPointRequest,
    SampleNavigationPointResponse,
    SetActorStaticMeshRequest,
    SetActorTransformRequest,
    SimpleMoveTowardsRequest,
    SimpleMoveTowardsResponse,
    SpawnActorRequest,
    SpawnActorResponse,
)
from tongsim_lite_protobuf.demo_rl_pb2_grpc import DemoRLServiceStub
from tongsim_lite_protobuf.object_pb2 import ObjectId
from tongsim_lite_protobuf.voxel_pb2 import QueryVoxelRequest, Voxel
from tongsim_lite_protobuf.voxel_pb2_grpc import VoxelServiceStub

from .core import GrpcConnection
from .utils import proto_to_sdk, safe_async_rpc, sdk_to_proto


@contextmanager
def _scene_rpc_context(method: str, **fields):
    """Keep the failed scene request identifiable without changing its RPC error."""
    started = time.perf_counter()
    try:
        yield
    except grpc.RpcError as error:
        error.tongsim_rpc_context = {
            "method": method,
            "elapsed_ms": round((time.perf_counter() - started) * 1000, 1),
            **fields,
        }
        raise


# --------------------------
# GUID helpers (UE FGuid LE)
# --------------------------


def _fguid_bytes_to_str(guid_bytes: bytes) -> str:
    """
    Convert Unreal FGuid (16 bytes; first 3 fields little-endian) to canonical
    GUID string: 8-4-4-4-12 uppercase hex.

    Layout (Windows/MS GUID):
      Data1[4] LE, Data2[2] LE, Data3[2] LE, Data4[8] BE(as-is)
    """
    if not guid_bytes:
        return ""
    if len(guid_bytes) != 16:
        return guid_bytes.hex().upper()

    d1 = guid_bytes[0:4][::-1]  # LE -> BE
    d2 = guid_bytes[4:6][::-1]
    d3 = guid_bytes[6:8][::-1]
    d4 = guid_bytes[8:10]  # as-is
    d5 = guid_bytes[10:16]  # as-is
    return f"{d1.hex()}-{d2.hex()}-{d3.hex()}-{d4.hex()}-{d5.hex()}".upper()


def _guid_str_to_fguid_bytes(guid_str: str) -> bytes:
    """
    Convert canonical GUID string (8-4-4-4-12) to Unreal FGuid bytes
    with first 3 fields little-endian.
    """
    if not guid_str:
        return b""
    s = guid_str.replace("-", "").strip()
    if len(s) != 32:
        # Try raw hex fallback
        try:
            b = bytes.fromhex(s)
            return b if len(b) == 16 else b""
        except Exception:
            return b""

    try:
        raw = bytes.fromhex(s)
        # raw = [Data1(4) | Data2(2) | Data3(2) | Data4(8)] all BE
        d1 = raw[0:4][::-1]  # -> LE
        d2 = raw[4:6][::-1]
        d3 = raw[6:8][::-1]
        d4 = raw[8:16]  # as-is
        return d1 + d2 + d3 + d4
    except Exception:
        return b""


def _to_object_id(actor_id: bytes | str | dict) -> ObjectId:
    """
    Build ObjectId from:
      - bytes (len==16, UE FGuid layout), or
      - canonical GUID str "XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX", or
      - dict {"guid": <bytes|str>}
    """
    if isinstance(actor_id, dict):
        actor_id = actor_id.get("guid", b"")

    oid = ObjectId()
    if isinstance(actor_id, bytes | bytearray):
        guid_bytes = bytes(actor_id)
    elif isinstance(actor_id, str):
        guid_bytes = _guid_str_to_fguid_bytes(actor_id)
    else:
        guid_bytes = b""

    if not guid_bytes or len(guid_bytes) != 16:
        raise ValueError("actor_id must be 16-byte FGuid or canonical GUID string.")

    oid.guid = guid_bytes
    return oid


def _actor_state_to_dict(actor: ActorState) -> dict:
    """将 proto 的 ActorState 转为 SDK 字典结构。"""
    return {
        "id": _fguid_bytes_to_str(actor.object_info.id.guid),
        "name": actor.object_info.name,
        "class_path": actor.object_info.class_path,
        "location": proto_to_sdk(actor.location),
        "unit_forward_vector": proto_to_sdk(actor.unit_forward_vector),
        "unit_right_vector": proto_to_sdk(actor.unit_right_vector),
        "bounding_box": {
            "min": proto_to_sdk(actor.bounding_box.min_vertex),
            "max": proto_to_sdk(actor.bounding_box.max_vertex),
        },
        "tag": actor.tag,
        "destroyed": bool(getattr(actor, "destroyed", False)),
        "current_speed": float(getattr(actor, "current_speed", 0.0)),
        "is_attached": bool(getattr(actor, "is_attached", False)),
    }


# --------------------------
# Public gRPC unary wrappers
# --------------------------


class UnaryAPI:
    """
    封装 DemoRLService 的 unary_unary 接口为 Python 方法。
    """

    @staticmethod
    async def batch_get_actor_data(
        conn: GrpcConnection, actor_ids: list[str] | tuple[str, ...], *,
        include_state: bool = True, include_transform: bool = False,
        timeout: float = 3.0,
    ) -> dict:
        """Read explicit IDs by map lookup; transport failures are never missing actors.

        IDs are deduplicated and split into batches of at most 256. Each batch
        has one simulation timestamp; multi-batch results report all timestamps.
        """
        ids = list(dict.fromkeys(actor_ids))
        if not ids or not (include_state or include_transform):
            raise ValueError("Request at least one actor ID and one data field")
        object_ids = [_to_object_id(actor_id) for actor_id in ids]
        stub = conn.get_stub(DemoRLServiceStub)
        actors, times = {}, []
        for offset in range(0, len(ids), 256):
            chunk = object_ids[offset:offset + 256]
            request = BatchGetActorDataRequest(actor_ids=chunk, include_state=include_state,
                                              include_transform=include_transform)
            with _scene_rpc_context("BatchGetActorData", actor_count=len(chunk), timeout_seconds=timeout):
                response = await stub.BatchGetActorData(request, timeout=timeout)
            if (len(response.actors) != len(chunk) or
                    any(item.actor_id != expected for item, expected in zip(response.actors, chunk, strict=True))):
                raise RuntimeError("BatchGetActorData returned missing or unordered results")
            times.append(float(response.simulation_time_seconds))
            for actor_id, item in zip(ids[offset:offset + 256], response.actors, strict=True):
                if item.found and ((include_state and not item.HasField("state")) or
                                    (include_transform and not item.HasField("transform"))):
                    raise RuntimeError("BatchGetActorData omitted requested actor data")
                actors[actor_id] = {
                    "found": item.found,
                    "state": _actor_state_to_dict(item.state) if item.found and include_state else None,
                    "transform": proto_to_sdk(item.transform) if item.found and include_transform else None,
                }
        return {"actors": actors, "simulation_time_seconds": times[0] if len(times) == 1 else None,
                "batch_simulation_times": times}

    @staticmethod
    @safe_async_rpc(default=[])
    async def query_info(conn: GrpcConnection) -> list[dict]:
        """
        获取当前 Demo RL 场景中所有 Actor 状态信息。

        Returns:
            list[dict]: 每个元素包含：
                {
                  "id": <GUID str>,
                  "name": str,
                  "class_path": str,
                  "location": {...},
                  "unit_forward_vector": {...},
                  "unit_right_vector": {...},
                  "bounding_box": {"min": {...}, "max": {...}},
                  "tag": str,
                }
        """
        stub = conn.get_stub(DemoRLServiceStub)
        resp: DemoRLState = await stub.QueryState(Empty(), timeout=2.0)

        result: list[dict] = []
        for index, actor in enumerate(resp.actor_states):
            # A large world may contain thousands of actors. Keep conversion
            # cooperative so capture, input and rendering can run between chunks.
            if index and index % 128 == 0:
                await asyncio.sleep(0)
            result.append(_actor_state_to_dict(actor))
        return result

    @staticmethod
    @safe_async_rpc(default=[])
    async def query_actors_by_tag(
        conn: GrpcConnection,
        tag: str,
        exact_match: bool = True,
        include_name_match: bool = False,
        limit: int = 1024,
        timeout: float = 2.0,
        include_component_tags: bool = False,
    ) -> list[dict]:
        """
        在服务端按 tag/name 查询 World 中的 Actor，避免 QueryState 全量返回大场景。
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = QueryActorsByTagRequest(
            tag=tag,
            exact_match=bool(exact_match),
            include_name_match=bool(include_name_match),
            limit=int(limit),
            include_component_tags=include_component_tags,
        )
        with _scene_rpc_context("QueryActorsByTag", tag=tag, timeout_seconds=timeout):
            resp: DemoRLState = await stub.QueryActorsByTag(req, timeout=timeout)
        return [_actor_state_to_dict(actor) for actor in resp.actor_states]

    @staticmethod
    @safe_async_rpc(default=False)
    async def reset_level(conn: GrpcConnection, timeout: float = 60.0) -> bool:
        """
        重置当前关卡。
        """
        stub = conn.get_stub(DemoRLServiceStub)
        await stub.ResetLevel(Empty(), timeout=timeout)
        return True

    @staticmethod
    @safe_async_rpc(default=(None, None))
    async def simple_move_towards(
        conn: GrpcConnection,
        target_location: Vector3,
        actor_id: bytes | str | dict,
        orientation_mode: RLDemoOrientationMode = RLDemoOrientationMode.ORIENTATION_KEEP_CURRENT,
        given_forward: Vector3 | None = None,
        timeout: float = 3600.0,
        speed_uu_per_sec: float = 300.0,
        tolerance_uu: float = 5.0,
    ) -> tuple[dict | None, dict | None]:
        """ """
        req = SimpleMoveTowardsRequest(
            actor_id=_to_object_id(actor_id),
            target_location=sdk_to_proto(target_location),
            orientation_mode=orientation_mode,
            speed_uu_per_sec=float(speed_uu_per_sec),
            tolerance_uu=float(tolerance_uu),
        )

        if (
            orientation_mode == RLDemoOrientationMode.ORIENTATION_GIVEN
            and given_forward is not None
        ):
            req.given_orientation.CopyFrom(sdk_to_proto(given_forward))

        stub = conn.get_stub(DemoRLServiceStub)
        resp: SimpleMoveTowardsResponse = await stub.SimpleMoveTowards(
            req, timeout=timeout
        )

        current_location = proto_to_sdk(resp.current_location)

        hit_result = None
        if resp.HasField("hit_result"):
            hit_result = {"hit_actor": (resp.hit_result.hit_actor)}

        return current_location, hit_result

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_actor_state(
        conn: GrpcConnection,
        actor_id: str,
        component_tag: str | None = None,
        *,
        missing_ok: bool = False,
    ) -> dict | None:
        """
        通过 ObjectId 获取 ActorState。

        missing_ok=True 时，对象或组件不存在返回 None，不打印异常堆栈。
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = GetActorStateRequest(actor_id=_to_object_id(actor_id))
        if component_tag:
            req.component_tag = component_tag
        try:
            with _scene_rpc_context(
                "GetActorState", actor_id=actor_id, timeout_seconds=2.0
            ):
                resp: GetActorStateResponse = await stub.GetActorState(req, timeout=2.0)
        except grpc.RpcError as exc:
            if missing_ok and exc.code() == grpc.StatusCode.NOT_FOUND:
                return None
            raise
        return _actor_state_to_dict(resp.actor_state)

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_actor_transform(
        conn: GrpcConnection,
        actor_id: str,
        component_tag: str | None = None,
        *,
        missing_ok: bool = False,
    ) -> Transform | None:
        """
        通过 ObjectId 获取 Transform。

        missing_ok=True 时，对象或组件不存在返回 None，不打印异常堆栈。
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = GetActorTransformRequest(actor_id=_to_object_id(actor_id))
        if component_tag:
            req.component_tag = component_tag
        try:
            resp: GetActorTransformResponse = await stub.GetActorTransform(
                req, timeout=2.0
            )
        except grpc.RpcError as exc:
            if missing_ok and exc.code() == grpc.StatusCode.NOT_FOUND:
                return None
            raise
        return proto_to_sdk(resp.transform)

    @staticmethod
    @safe_async_rpc(default=False)
    async def set_actor_transform(
        conn: GrpcConnection,
        actor_id: bytes | str | dict,
        transform: Transform,
        component_tag: str | None = None,
    ) -> bool:
        """
        设置 Actor 的 Transform（TeleportPhysics）。
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = SetActorTransformRequest(
            actor_id=_to_object_id(actor_id),
            transform=sdk_to_proto(transform),
        )
        if component_tag:
            req.component_tag = component_tag
        await stub.SetActorTransform(req, timeout=2.0)
        return True

    @staticmethod
    @safe_async_rpc(default=None)
    async def spawn_actor(
        conn: GrpcConnection,
        blueprint: str,
        transform: Transform,
        name: str | None = None,
        tags: list[str] | None = None,
        timeout: float = 5.0,
    ) -> dict | None:
        """
        Generate an Actor using its Blueprint defaults; tags do not control physics.
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = SpawnActorRequest(
            blueprint=blueprint,
            transform=sdk_to_proto(transform),
        )
        if name:
            req.name = name
        if tags:
            req.tags.extend(tags)

        resp: SpawnActorResponse = await stub.SpawnActor(req, timeout=timeout)
        ai = resp.actor
        return {
            "id": _fguid_bytes_to_str(ai.id.guid),
            "name": ai.name,
            "class_path": ai.class_path,
        }

    @staticmethod
    @safe_async_rpc(default=None, raise_on_error=True)
    async def get_static_mesh_bounds(
        conn: GrpcConnection,
        static_mesh_path: str,
        timeout: float = 5.0,
    ) -> tuple[Vector3, Vector3]:
        """Read an asset's local bounds before spawning an actor."""
        stub = conn.get_stub(DemoRLServiceStub)
        response: GetStaticMeshBoundsResponse = await stub.GetStaticMeshBounds(
            GetStaticMeshBoundsRequest(static_mesh_path=static_mesh_path),
            timeout=timeout,
        )
        bounds = response.local_bounds
        return (
            Vector3(bounds.min_vertex.x, bounds.min_vertex.y, bounds.min_vertex.z),
            Vector3(bounds.max_vertex.x, bounds.max_vertex.y, bounds.max_vertex.z),
        )

    @staticmethod
    @safe_async_rpc(default=False, raise_on_error=True)
    async def batch_set_actor_physics(
        conn: GrpcConnection,
        actor_ids: list[bytes | str | dict],
        *,
        collision_mode: Literal[
            "no_collision", "query_only", "physics_only", "query_and_physics"
        ],
        simulate_physics: bool = False,
        enable_gravity: bool = False,
        use_ccd: bool = False,
        free_rotation: bool = False,
        timeout: float = 5.0,
    ) -> bool:
        """Initialize root mesh physics after the batch has finished spawning.

        ``free_rotation=True`` unlocks rotation on all three axes; ``False``
        locks all three axes at the current pose, overriding existing rotation
        constraints. Meshes, materials, and per-axis translation locks are kept.
        """
        modes = {
            "no_collision": COLLISION_NO_COLLISION,
            "query_only": COLLISION_QUERY_ONLY,
            "physics_only": COLLISION_PHYSICS_ONLY,
            "query_and_physics": COLLISION_QUERY_AND_PHYSICS,
        }
        if collision_mode not in modes:
            raise ValueError(f"Unknown collision mode: {collision_mode}")
        if simulate_physics and collision_mode not in (
            "physics_only",
            "query_and_physics",
        ):
            raise ValueError("Physics simulation requires a physics collision mode")
        if not actor_ids:
            return True
        stub = conn.get_stub(DemoRLServiceStub)
        await stub.BatchSetActorPhysics(
            BatchSetActorPhysicsRequest(
                actor_ids=[_to_object_id(actor_id) for actor_id in actor_ids],
                simulate_physics=simulate_physics,
                enable_gravity=enable_gravity,
                use_ccd=use_ccd,
                free_rotation=free_rotation,
                collision_mode=modes[collision_mode],
            ),
            timeout=timeout,
        )
        return True

    @staticmethod
    @safe_async_rpc(default=False, raise_on_error=True)
    async def set_actor_static_mesh(
        conn: GrpcConnection,
        actor_id: bytes | str | dict,
        static_mesh_path: str,
        component_name: str | None = None,
        timeout: float = 5.0,
        add_sale_stickers: bool = False,
    ) -> bool:
        """Replace a static mesh without applying task physics configuration."""
        stub = conn.get_stub(DemoRLServiceStub)
        req = SetActorStaticMeshRequest(
            actor_id=_to_object_id(actor_id),
            static_mesh_path=static_mesh_path,
            add_sale_stickers=add_sale_stickers,
        )
        if component_name:
            req.component_name = component_name
        response = await stub.SetActorStaticMesh(req, timeout=timeout)
        if add_sale_stickers and not response.sale_stickers_applied:
            raise RuntimeError(
                "Unreal Editor did not apply SALE stickers; restart the Editor "
                "to load the rebuilt TongSimProto module."
            )
        return True

    @staticmethod
    @safe_async_rpc(default=None)
    async def query_voxel(
        conn: GrpcConnection,
        transform: Transform,
        voxel_num_x: int,
        voxel_num_y: int,
        voxel_num_z: int,
        box_extent: Vector3,
        actors_to_ignore: list[str] | None = None,
        timeout: float = 5.0,
    ) -> bytes:
        """
        TODO:
        """
        if actors_to_ignore is None:
            actors_to_ignore = []

        stub = conn.get_stub(VoxelServiceStub)
        req = QueryVoxelRequest(
            transform=sdk_to_proto(transform),
            voxel_num_x=voxel_num_x,
            voxel_num_y=voxel_num_y,
            voxel_num_z=voxel_num_z,
            extent=sdk_to_proto(box_extent),
            ActorsToIgnore=[_to_object_id(actor_id) for actor_id in actors_to_ignore],
        )
        resp: Voxel = await stub.QueryVoxel(req, timeout=2.0)
        return resp.voxel_buffer

    @staticmethod
    @safe_async_rpc(default=False)
    async def exec_console_command(
        conn: GrpcConnection,
        command: str,
        write_to_log: bool = True,
        timeout: float = 2.0,
    ) -> bool:
        """
        执行 UE 控制台命令（如 'stat fps'、'r.Streaming.PoolSize 4000' 等）。

        Returns:
            bool: 是否提交成功（无法返回控制台输出文本）。
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = ExecConsoleCommandRequest(command=command, write_to_log=write_to_log)
        resp: ExecConsoleCommandResponse = await stub.ExecConsoleCommand(
            req, timeout=timeout
        )
        return bool(resp.success)

    @staticmethod
    @safe_async_rpc(default=None)
    async def query_navigation_path(
        conn: GrpcConnection,
        start: Vector3,
        end: Vector3,
        allow_partial: bool = True,
        require_navigable_end_location: bool = False,
        cost_limit: float | None = None,
        timeout: float = 2.0,
    ) -> dict | None:
        """
        查询从 start 到 end 的导航路径。

        TODO:

        Returns:
            dict: Path data.
                points (list[Vector3]): Path points in world space.
                is_partial (bool): Whether the path is partial.
                path_cost (float): Engine-computed path cost.
                path_length (float): Total path length.
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = QueryNavigationPathRequest(
            start=sdk_to_proto(start),
            end=sdk_to_proto(end),
            allow_partial=allow_partial,
            require_navigable_end_location=require_navigable_end_location,
        )
        if cost_limit is not None and cost_limit > 0:
            req.cost_limit = float(cost_limit)

        try:
            resp: QueryNavigationPathResponse = await stub.QueryNavigationPath(
                req, timeout=timeout
            )
        except grpc.aio.AioRpcError as exc:
            if exc.code() == grpc.StatusCode.NOT_FOUND:
                return None
            raise
        return {
            "points": [proto_to_sdk(p) for p in resp.path_points],
            "is_partial": bool(resp.is_partial),
            "path_cost": float(resp.path_cost) if hasattr(resp, "path_cost") else 0.0,
            "path_length": float(resp.path_length)
            if hasattr(resp, "path_length")
            else 0.0,
        }

    @staticmethod
    @safe_async_rpc(default=None)
    async def sample_navigation_point(
        conn: GrpcConnection,
        center: Vector3,
        radius: float,
        query_extent: Vector3 | None = None,
        reachable_from_center: bool = False,
        timeout: float = 2.0,
    ) -> Vector3 | None:
        """
        在 NavMesh 上随机采样一个可导航点。

        Args:
            center: 采样中心点，世界坐标。
            radius: 采样半径，单位为 Unreal Unit。
            query_extent: 可选投影范围。None 时由服务器使用默认范围。
            reachable_from_center: true 时使用 UE 的 GetRandomReachablePointInRadius；
                false 时使用 GetRandomPointInNavigableRadius。
            timeout: RPC timeout.

        Returns:
            Vector3 | None: 采样到的世界坐标点。
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = SampleNavigationPointRequest(
            center=sdk_to_proto(center),
            radius=float(radius),
            reachable_from_center=bool(reachable_from_center),
        )
        if query_extent is not None:
            req.query_extent.CopyFrom(sdk_to_proto(query_extent))

        resp: SampleNavigationPointResponse = await stub.SampleNavigationPoint(
            req, timeout=timeout
        )
        return proto_to_sdk(resp.location)

    # =========================
    # ArenaService (multi-level)
    # =========================

    @staticmethod
    @safe_async_rpc(default="")
    async def load_arena(
        conn: GrpcConnection,
        level_asset_path: str,
        anchor: Transform,
        make_visible: bool = True,
    ) -> str:
        """
        动态加载一个 Level（Arena 实例），并返回 arena_id（GUID 字符串）。
        """
        stub = conn.get_stub(ArenaServiceStub)
        req = LoadArenaRequest(
            level_asset_path=level_asset_path,
            anchor=sdk_to_proto(anchor),
            make_visible=make_visible,
        )
        resp: LoadArenaResponse = await stub.LoadArena(req, timeout=10.0)
        # arena_id.id.guid: bytes(16, UE FGuid LE)
        return _fguid_bytes_to_str(resp.arena_id.guid)

    @staticmethod
    @safe_async_rpc(default=False)
    async def destroy_arena(conn: GrpcConnection, arena_id: str) -> bool:
        """
        销毁指定 Arena 实例。
        """
        stub = conn.get_stub(ArenaServiceStub)
        await stub.DestroyArena(
            DestroyArenaRequest(arena_id=_to_object_id(arena_id)), timeout=5.0
        )
        return True

    @staticmethod
    @safe_async_rpc(default=False)
    async def reset_arena(conn: GrpcConnection, arena_id: str) -> bool:
        """
        重置指定 Arena
        """
        stub = conn.get_stub(ArenaServiceStub)
        await stub.ResetArena(
            ResetArenaRequest(arena_id=_to_object_id(arena_id)), timeout=30.0
        )
        return True

    @staticmethod
    @safe_async_rpc(default=False)
    async def set_arena_visible(
        conn: GrpcConnection, arena_id: str, visible: bool
    ) -> bool:
        """
        设置 Arena 可见性。
        """
        stub = conn.get_stub(ArenaServiceStub)
        await stub.SetArenaVisible(
            SetArenaVisibleRequest(arena_id=_to_object_id(arena_id), visible=visible),
            timeout=2.0,
        )
        return True

    @staticmethod
    @safe_async_rpc(default=[])
    async def list_arenas(conn: GrpcConnection) -> list[dict]:
        """
        列出当前所有 Arena 实例（包含资源、锚点、可见/加载状态、Actor 数等）。
        """
        stub = conn.get_stub(ArenaServiceStub)
        resp: ListArenasResponse = await stub.ListArenas(
            ListArenasRequest(), timeout=2.0
        )
        out: list[dict] = []
        for a in resp.arenas:
            out.append(
                {
                    "id": _fguid_bytes_to_str(a.arena_id.guid),
                    "asset_path": a.asset_path,
                    "anchor": proto_to_sdk(a.anchor),
                    "is_loaded": bool(a.is_loaded),
                    "is_visible": bool(a.is_visible),
                    "num_actors": int(a.num_actors),
                }
            )
        return out

    @staticmethod
    @safe_async_rpc(default=None)
    async def spawn_actor_in_arena(
        conn: GrpcConnection,
        arena_id: str,
        class_path: str,
        local_transform: Transform,
        timeout: float = 5.0,
    ) -> dict | None:
        """
        在指定 Arena 的局部坐标系下生成一个 Actor（蓝图/类路径）。
        返回 {"id","name","class_path"}。
        """
        stub = conn.get_stub(ArenaServiceStub)
        req = SpawnActorInArenaRequest(
            arena_id=_to_object_id(arena_id),
            class_path=class_path,
            local_transform=sdk_to_proto(local_transform),
        )
        resp: SpawnActorInArenaResponse = await stub.SpawnActorInArena(
            req, timeout=timeout
        )
        ai = resp.actor
        return {
            "id": _fguid_bytes_to_str(ai.id.guid),
            "name": ai.name,
            "class_path": ai.class_path,
        }

    @staticmethod
    @safe_async_rpc(default=False)
    async def set_actor_pose_local(
        conn: GrpcConnection,
        arena_id: str,
        actor_id: str,
        local_transform: Transform,
        reset_physics: bool = True,
    ) -> bool:
        """
        将 `actor_id` 放到该 Arena 的局部 Transform（内部转换为世界坐标并 Teleport）。
        """
        stub = conn.get_stub(ArenaServiceStub)
        await stub.SetActorPoseLocal(
            SetActorPoseLocalRequest(
                arena_id=_to_object_id(arena_id),
                actor_id=_to_object_id(actor_id),
                local_transform=sdk_to_proto(local_transform),
                reset_physics=reset_physics,
            ),
            timeout=2.0,
        )
        return True

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_actor_pose_local(
        conn: GrpcConnection, arena_id: str, actor_id: str
    ) -> Transform | None:
        """
        读取 `actor_id` 在该 Arena 局部坐标系下的 Transform。
        """
        stub = conn.get_stub(ArenaServiceStub)
        resp: GetActorPoseLocalResponse = await stub.GetActorPoseLocal(
            GetActorPoseLocalRequest(
                arena_id=_to_object_id(arena_id),
                actor_id=_to_object_id(actor_id),
            ),
            timeout=2.0,
        )
        return proto_to_sdk(resp.local_transform)

    @staticmethod
    @safe_async_rpc(default=None)
    async def local_to_world(
        conn: GrpcConnection, arena_id: str, local_transform: Transform
    ) -> Transform | None:
        """
        将 Arena 局部 Transform 转为世界 Transform。
        """
        stub = conn.get_stub(ArenaServiceStub)
        resp: LocalToWorldResponse = await stub.LocalToWorld(
            LocalToWorldRequest(
                arena_id=_to_object_id(arena_id),
                local=sdk_to_proto(local_transform),
            ),
            timeout=2.0,
        )
        return proto_to_sdk(resp.world)

    @staticmethod
    @safe_async_rpc(default=None)
    async def world_to_local(
        conn: GrpcConnection, arena_id: str, world_transform: Transform
    ) -> Transform | None:
        """
        将世界 Transform 转为 Arena 局部 Transform。
        """
        stub = conn.get_stub(ArenaServiceStub)
        resp: WorldToLocalResponse = await stub.WorldToLocal(
            WorldToLocalRequest(
                arena_id=_to_object_id(arena_id),
                world=sdk_to_proto(world_transform),
            ),
            timeout=2.0,
        )
        return proto_to_sdk(resp.local)

    @staticmethod
    @safe_async_rpc(default=False)
    async def destroy_actor(
        conn: GrpcConnection, actor_id: bytes | str | dict, *, missing_ok: bool = False
    ) -> bool:
        """Destroy an actor; missing_ok treats an already missing actor as success."""
        stub = conn.get_stub(DemoRLServiceStub)
        req = DestroyActorRequest(actor_id=_to_object_id(actor_id))
        try:
            await stub.DestroyActor(req, timeout=2.0)
        except grpc.RpcError as exc:
            if missing_ok and exc.code() == grpc.StatusCode.NOT_FOUND:
                return True
            raise
        return True

    # Arena —— Load/Reset/Destroy 现在为“延迟返回”，但对 SDK 来说依然是 await 即可
    # （因服务端改 Reactor 实现，接口签名与返回值未变，ID 也保持不变，无需修改）

    @staticmethod
    @safe_async_rpc(default=False)
    async def arena_destroy_actor(
        conn: GrpcConnection, arena_id: str, actor_id: str
    ) -> bool:
        stub = conn.get_stub(ArenaServiceStub)
        req = DestroyActorInArenaRequest(
            arena_id=_to_object_id(arena_id), actor_id=_to_object_id(actor_id)
        )
        await stub.DestroyActorInArena(req, timeout=2.0)
        return True

    @staticmethod
    @safe_async_rpc(default=(None, None))
    async def arena_simple_move_towards(
        conn: GrpcConnection,
        arena_id: str,
        target_local_location: Vector3,
        orientation_mode: int = 0,  # 0 KEEP_CURRENT, 1 FACE_MOVEMENT, 2 GIVEN
        given_forward: Vector3 | None = None,
        timeout: float = 3600.0,
    ) -> tuple[dict | None, dict | None]:
        stub = conn.get_stub(ArenaServiceStub)
        req = SimpleMoveTowardsInArenaRequest(
            arena_id=_to_object_id(arena_id),
            target_local_location=sdk_to_proto(target_local_location),
            orientation_mode=orientation_mode,
        )
        if orientation_mode == 2 and given_forward is not None:
            req.given_forward.CopyFrom(sdk_to_proto(given_forward))

        resp: SimpleMoveTowardsInArenaResponse = await stub.SimpleMoveTowardsInArena(
            req, timeout=timeout
        )
        current_location = proto_to_sdk(resp.current_location)
        hit_result = (
            {"hit_actor": resp.hit_result.hit_actor}
            if resp.HasField("hit_result")
            else None
        )
        return current_location, hit_result

    @staticmethod
    @safe_async_rpc(default=[])
    async def single_line_trace_by_object(
        conn: GrpcConnection,
        jobs: list[dict],
        timeout: float = 5.0,
    ) -> list[dict]:
        """
        批量 SingleLineTraceByObject（每条线返回 0/1 次命中）。
        jobs: [
        {
            "start": Vector3, "end": Vector3,
            "object_types": [CollisionObjectType.OBJECT_WORLD_STATIC, ...],
            "trace_complex": bool | None,
            "actors_to_ignore": [actor_id, ...] | None,
        },
        ...
        ]
        """
        req = BatchSingleLineTraceByObjectRequest()
        for j in jobs:
            job = req.jobs.add()
            job.start.CopyFrom(sdk_to_proto(j["start"]))
            job.end.CopyFrom(sdk_to_proto(j["end"]))
            for ot in j.get("object_types", []):
                job.object_types.append(int(ot))
            if "trace_complex" in j and j["trace_complex"] is not None:
                job.trace_complex = bool(j["trace_complex"])
            for ig in j.get("actors_to_ignore", []) or []:
                job.actors_to_ignore.add().CopyFrom(_to_object_id(ig))

        stub = conn.get_stub(DemoRLServiceStub)
        resp = await stub.BatchSingleLineTraceByObject(req, timeout=timeout)

        out: list[dict] = []
        for r in resp.results:
            item = {
                "job_index": int(r.job_index),
                "blocking_hit": bool(r.blocking_hit),
                "distance": float(r.distance),
                "impact_point": proto_to_sdk(r.impact_point),
            }
            if r.HasField("actor_state"):
                item["actor_state"] = _actor_state_to_dict(r.actor_state)
            out.append(item)
        return out

    @staticmethod
    @safe_async_rpc(default=[])
    async def multi_line_trace_by_object(
        conn: GrpcConnection,
        jobs: list[dict],
        timeout: float = 5.0,
        *,
        enable_debug_draw: bool = False,
    ) -> list[dict]:
        """
        批量 MultiLineTraceByObject（每条线返回 0..N 次阻挡命中；已按距离升序）。
        jobs: [
        {
            "start": Vector3, "end": Vector3,
            "object_types": [CollisionObjectType.OBJECT_WORLD_STATIC, ...],
            "trace_complex": bool | None,
            "actors_to_ignore": [actor_id, ...] | None,
        },
        ...
        ]
        enable_debug_draw: 是否在 UE 中进行 Debug Draw

        Returns:
            list[dict]: One result per job with the following fields:
                job_index (int): Index of the job in input list.
                hits (list[dict]): Hit records with keys:
                    distance (float)
                    impact_point (Vector3)
                    impact_normal (Vector3)
                    actor_state (dict | None)
        """
        req = BatchMultiLineTraceByObjectRequest()
        req.enable_debug_draw = bool(enable_debug_draw)
        for j in jobs:
            job = req.jobs.add()
            job.start.CopyFrom(sdk_to_proto(j["start"]))
            job.end.CopyFrom(sdk_to_proto(j["end"]))
            for ot in j.get("object_types", []):
                job.object_types.append(int(ot))
            if "trace_complex" in j and j["trace_complex"] is not None:
                job.trace_complex = bool(j["trace_complex"])
            for ig in j.get("actors_to_ignore", []) or []:
                job.actors_to_ignore.add().CopyFrom(_to_object_id(ig))

        stub = conn.get_stub(DemoRLServiceStub)
        resp = await stub.BatchMultiLineTraceByObject(req, timeout=timeout)

        out: list[dict] = []
        for r in resp.results:
            item = {"job_index": int(r.job_index), "hits": []}
            for h in r.hits:
                hit = {
                    "distance": float(h.distance),
                    "impact_point": proto_to_sdk(h.impact_point),
                    "impact_normal": proto_to_sdk(h.impact_normal),
                }
                if hasattr(h, "actor_state") and h.HasField("actor_state"):
                    hit["actor_state"] = _actor_state_to_dict(h.actor_state)
                item["hits"].append(hit)
            out.append(item)
        return out

    @staticmethod
    @safe_async_rpc(default=None)
    async def navigate_to_location(
        conn: GrpcConnection,
        actor_id: bytes | str | dict,
        target_location: Vector3,
        accept_radius: float,
        allow_partial: bool = True,
        speed_uu_per_sec: float | None = None,
        timeout: float = 3600.0,
    ) -> dict | None:
        """
        Navigate a Character to a location using UE NavMesh (server-side async Reactor).

        Returns:
            dict: ``success``, ``message``, ``final_location`` and ``is_partial``.
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = NavigateToLocationRequest(
            actor_id=_to_object_id(actor_id),
            target_location=sdk_to_proto(target_location),
            accept_radius=float(accept_radius),
            allow_partial=bool(allow_partial),
        )
        if speed_uu_per_sec is not None:
            req.speed_uu_per_sec = float(speed_uu_per_sec)
        resp: NavigateToLocationResponse = await stub.NavigateToLocation(
            req, timeout=timeout
        )
        return {
            "success": bool(resp.success),
            "message": str(resp.message),
            "final_location": proto_to_sdk(resp.final_location),
            "is_partial": bool(resp.is_partial),
        }


    @staticmethod
    @safe_async_rpc(default={"success": False, "message": ""})
    async def pick_up_object(
        conn: GrpcConnection,
        actor_id: bytes | str | dict,
        target_object_id: bytes | str | dict,
        target_object_location: Vector3 | None = None,
        hand: RLDemoHandType = RLDemoHandType.HAND_RIGHT,
        timeout: float = 5.0,
    ) -> dict:
        """
        Request the UE server to pick up the specified target actor.
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = PickUpObjectRequest(
            actor_id=_to_object_id(actor_id),
            hand=int(hand),
            target_object_id=_to_object_id(target_object_id),
        )
        if target_object_location is not None:
            req.target_object_location.CopyFrom(sdk_to_proto(target_object_location))
        resp: PickUpObjectResponse = await stub.PickUpObject(req, timeout=timeout)
        return {"success": bool(resp.success), "message": str(resp.message)}


    @staticmethod
    @safe_async_rpc(default={"success": False, "message": ""})
    async def drop_object(
        conn: GrpcConnection,
        actor_id: bytes | str | dict,
        target_drop_location: Vector3,
        hand: RLDemoHandType = RLDemoHandType.HAND_RIGHT,
        enable_physics: bool = False,
        timeout: float = 5.0,
    ) -> dict:
        """
        Request the UE server to drop an object (placeholder Reactor endpoint).
        """
        stub = conn.get_stub(DemoRLServiceStub)
        req = DropObjectRequest(
            actor_id=_to_object_id(actor_id),
            hand=int(hand),
            target_drop_location=sdk_to_proto(target_drop_location),
            enable_physics=bool(enable_physics),
        )
        resp: DropObjectResponse = await stub.DropObject(req, timeout=timeout)
        return {"success": bool(resp.success), "message": str(resp.message)}
