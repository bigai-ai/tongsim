<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# :material-axis-arrow: 数学类型（Math Types）

SDK 内置了一套轻量的数学层，用于运行时与 gRPC API 的数据表达：

- `Vector3` / `Quaternion`：3D 向量与旋转（由 `pyglm` 提供）
- `Transform` / `Pose` / `AABB`：常用空间数据的便捷封装
- 一组常用的几何与转换工具函数

!!! note ":material-information-outline: 单位"
    TongSIM Lite 采用 Unreal Engine 约定：位置单位为 **厘米**（UU）。

---

## :material-shape-outline: 关键类型

| 类型 | 含义 | 常见用途 |
|---|---|---|
| `Vector3` | 三维向量 | 位置、范围、方向 |
| `Quaternion` | 旋转 | 相机/角色朝向 |
| `Transform` | 位置 + 旋转 + 缩放 | gRPC Transform、坐标变换 |
| `Pose` | 位置 + 旋转 | 简化 pose 传递 |
| `AABB` | 轴对齐包围盒 | Python 侧的包围/包含判断 |

---

## :material-function: 常用工具函数

- `dot`, `cross`, `normalize`, `length`, `lerp`
- `degrees_to_radians`, `radians_to_degrees`
- `euler_to_quaternion`, `quaternion_to_euler`
- `calc_camera_look_at_rotation`

---

## API 参考

## `tongsim.math.geometry.type.Pose` { #tongsim.math.geometry.type.Pose }

```python
Pose(location: Vector3 | None=None, rotation: Quaternion | None=None)
```

将 `location` 与 `rotation` 组合为位姿的轻量容器。

### `copy` { #tongsim.math.geometry.type.Pose.copy }

```python
copy() -> Pose
```

返回当前位姿的深拷贝。

### `to_transform` { #tongsim.math.geometry.type.Pose.to_transform }

```python
to_transform() -> Transform
```

将当前位姿转换为 `Transform`。

## `tongsim.math.geometry.type.Transform` { #tongsim.math.geometry.type.Transform }

```python
Transform(location: Vector3 | None=None, rotation: Quaternion | None=None, scale: Vector3 | None=None)
```

包含 `location`（位置）、`rotation`（旋转）和 `scale`（缩放）的空间变换。

该结构与 Unreal Engine 的 Transform 概念一致。

### `copy` { #tongsim.math.geometry.type.Transform.copy }

```python
copy() -> Transform
```

返回当前变换的深拷贝。

### `to_matrix` { #tongsim.math.geometry.type.Transform.to_matrix }

```python
to_matrix() -> mat4
```

返回当前变换对应的 4×4 仿射变换矩阵。

变换的实际应用顺序为：缩放 → 旋转 → 平移。

### `transform_vector3` { #tongsim.math.geometry.type.Transform.transform_vector3 }

```python
transform_vector3(point: vec3) -> vec3
```

将当前变换应用于三维点，并返回变换后的结果。

### `inverse` { #tongsim.math.geometry.type.Transform.inverse }

```python
inverse() -> Transform
```

返回当前变换的逆变换。

注意：依次对缩放、旋转和平移求逆。

## `tongsim.math.geometry.type.AABB` { #tongsim.math.geometry.type.AABB }

```python
AABB(min: Vector3, max: Vector3)
```

三维空间中的轴对齐包围盒（AABB）。

属性：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `min` | `vec3` | 最小角点，即 x、y、z 坐标均取最小值的角点。 |
| `max` | `vec3` | 最大角点，即 x、y、z 坐标均取最大值的角点。 |

### `deepcopy` { #tongsim.math.geometry.type.AABB.deepcopy }

```python
deepcopy() -> AABB
```

返回当前 AABB 的深拷贝。

### `center` { #tongsim.math.geometry.type.AABB.center }

```python
center() -> vec3
```

返回 AABB 的中心点。

### `extent` { #tongsim.math.geometry.type.AABB.extent }

```python
extent() -> vec3
```

返回 AABB 的尺寸，即宽度、高度和深度。

### `contains_point` { #tongsim.math.geometry.type.AABB.contains_point }

```python
contains_point(point: vec3) -> bool
```

检查指定点是否位于 AABB 内。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `point` | `vec3` | 待检测的点。 | 必填 |

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `bool` | `bool` | 点在包围盒内时返回 True，否则返回 False。 |

## `tongsim.math.geometry.geometry.degrees_to_radians` { #tongsim.math.geometry.geometry.degrees_to_radians }

```python
degrees_to_radians(
    value: float | Vector3,
) -> float | Vector3
```

将角度转换为弧度。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float \| Vector3` | 以度为单位的标量，或各分量以度为单位的 `Vector3`。 | 必填 |

返回值：

| 类型 | 说明 |
| --- | --- |
| `float \| Vector3` | float \| Vector3：转换后的弧度值。 |

## `tongsim.math.geometry.geometry.radians_to_degrees` { #tongsim.math.geometry.geometry.radians_to_degrees }

```python
radians_to_degrees(
    value: float | Vector3,
) -> float | Vector3
```

将弧度转换为角度。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float \| Vector3` | 以弧度为单位的标量，或各分量以弧度为单位的 `Vector3`。 | 必填 |

返回值：

| 类型 | 说明 |
| --- | --- |
| `float \| Vector3` | float \| Vector3：转换后的角度值，单位为度。 |

## `tongsim.math.geometry.geometry.euler_to_quaternion` { #tongsim.math.geometry.geometry.euler_to_quaternion }

```python
euler_to_quaternion(
    euler: Vector3, is_degree: bool = False
) -> Quaternion
```

将欧拉角（roll、pitch、yaw）转换为四元数。

采用 Unreal Engine 的 ZYX 旋转顺序：roll 绕 X 轴旋转，pitch 绕 Y 轴旋转，yaw 绕 Z 轴旋转。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `euler` | `Vector3` | 按（roll、pitch、yaw）排列的欧拉角。 | 必填 |
| `is_degree` | `bool` | 输入是否以度为单位。默认为 False，即使用弧度。 | `False` |

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `Quaternion` | `Quaternion` | 对应的旋转四元数。 |

## `tongsim.math.geometry.geometry.quaternion_to_euler` { #tongsim.math.geometry.geometry.quaternion_to_euler }

```python
quaternion_to_euler(
    q: Quaternion, is_degree: bool = False
) -> Vector3
```

将四元数转换为欧拉角（roll、pitch、yaw）。

采用 Unreal Engine 的坐标约定和 ZYX 旋转顺序：Roll（X）绕 X 轴旋转，Pitch（Y）绕 Y 轴旋转，Yaw（Z）绕 Z 轴旋转。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `q` | `Quaternion` | 输入四元数。 | 必填 |
| `is_degree` | `bool` | 是否返回以度为单位的角度。默认为 False，即返回弧度。 | `False` |

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `Vector3` | `Vector3` | 按（roll、pitch、yaw）排列的欧拉角。 |

## `tongsim.math.geometry.geometry.calc_camera_look_at_rotation` { #tongsim.math.geometry.geometry.calc_camera_look_at_rotation }

```python
calc_camera_look_at_rotation(
    pos: Vector3, target: Vector3
) -> Quaternion
```

计算相机从 `pos` 朝向 `target` 所需的旋转四元数。

假定相机局部坐标系的前向为 +X，世界坐标系的上向为 +Z。

参数：

| 名称 | 类型 | 说明 | 默认值 |
| --- | --- | --- | --- |
| `pos` | `Vector3` | 相机位置。 | 必填 |
| `target` | `Vector3` | 目标位置。 | 必填 |

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `Quaternion` | `Quaternion` | 使相机朝向目标的旋转。 |

## `tongsim.math.geometry.geometry.dot` { #tongsim.math.geometry.geometry.dot }

接口形式：模块属性。

```python
dot = dot
```

## `tongsim.math.geometry.geometry.cross` { #tongsim.math.geometry.geometry.cross }

接口形式：模块属性。

```python
cross = cross
```

## `tongsim.math.geometry.geometry.normalize` { #tongsim.math.geometry.geometry.normalize }

接口形式：模块属性。

```python
normalize = normalize
```

## `tongsim.math.geometry.geometry.length` { #tongsim.math.geometry.geometry.length }

接口形式：模块属性。

```python
length = length
```

## `tongsim.math.geometry.geometry.lerp` { #tongsim.math.geometry.geometry.lerp }

接口形式：模块属性。

```python
lerp = lerp
```
