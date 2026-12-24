"""High level gRPC helpers for TongSim capture cameras."""

from __future__ import annotations

from typing import Any

from tongsim.math import Transform
from tongsim_lite_protobuf import capture_pb2, capture_pb2_grpc, common_pb2

from .core import GrpcConnection
from .unary_api import _to_object_id
from .utils import proto_to_sdk, safe_async_rpc, sdk_to_proto

ObjectIdLike = bytes | str | dict

_JPEG_SOI = b"\xff\xd8\xff"


def _decode_jpeg_bgra(data: bytes) -> bytes:
    """Decode a JPEG payload back into the BGRA layout of raw captures."""
    try:
        import io

        import numpy as np
        from PIL import Image
    except ImportError as error:  # pragma: no cover - depends on environment
        raise RuntimeError(
            "decoding JPEG capture frames requires numpy and Pillow; create the "
            "camera with rgb_codec=CAPTURE_RGB_CODEC_NONE to receive raw pixels"
        ) from error
    rgb = np.asarray(Image.open(io.BytesIO(data)).convert("RGB"), dtype=np.uint8)
    bgra = np.empty((*rgb.shape[:2], 4), dtype=np.uint8)
    bgra[..., 0] = rgb[..., 2]
    bgra[..., 1] = rgb[..., 1]
    bgra[..., 2] = rgb[..., 0]
    bgra[..., 3] = 255
    return bgra.tobytes()


def _transform_to_proto(transform: Transform) -> common_pb2.Transform:
    return sdk_to_proto(transform)


def _dict_to_params(params: dict[str, Any]) -> capture_pb2.CaptureCameraParams:
    msg = capture_pb2.CaptureCameraParams()
    msg.width = int(params.get("width", msg.width))
    msg.height = int(params.get("height", msg.height))
    msg.fov_degrees = float(params.get("fov_degrees", msg.fov_degrees))
    msg.qps = float(params.get("qps", msg.qps))
    msg.enable_depth = bool(params.get("enable_depth", msg.enable_depth))
    if "color_source" in params:
        msg.color_source = int(params["color_source"])
    if "color_format" in params:
        msg.color_format = int(params["color_format"])
    msg.enable_post_process = bool(
        params.get("enable_post_process", msg.enable_post_process)
    )
    msg.enable_temporal_aa = bool(
        params.get("enable_temporal_aa", msg.enable_temporal_aa)
    )
    msg.depth_near = float(params.get("depth_near", msg.depth_near))
    msg.depth_far = float(params.get("depth_far", msg.depth_far))
    if "depth_mode" in params:
        msg.depth_mode = int(params["depth_mode"])
    msg.enable_instance_segmentation = bool(
        params.get("enable_instance_segmentation", msg.enable_instance_segmentation)
    )
    if "rgb_codec" in params:
        msg.rgb_codec = int(params["rgb_codec"])
    if "depth_codec" in params:
        msg.depth_codec = int(params["depth_codec"])
    msg.jpeg_quality = int(params.get("jpeg_quality", msg.jpeg_quality))
    if "performance" in params:
        _set_performance_params(msg.performance, params["performance"])
    return msg


def _set_performance_params(msg: capture_pb2.CapturePerformanceParams, performance: dict[str, Any]) -> None:
    import math

    for name, minimum, maximum in (
        ("lumen_surface_cache_scale", 0.5, 1.0),
        ("lumen_scene_lighting_quality", 0.25, 2.0),
        ("lumen_final_gather_quality", 0.25, 4.0),
        ("lumen_reflection_quality", 0.25, 2.0),
    ):
        if name in performance:
            value = float(performance[name])
            if not math.isfinite(value) or not minimum <= value <= maximum:
                raise ValueError(f"{name} must be in [{minimum}, {maximum}]")
            setattr(msg, name, value)
    for name in ("disable_motion_blur", "disable_depth_of_field", "gpu_bgra8_readback"):
        if name in performance:
            setattr(msg, name, bool(performance[name]))


def _frame_to_dict(frame: capture_pb2.CaptureFrame) -> dict[str, Any]:
    out: dict[str, Any] = {
        "camera_id": frame.camera_id.guid,
        "frame_id": frame.frame_id,
        "game_time": frame.game_time_seconds,
        "gpu_ready": frame.gpu_ready_timestamp,
        "width": frame.width,
        "height": frame.height,
        "color_readback_format": frame.color_readback_format,
        "world_pose": proto_to_sdk(frame.world_pose),
        "has_world_pose": frame.HasField("world_pose"),
        "has_intrinsics": frame.HasField("intrinsics"),
        "intrinsics": {
            "fx": frame.intrinsics.fx,
            "fy": frame.intrinsics.fy,
            "cx": frame.intrinsics.cx,
            "cy": frame.intrinsics.cy,
        },
        "has_color": frame.has_color,
        "has_depth": frame.has_depth,
        "has_instance": frame.has_instance,
        "depth_near": frame.depth_near,
        "depth_far": frame.depth_far,
        "depth_mode": frame.depth_mode,
        "visible_objects": [
            {
                "object_id": item.object.id.guid,
                "name": item.object.name,
                "class_path": item.object.class_path,
                "instance_id": item.instance_id,
                "pixel_count": item.pixel_count,
                "bbox": {
                    "min_x": item.bbox_min_x,
                    "min_y": item.bbox_min_y,
                    "max_x": item.bbox_max_x,
                    "max_y": item.bbox_max_y,
                },
                "distance_square": item.distance_square,
                "affordances": list(item.affordances),
            }
            for item in frame.visible_objects
        ],
    }
    if frame.has_color:
        color = frame.rgba8
        # Servers with rgb_codec=JPEG transport the color plane as JPEG bytes
        # (announced via the rgb_codec field, SOI marker as fallback); decode
        # so consumers keep seeing the raw BGRA layout.
        is_jpeg = frame.rgb_codec == capture_pb2.CAPTURE_RGB_CODEC_JPEG
        if not is_jpeg and color[:3] == _JPEG_SOI:
            is_jpeg = True
        if is_jpeg:
            color = _decode_jpeg_bgra(color)
        out["rgba8"] = color
        out["rgb_codec"] = (
            "jpeg" if is_jpeg else "raw"
        )
    if frame.has_depth:
        out["depth_r32"] = frame.depth_r32
    if frame.has_instance:
        out["instance_id_u32"] = frame.instance_id_u32
    if frame.HasField("timing"):
        timing = frame.timing
        out["timing"] = {
            "submit_to_view_ms": timing.submit_to_view_ms,
            "readback_wait_ms": timing.readback_wait_ms,
            "cpu_copy_ms": timing.cpu_copy_ms,
            "publish_queue_ms": timing.publish_queue_ms,
            "previous_shm_publish_ms": timing.previous_shm_publish_ms if timing.has_previous_shm_publish else None,
            "missed_capture_deadlines": timing.missed_capture_deadlines,
            "shm_publish_drops": timing.shm_publish_drops,
        }
    return out


class CaptureAPI:
    """Async helpers bridging gRPC capture service."""

    @staticmethod
    def shared_memory_stream(conn: GrpcConnection, camera_id: ObjectIdLike, **options):
        """Continuously receive raw frames on Linux, without per-frame RPCs.

        Use ``async with`` and ``async for``. UE and Python must share the same
        host /dev/shm namespace. Existing snapshot APIs remain independent.
        """
        from .shared_memory_capture import SharedMemoryCaptureStream

        return SharedMemoryCaptureStream(conn, camera_id, **options)

    @staticmethod
    @safe_async_rpc()
    async def list_cameras(conn: GrpcConnection) -> list[dict[str, Any]]:
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        resp = await stub.ListCaptureCameras(capture_pb2.ListCaptureCamerasRequest())
        out: list[dict[str, Any]] = []
        for desc in resp.cameras:
            item = {
                "camera": {
                    "id": desc.camera.id.guid,
                    "name": desc.camera.name,
                    "class_path": desc.camera.class_path,
                },
                "params": desc.params,
                "status": desc.status,
                "has_params": desc.HasField("params"),
                "has_status": desc.HasField("status"),
                "parent_actor": ({"id": desc.parent_actor.id.guid,
                                  "name": desc.parent_actor.name,
                                  "class_path": desc.parent_actor.class_path}
                                 if desc.HasField("parent_actor") else None),
                "parent_component": desc.parent_component,
                "capture_name": desc.capture_name,
                "shared_memory_streaming": desc.shared_memory_streaming,
            }
            out.append(item)
        return out

    @staticmethod
    @safe_async_rpc(default=None)
    async def create_camera(
        conn: GrpcConnection,
        *,
        transform: Transform,
        params: dict[str, Any],
        capture_name: str | None = None,
        attach_parent: ObjectIdLike | None = None,
        attach_socket: str = "",
        keep_world: bool = True,
    ) -> bytes | None:
        """Create a capture camera, optionally attached to an actor component.

        ``transform`` is the camera's initial world transform. ``keep_world``
        controls whether attachment preserves it or snaps to the attach target.
        """
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        req = capture_pb2.CreateCaptureCameraRequest()
        if capture_name:
            req.capture_name = capture_name
        req.world_transform.CopyFrom(_transform_to_proto(transform))
        req.params.CopyFrom(_dict_to_params(params))
        if attach_parent:
            req.attach_parent.CopyFrom(_to_object_id(attach_parent))
        req.attach_socket = attach_socket
        req.keep_world = keep_world
        resp = await stub.CreateCaptureCamera(req)
        return resp.camera.id.guid

    @staticmethod
    @safe_async_rpc(default=False)
    async def destroy_camera(
        conn: GrpcConnection,
        camera_id: ObjectIdLike,
        force_stop: bool = True,
    ) -> bool:
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        req = capture_pb2.DestroyCaptureCameraRequest(
            camera_id=_to_object_id(camera_id)
        )
        req.force_stop_capture = force_stop
        await stub.DestroyCaptureCamera(req)
        return True

    @staticmethod
    @safe_async_rpc(default=False)
    async def set_camera_pose(
        conn: GrpcConnection, camera_id: ObjectIdLike, transform: Transform
    ) -> bool:
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        req = capture_pb2.SetCaptureCameraPoseRequest(
            camera_id=_to_object_id(camera_id),
            world_transform=_transform_to_proto(transform),
        )
        await stub.SetCaptureCameraPose(req)
        return True

    @staticmethod
    @safe_async_rpc(default=False)
    async def update_camera_params(
        conn: GrpcConnection, camera_id: ObjectIdLike, params: dict[str, Any]
    ) -> bool:
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        req = capture_pb2.UpdateCaptureCameraParamsRequest(
            camera_id=_to_object_id(camera_id),
            params=_dict_to_params(params),
        )
        await stub.UpdateCaptureCameraParams(req)
        return True

    @staticmethod
    @safe_async_rpc(default=False)
    async def attach_camera(
        conn: GrpcConnection,
        camera_id: ObjectIdLike,
        parent_id: ObjectIdLike,
        socket_name: str = "",
        keep_world: bool = True,
    ) -> bool:
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        req = capture_pb2.AttachCaptureCameraRequest(
            camera_id=_to_object_id(camera_id),
            parent_actor_id=_to_object_id(parent_id),
            socket_name=socket_name,
            keep_world=keep_world,
        )
        await stub.AttachCaptureCamera(req)
        return True

    @staticmethod
    @safe_async_rpc(default=None)
    async def capture_snapshot(
        conn: GrpcConnection,
        camera_id: ObjectIdLike,
        *,
        include_color: bool = True,
        include_depth: bool = True,
        include_instance: bool = False,
        include_visible_objects: bool = False,
        timeout_seconds: float = 0.5,
    ) -> dict[str, Any] | None:
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        req = capture_pb2.CaptureSnapshotRequest(
            camera_id=_to_object_id(camera_id),
            include_color=include_color,
            include_depth=include_depth,
            include_instance=include_instance,
            include_visible_objects=include_visible_objects,
            timeout_seconds=timeout_seconds,
        )
        # The server-side frame timeout cannot fire while UE's game thread is
        # blocked. Bound the RPC as well so callers can stop or reconnect.
        resp = await stub.CaptureSnapshot(req, timeout=max(5.0, timeout_seconds + 1.0))
        return _frame_to_dict(resp)

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_status(
        conn: GrpcConnection, camera_id: ObjectIdLike
    ) -> dict[str, Any] | None:
        stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        req = capture_pb2.GetCaptureStatusRequest(camera_id=_to_object_id(camera_id))
        resp = await stub.GetCaptureStatus(req)
        return {
            "capturing": resp.status.capturing,
            "queue_count": resp.status.queue_count,
            "compressed_queue_count": resp.status.compressed_queue_count,
            "width": resp.status.width,
            "height": resp.status.height,
            "fov_degrees": resp.status.fov_degrees,
            "depth_mode": resp.status.depth_mode,
            "instance_segmentation_enabled": resp.status.instance_segmentation_enabled,
            "capture_on_movement": resp.status.capture_on_movement,
            "main_viewport_rendering_enabled": resp.status.main_viewport_rendering_enabled,
            "lumen_gi_enabled": resp.status.lumen_gi_enabled,
            "lumen_reflections_enabled": resp.status.lumen_reflections_enabled,
            "lumen_surface_cache_scale": resp.status.lumen_surface_cache_scale,
        }
