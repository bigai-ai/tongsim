<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# :material-connection: gRPC 连接（Connection）

TongSIM Lite 使用 **gRPC** 连接 Python 与 Unreal。SDK 基于 `grpc.aio`，并会自动实例化所有服务的 Stub。

多数情况下你不需要手动创建 channel：直接使用 `WorldContext.conn`，并调用上层 API（例如 `UnaryAPI` / `CaptureAPI`）即可。

---

## :material-lan-connect: 核心组件

| 组件 | 位置 | 职责 |
|---|---|---|
| `GrpcConnection` | `src/tongsim/connection/grpc/core.py` | 创建 gRPC channel 并初始化所有 stubs |
| Stub 自动发现 | `src/tongsim/connection/grpc/utils.py` | 通过反射遍历 `*_pb2_grpc.py` 自动加载 Stub |
| 安全调用封装 | `src/tongsim/connection/grpc/utils.py` | 对异步 RPC 调用做异常兜底 |
| SDK↔Proto 转换 | `src/tongsim/connection/grpc/utils.py` | `Vector3`/`Transform` 与 protobuf 的互转 |

!!! note ":material-information-outline: 消息大小"
    Python 端在 `GrpcConnection` 中配置了 100MB 的收发限制，用于支持图像与体素等大 payload。

---

## API 参考

## `tongsim.connection.grpc.core.GrpcConnection` { #tongsim.connection.grpc.core.GrpcConnection }

```python
GrpcConnection(endpoint: str='localhost:5726')
```

按需创建 gRPC 服务桩，并统一管理服务访问与资源释放。

### `get_stub` { #tongsim.connection.grpc.core.GrpcConnection.get_stub }

```python
get_stub(stub_cls: type[T]) -> T
```

获取指定服务的服务桩实例。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `stub_cls` | `type[T]` | 由 `*_pb2_grpc.py` 生成的服务桩类，例如 `ExampleServiceStub`。 | 必填 |

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `T` | `T` | 类型为 `stub_cls` 的服务桩实例。 |

### `aclose` { #tongsim.connection.grpc.core.GrpcConnection.aclose }

接口形式：异步方法。

```python
aclose()
```

关闭 gRPC 通道并释放所有缓存的服务桩。

## `tongsim.connection.grpc.utils.iter_all_grpc_stubs` { #tongsim.connection.grpc.utils.iter_all_grpc_stubs }

```python
iter_all_grpc_stubs() -> (
    Generator[tuple[str, type], None, None]
)
```

遍历协议包中定义的所有 gRPC 服务桩。

迭代返回：

| 类型 | 说明 |
| --- | --- |
| `tuple[str, type]` | tuple[str, type]：服务桩类名及其类对象。 |

## `tongsim.connection.grpc.utils.iter_all_proto_messages` { #tongsim.connection.grpc.utils.iter_all_proto_messages }

```python
iter_all_proto_messages() -> (
    Generator[tuple[str, type[Message]], None, None]
)
```

遍历 `_PACKAGE` 中定义的所有 protobuf `Message` 类型。

迭代返回：

| 类型 | 说明 |
| --- | --- |
| `tuple[str, type[Message]]` | tuple[str, type[ProtoMessage]]：完全限定名称及其类对象。 |

## `tongsim.connection.grpc.utils.safe_async_rpc` { #tongsim.connection.grpc.utils.safe_async_rpc }

```python
safe_async_rpc(
    default: T | None = None, raise_on_error: bool = False
) -> Callable[
    [Callable[P, Awaitable[T]]],
    Callable[P, Awaitable[T]],
]
```

为异步 RPC 调用提供异常保护的装饰器。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `default` | `T \| None` | 发生异常时返回的值，或用于生成可等待结果的工厂函数。 | `None` |
| `raise_on_error` | `bool` | 设为 `True` 时，重新抛出捕获的异常。 | `False` |

Usage::

```python
@safe_async_rpc(default={}, raise_on_error=False)
async def my_method(...):
    ...
```

## `tongsim.connection.grpc.utils.safe_unary_stream` { #tongsim.connection.grpc.utils.safe_unary_stream }

```python
safe_unary_stream(
    raise_on_error: bool = False,
) -> Callable[
    [Callable[P, AsyncIterator[T]]],
    Callable[P, AsyncIterator[T]],
]
```

为异步一元请求、流式响应 RPC 生成器提供异常保护的装饰器。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `raise_on_error` | `bool` | 重新抛出异常，而不是静默结束迭代。 | `False` |

## `tongsim.connection.grpc.utils.sdk_to_proto` { #tongsim.connection.grpc.utils.sdk_to_proto }

```python
sdk_to_proto(obj: Any) -> Message
```

## `tongsim.connection.grpc.utils.proto_to_sdk` { #tongsim.connection.grpc.utils.proto_to_sdk }

```python
proto_to_sdk(message: Message) -> Any
```
