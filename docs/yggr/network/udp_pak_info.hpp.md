# udp_pak_info.hpp 文档

## 文件简介

`udp_pak_info.hpp` 定义 UDP 包标识 `udp_pak_id` 和固定长度包头 `udp_pak_header`。两者提供主机字节序与网络字节序之间的转换、缓冲区读写及交换支持；包头字段本身的业务含义由使用方约定。

## `udp_pak_id`

### 类型与接口

- `id_type`：`u64`。
- `E_LENGTH`：ID 编码长度，等于 `sizeof(id_type)`（通常为 8 字节）。
- 支持默认构造（ID 为零）、以 `id_type` 构造、拷贝/移动以及赋值。
- 可转换为 `id_type&` 或 `const id_type&`；`compare_eq()` 和 `operator==` / `operator!=` 支持与 ID 值或另一个 `udp_pak_id` 比较。
- `swap()` 交换 ID 值。

### 缓冲区接口

- `to_buffer<Buffer>()`：创建并返回含网络字节序 ID 的缓冲区。
- `to_buffer(Buffer&)`：将网络字节序 ID 写入传入缓冲区并返回该缓冲区的引用。
- `from_buffer(buf)`、`from_buffer(s, e)`：从缓冲区或迭代器范围读取 ID；可读取长度不足 `E_LENGTH` 时返回 `false`，否则转换为主机字节序并返回 `true`。

## `udp_pak_header`

### 布局

包头固定为 8 字节，由四个网络字节序的 `u16` 字段组成：

| 偏移 | 字段 | 字节数 | 常见用途 |
| ---: | --- | ---: | --- |
| 0 | `idx` | 2 | 分片索引 |
| 2 | `count` | 2 | 分片总数 |
| 4 | `size` | 2 | 当前分片数据长度 |
| 6 | `type` | 2 | 包或分片类型 |

`idx`、`count`、`size`、`type` 均为公开成员。默认构造将它们设为零；也可通过四个 `u16` 参数构造。

### 缓冲区接口

- `E_LENGTH`：头部长度，固定为 8 字节。
- `to_buffer<Buffer>()`、`to_buffer(Buffer&)`：调整目标缓冲区长度为 `E_LENGTH`，按上述布局写入网络字节序字段。
- `from_buffer(buf)`、`from_buffer(s, e)`：从缓冲区或迭代器范围解析字段；数据不足 8 字节时返回 `false`，否则转换为主机字节序并返回 `true`。
- `swap()`：交换四个字段。

## 使用示例

```cpp
#include <yggr/network/udp_pak_info.hpp>
#include <vector>

yggr::network::udp_pak_id id(12345);
std::vector<yggr::u8> id_bytes =
    id.to_buffer<std::vector<yggr::u8> >();

yggr::network::udp_pak_header header(0, 3, 512, 1);
std::vector<yggr::u8> header_bytes =
    header.to_buffer<std::vector<yggr::u8> >();

yggr::network::udp_pak_header parsed;
if(parsed.from_buffer(header_bytes))
{
    // parsed 字段已转换为主机字节序
}
```

## 注意事项

- 解析接口只检查缓冲区是否达到最小长度；不会验证字段之间的逻辑关系，也不会检查 `size` 是否与实际负载长度相符。
- 缓冲区按字节存放，长度以字节计。实现通过 `reinterpret_cast` 将缓冲区地址解释为 `u64` 或 `u16`；使用自定义缓冲区或迭代器时，应确保底层数据连续、元素表示为单字节，并满足相应类型的对齐要求。非连续迭代器不能安全地作为这些解析接口的输入。
- `udp_pak_header` 的 `type` 只是字段值；本文件不定义其枚举或校验规则。
- 两种类型均提供非成员 `swap`，并将交换函数引入 `std` 和 `boost` 命名空间以供交换调用查找。
