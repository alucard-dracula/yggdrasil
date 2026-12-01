# network_packet.hpp 文档

## 文件简介

`network_packet.hpp` 定义 `yggr::network::network_packet`，这是一个基于 `basic_network_packet` 的动态网络包类型。它组合了网络/所有者信息与数据包元信息及负载缓冲区，并提供序列化接口、数据访问、有效性检查和任务中心互操作支持。

## 依赖

- `<yggr/network/basic_network_packet.hpp>`
- `<yggr/network/size_container.hpp>`
- `<yggr/network/support/data_info_parser.hpp>`
- `<yggr/task_center/support/task_owner_info_parser.hpp>`
- Boost.Asio、Boost.Move、Boost.TypeTraits 及相关 Yggdrasil 工具头文件

## 模板参数

```cpp
template<
    typename Archive_Partner,
    typename DataInfoDef,
    typename NetInfo,
    typename Size = size_container<>::size_type,
    Size LimSize = size_container<>::size_limit_type::value,
    template<typename> class DataInfo_Parser =
        yggr::network::support::network_data_info_parser,
    template<typename> class NetInfo_Parser =
        yggr::task_center::support::task_owner_info_parser,
    template<typename, typename, template<typename> class>
        class Base_Packet = basic_network_packet
>
class network_packet;
```

- `Archive_Partner`：底层网络归档伙伴类型，由基类检查其网络归档模式。
- `DataInfoDef`：数据包元信息定义。
- `NetInfo`：网络或所有者信息类型，须提供本类使用的缓冲区、所有者 ID 和时间相关接口。
- `Size`：包大小类型，必须是无符号整数。
- `LimSize`：包大小上限，默认取自 `size_container`。
- `DataInfo_Parser`：解析 `DataInfoDef` 的解析器模板。
- `NetInfo_Parser`：解析 `NetInfo` 的解析器模板，用于取得所有者 ID 类型。
- `Base_Packet`：底层数据包模板，默认是 `basic_network_packet`。

## 主要类型

- `packet_tag_type`：`tag_pak_dynamic`。
- `base_type`：由归档伙伴、数据元信息定义及解析器实例化的底层包类型。
- `buf_type`：底层包的字节缓冲区类型。
- `data_info_type`、`data_id_type`、`data_ver_type`：从底层包继承的数据元信息类型及其 ID、版本类型。
- `net_info_type` / `owner_info_type`：均为 `NetInfo`。
- `net_info_parser_type`、`owner_id_type`：所有者信息解析器及其 ID 类型。
- `size_container_type`、`packet_size_limit_type`：包长度字段及其限制类型。

## 构造、赋值与数据设置

构造函数支持：

- 默认构造或仅提供 `NetInfo`。
- 提供 `NetInfo` 和待序列化对象；此形式会调用继承的 `save()`。
- 通过迭代器范围或字节缓冲区构造负载。
- 提供 `NetInfo`、数据元信息、`u32` 参数和负载缓冲区。
- 以字节缓冲区表示网络信息及负载，或从其他 `Archive_Partner` 实例化的 `network_packet` 拷贝/移动构造。

`assign(...)` 提供相应的数据替换形式，包括设置网络信息和负载、通过迭代器范围赋值，以及从兼容的包类型赋值。包还支持拷贝、移动、`swap()` 和 `clear()`。

## 访问器与查询

- `net_info()`、`owner_info()`：以可变或常量引用访问网络/所有者信息。
- `owner_id()`：从 `NetInfo` 取得所有者 ID。
- `data_info()`、`data_id()`、`data_ver()`：访问数据元信息及其 ID、版本（后两者由基类提供）。
- `net_info_buf()`、`data_buf()`：取得网络信息缓冲区和负载缓冲区指针。
- `net_info_size()`、`data_size()`：分别取得网络信息缓冲区和负载大小；包无效时返回 `0`。
- `size()`：包有效时返回 `_net_info.buf_size() + base_type::size()`，否则返回 `0`。
- `empty()`、`empty_net_info()`、`empty_data()`：分别检查总包、网络信息部分和负载是否为空。
- `time_alive(step)`、`update_time()`、`update_time(time)`：将时间操作转发给 `NetInfo`。

静态大小接口包括 `size_size()`（`Size` 的字节数）、`size_container_size()`（长度容器字段大小）、`buf_size()`（返回 `0`）和 `limit_buf_size()`（包大小上限）。

## 有效性与大小限制

`effective()` 要求网络信息和负载的 `size()` 均非零；二者各自大小都必须小于 `LimSize`，并且负载大小不能超过 `LimSize - 网络信息大小`。不满足条件时，`size()`、`net_info_size()` 和 `data_size()` 返回 `0`。`data_buf()` 与 `net_info_buf()` 本身仍直接转发底层缓冲区指针。

## 序列化接口

类通过 `using` 声明公开基类的 `save()`、`load()`、`compatibility_save()` 和 `cypher()`。基类负责数据序列化及数据元信息处理；本类额外承载网络/所有者信息。

```cpp
using packet_type =
    yggr::network::network_packet<ArchivePartner, DataInfoDef, NetInfo>;

packet_type packet(net_info);
packet.save(payload);
```

`ArchivePartner`、`DataInfoDef`、`NetInfo` 和 `payload` 需替换为项目中的具体类型和值。

## 任务中心与交换支持

- 嵌套的 `owner_info_getter`、`owner_id_getter`、`data_info_getter`、`data_id_getter` 和 `data_ver_getter` 提供对应信息的取值器。
- `task_real_data_getter` 针对 `network_packet` 特化，将包本身作为真实任务数据返回。
- `swap_support::swap` 转发到成员 `swap()`，并通过 `yggr::network`、`std` 和 `boost` 命名空间提供交换函数的可见性。

## 注意事项

- `Size` 需满足整数且无符号的编译期约束。
- `NetInfo` 必须满足类中转发调用的接口要求；相关解析器还需提供其声明的类型和解析操作。
- `effective()` 对网络信息大小和负载大小分别采用严格小于上限的检查，组合大小则允许等于上限。
