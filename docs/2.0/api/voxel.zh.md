<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# 体素感知

体素感知接口用于在指定区域周围采样稀疏体素占用信息，适用于学习与规划任务。

## 主要功能

- `query_voxel`：围绕某个 transform 采样体素 buffer，并支持分辨率与范围配置。

## API 参考

## `tongsim.connection.grpc.unary_api.UnaryAPI.query_voxel` { #tongsim.connection.grpc.unary_api.UnaryAPI.query_voxel }

接口形式：异步方法、静态方法。

```python
query_voxel(
    conn: GrpcConnection,
    transform: Transform,
    voxel_num_x: int,
    voxel_num_y: int,
    voxel_num_z: int,
    box_extent: Vector3,
    actors_to_ignore: list[str] | None = None,
    timeout: float = 5.0,
) -> bytes
```

详细说明待补充。
