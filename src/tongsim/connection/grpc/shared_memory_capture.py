"""Linux same-host camera stream; RPC carries control, mmap carries raw pixels.

The reader copies planes under a nonblocking process-shared file lock. Returned
bytes own their storage: rendering, click selection and asynchronous tasks may
retain frames safely after the producer reuses its three slots.
"""

from __future__ import annotations

import asyncio
import contextlib
import mmap
import os
import re
import stat
import struct
import sys
import time
from pathlib import Path
from typing import Any

from tongsim_lite_protobuf import capture_pb2, capture_pb2_grpc

from .core import GrpcConnection
from .unary_api import _to_object_id

if sys.platform == "linux":
    import fcntl

_HEADER = struct.Struct("<8sIIQQII24x")
_SLOT = struct.Struct("<QIIII40x")
_MAX_MAPPING = 512 * 1024 * 1024


class SharedMemoryFrameReader:
    """Own a read-only mapping. Never expose a view which UE could overwrite."""

    def __init__(self, descriptor: capture_pb2.SharedMemoryCaptureDescriptor):
        if sys.platform != "linux":
            raise RuntimeError("Shared-memory capture requires Linux; use --image-transport grpc")
        session = descriptor.session_id
        if not re.fullmatch(r"[0-9a-fA-F]{32}", session):
            raise ValueError("Invalid shared capture session ID")
        if descriptor.path != f"/dev/shm/tongsim_capture_{session}":
            raise ValueError("Unexpected shared capture mapping path")
        if descriptor.layout_version != 1 or not _HEADER.size <= descriptor.mapped_size <= _MAX_MAPPING:
            raise ValueError("Unsupported shared capture layout or size")
        self.sequence = 0
        self.skipped_frames = 0
        self._fd = os.open(descriptor.path, os.O_RDONLY | os.O_CLOEXEC | os.O_NOFOLLOW)
        try:
            info = os.fstat(self._fd)
            if not stat.S_ISREG(info.st_mode) or info.st_uid != os.getuid() or info.st_size != descriptor.mapped_size:
                raise ValueError("Shared capture mapping owner, type or size mismatch")
            self._mapping = mmap.mmap(self._fd, info.st_size, access=mmap.ACCESS_READ)
        except BaseException:
            os.close(self._fd)
            raise

    def close(self) -> None:
        self._mapping.close()
        os.close(self._fd)

    def read_latest(self) -> dict[str, Any] | None:  # noqa: C901 - validate before accessing shared offsets
        try:
            fcntl.flock(self._fd, fcntl.LOCK_SH | fcntl.LOCK_NB)
        except BlockingIOError:
            return None
        try:
            magic, version, count, slot_bytes, sequence, index, closed = _HEADER.unpack_from(self._mapping)
            if magic != b"TSCSHM01" or version != 1 or count != 3:
                raise ValueError("Invalid shared capture header")
            if closed:
                raise ConnectionError("Shared capture stream stopped")
            if slot_bytes < _SLOT.size or _HEADER.size + count * slot_bytes != len(self._mapping) or index >= count:
                raise ValueError("Invalid shared capture ring dimensions")
            if sequence == 0 or sequence == self.sequence:
                return None
            if sequence < self.sequence:
                raise ConnectionError("Shared capture sequence moved backwards")
            offset = _HEADER.size + index * slot_bytes
            frame_id, metadata_len, color_len, depth_len, instance_len = _SLOT.unpack_from(self._mapping, offset)
            if metadata_len > 4096 or _SLOT.size + metadata_len + color_len + depth_len + instance_len > slot_bytes:
                raise ValueError("Shared capture payload exceeds slot")
            cursor = offset + _SLOT.size
            metadata = self._mapping[cursor : cursor + metadata_len]
            cursor += metadata_len
            color = self._mapping[cursor : cursor + color_len]
            cursor += color_len
            depth = self._mapping[cursor : cursor + depth_len]
            cursor += depth_len
            instance = self._mapping[cursor : cursor + instance_len]
        finally:
            fcntl.flock(self._fd, fcntl.LOCK_UN)

        frame = capture_pb2.CaptureFrame.FromString(metadata)
        pixels = frame.width * frame.height
        if (
            frame.frame_id != frame_id
            or pixels <= 0
            or not frame.has_color
            or color_len != pixels * 4
            or depth_len != (pixels * 4 if frame.has_depth else 0)
            or instance_len != (pixels * 4 if frame.has_instance else 0)
            or frame.rgb_codec != capture_pb2.CAPTURE_RGB_CODEC_NONE
        ):
            raise ValueError("Shared capture frame/plane mismatch")
        # Only the small metadata message is protobuf encoded. Avoid copying
        # megapixel arrays into another protobuf object on the Python side.
        from .capture_api import _frame_to_dict

        result = _frame_to_dict(frame)
        result["rgba8"] = color
        if frame.has_depth:
            result["depth_r32"] = depth
        if frame.has_instance:
            result["instance_id_u32"] = instance
        self.skipped_frames += max(0, sequence - self.sequence - 1) if self.sequence else 0
        self.sequence = sequence
        result["stream_sequence"] = sequence
        result["skipped_frames"] = self.skipped_frames
        return result


async def read_shared_camera_frame(
    camera_id: Any, *, timeout: float = 5.0,
    require_depth: bool = False, require_instance: bool = False,
) -> dict[str, Any]:
    """Read a new frame from an existing viewer stream without owning its lease.

    Discard the first observed frame so retained pixels from before this call
    cannot be mistaken for a fresh observation after movement.
    """
    wanted = _to_object_id(camera_id).guid
    deadline = time.monotonic() + timeout
    readers: dict[Path, tuple[SharedMemoryFrameReader, bool]] = {}
    try:
        while time.monotonic() < deadline:
            for path in Path("/dev/shm").glob("tongsim_capture_*"):
                if path not in readers:
                    try:
                        descriptor = capture_pb2.SharedMemoryCaptureDescriptor(
                            session_id=path.name.removeprefix("tongsim_capture_"),
                            path=str(path), mapped_size=path.stat().st_size,
                            layout_version=1,
                        )
                        readers[path] = (SharedMemoryFrameReader(descriptor), False)
                    except (OSError, ValueError):
                        continue
                reader, observed = readers[path]
                try:
                    frame = reader.read_latest()
                except (ConnectionError, OSError, ValueError):
                    reader.close()
                    del readers[path]
                    continue
                if frame and frame["camera_id"] == wanted:
                    readers[path] = (reader, True)
                    if (
                        observed and frame.get("has_color")
                        and (not require_depth or frame.get("has_depth"))
                        and (not require_instance or frame.get("has_instance"))
                    ):
                        return frame
            await asyncio.sleep(0.005)
        raise TimeoutError("No fresh shared-memory frame with the required planes for this camera")
    finally:
        for reader, _ in readers.values():
            reader.close()


class SharedMemoryCaptureStream:
    """Async context/iterator with a 15-second server lease, renewed every 3s."""

    def __init__(
        self,
        conn: GrpcConnection,
        camera_id: Any,
        *,
        fps: float = 30.0,
        include_depth: bool = True,
        include_instance: bool = False,
        timeout_seconds: float = 5.0,
        suppress_main_viewport: bool = False,
        schedule_clock: str = "wall",
        instance_fps: float = 0.0,
    ):
        if not 0 < fps <= 120 or not 0 < timeout_seconds < float("inf"):
            raise ValueError("Require fps in (0,120] and finite positive frame timeout")
        if schedule_clock not in ("wall", "simulation"):
            raise ValueError("schedule_clock must be 'wall' or 'simulation'")
        if not 0 <= instance_fps <= 120:
            raise ValueError("instance_fps must be finite and in [0,120]")
        self._stub = conn.get_stub(capture_pb2_grpc.CaptureServiceStub)
        self._request = capture_pb2.StartSharedMemoryCaptureRequest(
            camera_id=_to_object_id(camera_id), fps=fps,
            include_depth=include_depth, include_instance=include_instance,
            suppress_main_viewport=suppress_main_viewport,
            schedule_by_game_time=schedule_clock == "simulation",
            instance_fps=instance_fps,
        )
        self._timeout = timeout_seconds
        self._poll_interval = min(0.01, 0.25 / fps)
        self._session: capture_pb2.SharedMemoryCaptureSessionRequest | None = None
        self._reader: SharedMemoryFrameReader | None = None
        self._heartbeat: asyncio.Task | None = None

    async def __aenter__(self) -> SharedMemoryCaptureStream:
        if self._session is not None:
            raise RuntimeError("Capture stream is already open")
        descriptor = await self._stub.StartSharedMemoryCapture(self._request, timeout=5.0)
        self._session = capture_pb2.SharedMemoryCaptureSessionRequest(session_id=descriptor.session_id)
        try:
            self._reader = SharedMemoryFrameReader(descriptor)
        except BaseException:
            await self.aclose()
            raise
        self._heartbeat = asyncio.create_task(self._renew(), name="capture-shm-heartbeat")
        return self

    async def _renew(self) -> None:
        while True:
            await asyncio.sleep(3.0)
            await self._stub.KeepSharedMemoryCaptureAlive(self._session, timeout=3.0)

    def __aiter__(self) -> SharedMemoryCaptureStream:
        return self

    async def __anext__(self) -> dict[str, Any]:
        if self._reader is None:
            raise RuntimeError("Use async with to open the shared capture stream")
        deadline = time.monotonic() + self._timeout
        while True:
            if self._heartbeat is not None and self._heartbeat.done():
                self._heartbeat.result()
            # Nonblocking lock and bounded copy; no worker thread can outlive
            # cancellation and race with closing this mapping.
            frame = self._reader.read_latest()
            if frame is not None:
                return frame
            if time.monotonic() >= deadline:
                raise TimeoutError(f"No new complete shared-memory frame for {self._timeout:g}s")
            await asyncio.sleep(self._poll_interval)

    async def __aexit__(self, *exc_info) -> None:
        await self.aclose()

    async def aclose(self) -> None:
        if self._heartbeat is not None:
            self._heartbeat.cancel()
            with contextlib.suppress(asyncio.CancelledError, Exception):
                await self._heartbeat
            self._heartbeat = None
        if self._reader is not None:
            self._reader.close()
            self._reader = None
        if self._session is not None:
            session, self._session = self._session, None
            with contextlib.suppress(Exception):
                await self._stub.StopSharedMemoryCapture(session, timeout=3.0)
