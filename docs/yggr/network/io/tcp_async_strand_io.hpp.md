# tcp_async_strand_io.hpp 文档

## 文件简介

`yggr::network::io::tcp_async_strand_io` 是基于 Boost.Asio 的 TCP 异步 I/O 基类模板，继承自连接器类型 `Linker`。它通过发送队列处理异步写入，按包标签支持固定长度包和动态长度包的接收，并用 `strand` 串行执行异步操作的完成回调。

此类的构造函数、析构函数和主要 I/O 操作均为 `protected`，通常由更高层的连接或会话类型继承并封装使用。

## 模板参数

```cpp
template<typename Linker, typename OPacket, typename IPacket>
class tcp_async_strand_io;
```

- `Linker`：连接器基类，需提供本类使用的协议、服务、socket、endpoint、link 初始化及 link 类型，并支持 `get_link()` 和 `close()` 等操作。
- `OPacket`：发送包类型，须提供 `buf_type`、`packet_tag_type`、`size()` 和相应的数据缓冲访问接口。
- `IPacket`：接收包类型，须提供 `buf_type`、`packet_tag_type` 及与包布局匹配的静态或动态接收接口。

编译期检查要求 `Linker::service_type` 与 `Linker::link_init_type` 相同，且发送包和接收包的 `buf_type` 相同。包类型的 `packet_tag_type` 决定使用静态包还是动态包流程。

## 主要类型别名

- `linker_type`、`opacket_type`、`ipacket_type`：三个模板参数。
- `send_data_type` / `recv_data_type`：分别对应 `OPacket` / `IPacket`。
- `protocol_tag_type`、`service_type`、`socket_type`、`endpoint_type`、`link_type` 等：从 `Linker` 获取。
- `data_buf_type`：发送包和接收包共同的缓冲区类型。

## 发送

派生类可调用 `send_packet(pak, handler)` 将非空包交给内部 `opackets_queue` 排队。队列通过 `exec_send_packet()` 调用实际写入逻辑；`next_send()` 用于推进队列，`close()` 会清空发送队列并关闭底层 link。

- **静态包**：将 `pak.data_buf()` 和 `pak.size()` 组成一个 Asio 常量缓冲区，使用 `boost::asio::async_write` 发送。
- **动态包**：将网络字节序的 `size_container`、网络信息缓冲区和数据缓冲区组成三个缓冲区，按顺序使用 `async_write` 发送。

发送完成 handler 由 `_strand.wrap(handler)` 包装，在对应 strand 上执行。

## 接收

派生类通过 `recv_packet<Pak>(handler)` 发起接收。接收缓冲区从该模板实例共享的静态 `safe_buffered_object` 队列中取出，完成后归还。

### 静态包

1. 从 `Pak::buf_size()` 获取固定接收长度。
2. 使用 `async_read` 读取指定长度；若一次读取未完成且没有错误，则继续读取剩余数据。
3. 读取完成后用缓冲区构造 `Pak`，归还缓冲区，并调用用户回调。

### 动态包

1. 先读取 `Pak::size_container_size()` 个字节作为长度容器，并转换到主机字节序。
2. 检查长度容器有效性、区域大小及缓冲区最大容量；无效长度会通过错误码回调报告。
3. 调整接收缓冲区大小，再读取网络信息和数据负载。
4. 由网络信息区构造 `net_info`，并与数据范围一起构造 `Pak`；随后归还缓冲区并调用用户回调。

## 接收回调与错误处理

接收 handler 以 tuple 风格传入：

- 第 0 个元素接收 `(error_code, pak)`。
- 第 1 个元素为无参数回调，在部分异步读取错误路径中调用。

缓冲区不可用、包长度非法或读取失败时，会构造相应的 Boost.System 错误码并调用第 0 个 handler。部分读取失败路径还会通过 `YGGR_PP_NETWORK_IO_ERROR_DEF("tcp_async_strand_io")` 定义的错误机制抛出接收错误。调用方应在上层处理错误码及该错误机制可能产生的异常。

## 线程与对象生命周期

- `_strand` 用于串行化异步完成 handler；发送请求另由 `_out_queue` 排队。
- 这些机制不替代对 `Linker` 及上层共享状态的线程安全管理。
- 异步接收回调绑定时使用 `boost::shared_from_raw(this)`；使用该类的派生对象时，应遵循项目对该生命周期管理方式的要求，确保异步操作期间对象仍有效。
- 接收缓冲区队列是类模板实例的静态成员，同一模板实例的多个对象共享该缓冲区池。

## 使用说明

该类本身不提供公开构造入口。应由派生连接/会话类在其构造和接口中处理 `link_init_type`，并在适当位置调用受保护的 `send_packet()`、`recv_packet()` 和 `close()`。`OPacket` / `IPacket` 必须与对应的静态或动态包格式及缓冲区接口一致。
