# 公开 gRPC 服务

gRPC 服务提供相机采集、Actor 管理和导航功能。居民与城镇状态接口见[具身社会生存](../api/survival.md)。

## 构建与安装

使用 UE 5.6，以 Development Editor / Win64 配置构建 `TongSim_LiteEditor`。构建前需安装项目已有的 gRPC 依赖包。UE 构建会重新生成 C++ Protobuf 绑定。Python SDK 采用可编辑安装，并在仓库根目录手动生成 Python 绑定：

```powershell
uv sync
uv run python scripts/generate_pb2.py
```

协议更新后，再次运行生成命令即可。

## RPC 调度

默认监听地址为 `0.0.0.0:5726`；向 UE 传入 `-TongSimGrpcPort=5727` 可指定其他端口。端口无效或服务端启动失败时，RPC 调度会被禁用。游戏线程支持以下控制台变量：

| 变量 | 默认值 | 含义 |
| --- | --- | --- |
| `tongsim.Grpc.DispatchBudgetMs` | 2 | 每帧调度的时间预算；小于或等于 0 时不限制时间 |
| `tongsim.Grpc.MaxEventsPerTick` | 256 | 每帧调度的事件数量上限；小于或等于 0 时不限制数量 |

队列中的事件按先进先出（FIFO）顺序处理。正在执行的处理函数不会被中断，因此单次耗时较长的调用可能超出时间预算。执行时间达到或超过 100 毫秒的处理函数会被记录到日志中。服务端在释放流之前会发布关闭通知，并显式等待完成队列工作线程退出。

## 图像采集

`CaptureAPI.capture_snapshot` 支持 `include_instance` 和 `include_visible_objects` 参数。UE 异步提交采集任务，在所请求的帧就绪后返回响应。每个相机只允许一个尚未完成的快照请求；并发请求会返回 `ALREADY_EXISTS`。使用该接口需要启用后处理采集。等待帧超时会返回 `DEADLINE_EXCEEDED`。

快照可包含 RGB、深度、uint32 实例 ID、可见物体元数据、可供性标签和采集计时信息。相机参数字典支持嵌套的 `performance` 字典；`camera_performance_profile` 提供 `legacy`、`balanced` 和 `performance` 三种预设。这些设置分别作用于每个相机。

```python
from tongsim import CaptureAPI, camera_performance_profile

# 创建或更新相机时，传入以下参数：
params = {
    "width": 640, "height": 480, "fov_degrees": 90,
    "enable_post_process": True,
    "performance": camera_performance_profile("balanced"),
}
# 使用已有的 GrpcConnection 和相机 ID：
frame = await CaptureAPI.capture_snapshot(
    conn, camera_id, include_instance=True, include_visible_objects=True,
    timeout_seconds=2.0,
)
```

`SharedMemoryCaptureStream` 使用 `StartSharedMemoryCapture`、`KeepSharedMemoryCaptureAlive` 和 `StopSharedMemoryCapture` RPC 管理会话，并通过本地共享缓冲区传输图像帧。请将其作为异步上下文管理器使用，以便统一关闭心跳、内存映射和服务端会话。

共享内存传输**仅支持 Linux**，要求两个进程位于同一主机，且均可访问该内存映射。Windows 会返回 `UNIMPLEMENTED`，应改用 `CaptureAPI.capture_snapshot`。流式采集辅助类不会自动切换传输方式。

## DemoRL 与 Actor 状态

`UnaryAPI` 提供 `batch_get_actor_data`、`query_actors_by_tag`、`get_static_mesh_bounds`、`set_actor_static_mesh`、`batch_set_actor_physics` 和 `sample_navigation_point` 等方法。批量读取 Actor 时，每次 RPC 最多传入 256 个 ID。

变换和状态请求可以通过标签指定组件。组件变换使用相对坐标，Actor 变换使用 UE 世界坐标。

`NavigateToLocation` 和 `PickUpObject` 使用异步 C++ Reactor，并提供对应的 SDK 方法。`DropObject` 目前是占位端点。

为避免控制器冲突，如果 Actor 存在尚未完成的移动或拾取动作，变换、网格、物理属性修改和销毁操作都会拒绝操作该 Actor；拾取动作的目标 Actor 也受此限制。请先完成或取消相关动作，再执行修改。

更换网格时可选择添加促销贴纸，此功能依赖 `/Game/AGIDemo/Prefab/Material/M_Sale` 资产。基础网格替换功能不依赖贴纸。
