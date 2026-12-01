# failed_reference.hpp 文档

## 文件简介

`failed_reference.hpp` 在 `yggr::utility` 命名空间中定义了两个轻量模板类型：`failed_reference<T>` 和 `failed_const_reference<T>`。它们分别继承 `static_reference<T>` 与 `static_const_reference<T>`，提供对默认构造静态对象的可变引用或常量引用。

## 依赖

- `<yggr/utility/static_reference.hpp>`

## 类型与接口

### `yggr::utility::failed_reference<T>`

继承自 `static_reference<T>`，沿用其类型别名和静态接口：

- `value_type`：`T`
- `reference_type`：`T` 的引用类型
- `s_ref()`：返回一个 `T` 的静态引用。首次创建该引用所对应对象时会使用 `T()` 默认构造。

### `yggr::utility::failed_const_reference<T>`

继承自 `static_const_reference<T>`，接口与上者对应，但返回常量引用：

- `value_type`：`T`
- `reference_type`：`T` 的常量引用类型
- `s_ref()`：返回一个 `T` 的静态常量引用。首次创建该引用所对应对象时会使用 `T()` 默认构造。

## 用法示例

```cpp
#include <yggr/utility/failed_reference.hpp>

int& value = yggr::utility::failed_reference<int>::s_ref();
const int& const_value =
    yggr::utility::failed_const_reference<int>::s_ref();
```

## 注意事项

- `T` 必须能够通过 `T()` 默认构造，因为基类的 `s_ref()` 使用默认构造的对象。
- `failed_reference<T>` 返回可变引用；修改引用所指对象会影响后续通过同一静态引用接口取得的对象。
- `failed_const_reference<T>` 只提供常量引用。
- 这两个类型本身没有额外成员或独立行为，实际对象创建和静态存储行为由对应基类实现。
