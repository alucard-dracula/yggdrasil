# size_container.hpp 文档

## 文件简介

`size_container.hpp` 定义 `yggr::network::size_container`，用于在固定长度的头部中保存长度字段宽度标记、信息区大小和数据区大小。对象可通过 `buf()` 作为原始字节缓冲区访问，并提供网络字节序转换。

## 模板参数

```cpp
template<
    typename Size = u32,
    Size SizeLim = static_cast<Size>(128) << 10
>
class size_container;
```

- `Size`：三个字段及长度相关接口使用的类型，必须是无符号整数。
- `SizeLim`：信息区和数据区的大小上限；默认值在默认 `u32` 配置下为 128 KiB。

## 类型与常量

- `size_type`：`Size`。
- `size_limit_type`：值为 `SizeLim` 的编译期整数类型。
- `E_length`：缓冲区长度，等于 `sizeof(size_type) * 3`。

内部三个字段依次为：

1. `_size_t_size`：长度字段使用的序列化大小类型宽度，默认初始化为 `sizeof(yggr::ser_size_type)`。
2. `_info_size`：信息区大小。
3. `_data_size`：数据区大小。

三字段与长度为 `E_length` 的字节数组共享存储。

## 构造、赋值与交换

- 默认构造：设置宽度标记为 `sizeof(yggr::ser_size_type)`，信息区和数据区大小设为零。
- `size_container(info_size, data_size)`：设置两个区域大小，并初始化宽度标记。
- 从缓冲区构造：要求缓冲区至少有 `E_length` 字节，并复制头部字节。
- 从迭代器范围构造：要求范围至少有 `E_length` 字节并复制头部；实现通过 `e - s` 计算长度，因此迭代器需支持差值运算。
- 支持拷贝、移动赋值；也可通过缓冲区赋值，复制前 `E_length` 个字节。
- `swap()` 交换三个字段；另提供非成员 `swap` 以支持 ADL。

缓冲区长度要求由 `assert` 检查。调用方应确保输入缓冲区或迭代器范围满足长度要求。

## 访问器与大小查询

- `info_size()`、`data_size()`：非 `const` 重载返回可修改字段的引用；`const` 重载返回字段值。
- `count_size()`：对象有效时返回信息区与数据区大小之和，否则返回 `0`。
- `size()`：返回头部字节数 `E_length`。
- `size_size()`：返回 `sizeof(size_type)`。
- `limit_size()`：返回配置的 `SizeLim`。
- `buf()`：返回内部头部字节数组的可变或常量指针。

## 有效性检查

`effective()` 在以下条件全部满足时返回 `true`：

- `_size_t_size` 等于 `sizeof(yggr::ser_size_type)`；
- 信息区和数据区大小均非零；
- 两个区域的大小分别严格小于 `SizeLim`；
- 数据区大小不超过 `SizeLim - 信息区大小`。

因此总大小允许等于上限，但任一区域单独等于上限时对象无效。通过可变 `info_size()` 或 `data_size()` 修改字段后，调用 `effective()` 或 `count_size()` 可检查更新后的状态。

## 字节序转换

- `hton()`：对宽度标记、信息区大小和数据区大小分别调用 `yggr::network::hton()`，并返回转换后的新对象。
- `ntoh()`：对三个字段分别调用 `yggr::network::ntoh()`，并返回转换后的新对象。

原对象不被这两个函数修改。需要读写原始头部时，可对转换后的对象调用 `buf()`。

## 用法示例

```cpp
#include <yggr/network/size_container.hpp>

yggr::network::size_container<> sizes(64, 1024);
if(sizes.effective())
{
    yggr::network::size_container<> wire_sizes = sizes.hton();
    const yggr::u8* header = wire_sizes.buf();
    const yggr::u32 header_bytes =
        yggr::network::size_container<>::size();
}
```

使用自定义 `Size` 时，应确保 `SizeLim` 可由该类型表示，并适合协议所需的最大长度。
