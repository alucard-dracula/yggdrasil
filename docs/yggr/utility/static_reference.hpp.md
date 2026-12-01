# static_reference.hpp 文档

## 文件简介

`static_reference.hpp` 在 `yggr::utility` 命名空间中提供 `static_reference<T>` 和 `static_const_reference<T>` 两个模板类型。它们分别通过 `s_ref()` 返回 `T` 的静态可变引用和静态常量引用。

## 依赖

- `<yggr/base/yggrdef.h>`
- `<yggr/base/obj_creator.hpp>`
- `<boost/type_traits/add_reference.hpp>`
- `<boost/type_traits/add_const.hpp>`

## 类型与接口

### `yggr::utility::static_reference<T>`

- `value_type`：类型 `T`。
- `reference_type`：由 `obj_creator<T>::reference_type` 定义的引用类型。
- `s_ref()`：无参数静态函数。使用 `T()` 默认构造对象，并通过 `static_create_object<T>` 返回该对象的可变引用。

### `yggr::utility::static_const_reference<T>`

- `value_type`：类型 `T`。
- `reference_type`：由 `obj_creator<T>::const_reference_type` 定义的常量引用类型。
- `s_ref()`：无参数静态函数。使用 `T()` 默认构造对象，并通过 `static_const_create_object<T>` 返回该对象的常量引用。

## 用法示例

```cpp
#include <yggr/utility/static_reference.hpp>

int& value = yggr::utility::static_reference<int>::s_ref();
const int& const_value =
    yggr::utility::static_const_reference<int>::s_ref();
```

## 注意事项

- `T` 必须支持默认构造，因为 `s_ref()` 会传入 `T()`。
- 可变版本返回的引用允许修改对象；常量版本通过接口返回常量引用。
- 对象的静态创建和存储细节由 `obj_creator` 提供的工厂函数负责。
