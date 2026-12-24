<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# 运行时

本节介绍每个 TongSIM Python 会话都会用到的运行时核心组件：

- `TongSim`：同步友好的入口封装，聚合 `WorldContext` 与常用工具。
- `WorldContext`：管理专用 `AsyncLoop`、gRPC 连接与资源生命周期。
- `AsyncLoop`：在后台线程运行 asyncio loop，便于同步代码安全驱动异步 RPC。

此外，本节也包含基础的日志初始化与版本信息查询接口。

## API 参考

### TongSim

## `tongsim.tongsim.TongSim` { #tongsim.tongsim.TongSim }

```python
TongSim(grpc_endpoint: str='127.0.0.1:5726')
```

用于控制已连接的 TongSim UE 实例的 SDK 高层入口。所有方法均提供同步阻塞接口，适合脚本和同步应用。

### `utils` { #tongsim.tongsim.TongSim.utils }

接口形式：属性。

```python
utils: UtilFuncs
```

返回封装常用运行时操作的辅助工具。

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `UtilFuncs` | `UtilFuncs` | 提供便捷函数的辅助封装对象。 |

### `context` { #tongsim.tongsim.TongSim.context }

接口形式：属性。

```python
context: WorldContext
```

获取管理连接、事件循环和任务调度的运行时上下文。

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `WorldContext` | `WorldContext` | 持有异步事件循环与 gRPC 资源的上下文对象。 |

### `close` { #tongsim.tongsim.TongSim.close }

```python
close()
```

关闭当前运行时并释放所有受管理的资源。

### WorldContext

## `tongsim.core.world_context.WorldContext` { #tongsim.core.world_context.WorldContext }

```python
WorldContext(grpc_endpoint: str)
```

集中管理 TongSim 会话的运行时资源。

职责：管理专用 AsyncLoop，并持有 gRPC 连接（GrpcConnection）。

说明

* 在清理阶段自动关闭其持有的所有资源。

### `uuid` { #tongsim.core.world_context.WorldContext.uuid }

接口形式：属性。

```python
uuid: str
```

当前世界实例的短标识符，取 UUID 的前八个字符。

### `loop` { #tongsim.core.world_context.WorldContext.loop }

接口形式：属性。

```python
loop: AsyncLoop
```

用于后台调度的主 AsyncLoop。

### `conn` { #tongsim.core.world_context.WorldContext.conn }

接口形式：属性。

```python
conn: GrpcConnection
```

底层 gRPC 连接。

### `sync_run` { #tongsim.core.world_context.WorldContext.sync_run }

```python
sync_run(
    coro: Awaitable, timeout: float | None = None
) -> Any
```

在事件循环上执行异步协程，并同步等待执行结果。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `coro` | `Awaitable` | 待执行的协程。 | 必填 |
| `timeout` | `float \| None` | 可选超时时间，单位为秒；超时后抛出 TimeoutError。 | `None` |

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `Any` | `Any` | 协程返回的结果。 |

### `async_task` { #tongsim.core.world_context.WorldContext.async_task }

```python
async_task(coro: Awaitable[Any], name: str) -> Future[Any]
```

将协程提交到事件循环，不等待其执行完成。

### `release` { #tongsim.core.world_context.WorldContext.release }

```python
release()
```

释放所有受管理的资源：取消未完成的任务、关闭 gRPC 连接并停止事件循环。

### AsyncLoop

## `tongsim.core.async_loop.AsyncLoop` { #tongsim.core.async_loop.AsyncLoop }

```python
AsyncLoop(name: str='AsyncLoop')
```

封装运行于专用后台线程的 asyncio 事件循环，并通过 TaskGroup 调度任务。

功能：使用持久后台线程运行事件循环，并通过受管理的 asyncio.TaskGroup 调度业务协程。

### `start` { #tongsim.core.async_loop.AsyncLoop.start }

```python
start(timeout: float = 1.0) -> None
```

启动后台线程和事件循环。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `timeout` | `float` | 等待事件循环和 TaskGroup 就绪的最长时间。 | `1.0` |

异常：

| 类型 | 说明 |
| --- | --- |
| `RuntimeError` | 事件循环未能在超时时间内启动时抛出。 |

### `spawn` { #tongsim.core.async_loop.AsyncLoop.spawn }

```python
spawn(coro: Awaitable[Any], name: str = '') -> Future[Any]
```

向 TaskGroup 提交协程。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `coro` | `Awaitable[Any]` | 待执行的协程对象。 | 必填 |
| `name` | `str` | 用于日志记录的可选名称。 | `''` |

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `Future` | `Future[Any]` | concurrent.futures.Future 对象，用于获取协程的完成结果，或抛出协程执行时的原始异常。 |

### `cancel_tasks` { #tongsim.core.async_loop.AsyncLoop.cancel_tasks }

```python
cancel_tasks(timeout: float) -> None
```

取消所有通过 `spawn` 创建的应用任务。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `timeout` | `float` | 等待任务取消完成的最长时间。 | 必填 |

### `stop` { #tongsim.core.async_loop.AsyncLoop.stop }

```python
stop(timeout: float = 5.0) -> None
```

按顺序平稳停止 AsyncLoop：取消业务任务 → 取消主任务 → 停止事件循环 → 等待线程退出。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `timeout` | `float` | 等待关闭完成的最长时间。 | `5.0` |

### `is_running` { #tongsim.core.async_loop.AsyncLoop.is_running }

```python
is_running() -> bool
```

检查事件循环线程是否仍在运行。

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `bool` | `bool` | 事件循环运行时返回 `True`，否则返回 `False`。 |

### `log_task_list` { #tongsim.core.async_loop.AsyncLoop.log_task_list }

```python
log_task_list() -> None
```

记录事件循环中当前所有已知任务，供诊断使用。

### 日志

## `tongsim.logger.initialize_logger` { #tongsim.logger.initialize_logger }

```python
initialize_logger(
    level: int = INFO,
    log_to_file: bool = False,
    log_dir: str = "logs",
)
```

配置默认日志级别和文件输出选项。在程序入口调用一次。

参数：level 为默认日志级别，例如 `logging.INFO`；log_to_file 指定是否将日志写入文件；log_dir 为日志目录，默认为 `logs/`。

## `tongsim.logger.set_log_level` { #tongsim.logger.set_log_level }

```python
set_log_level(module: str, level: int)
```

设置指定模块的日志级别。

参数：module 为模块名；level 为日志级别，例如 `logging.DEBUG` 或 `logging.ERROR`。

## `tongsim.logger.get_logger` { #tongsim.logger.get_logger }

```python
get_logger(module: str) -> Logger
```

获取模块日志记录器，日志前缀格式为 `[TongSim_Lite][<module>] <message>`。

参数 module：模块名。

### 版本信息

## `tongsim.version.get_version_info` { #tongsim.version.get_version_info }

```python
get_version_info() -> str
```

获取 TongSIM Lite 的版本与运行时信息。

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `str` | `str` | 描述当前版本状态的多行格式化字符串。 |
