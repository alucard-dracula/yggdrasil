# udp_async_strand_io.hpp 文档

## 文件简介

`yggr::network::io::udp_async_strand_io` 是继承自连接器 `Linker` 的 UDP 异步 I/O 模板。当前实现通过发送队列调用 `udp_packet_wrap` 组织发送缓冲区，并使用 Boost.Asio 的 `async_send_to` 发起发送。

此类的构造函数、析构函数和主要操作为 `protected`，通常由连接或会话派生类封装使用。

## 模板参数与约束

```cpp
template<typename Linker, typename OPacket, typename IPacket>
class udp_async_strand_io;
```

- `Linker`：提供协议、服务、socket、endpoint、连接初始化和 link 类型，以及 `get_link()` 等接口。
- `OPacket`：发送包类型，须提供 `buf_type` 和 `size()` 等发送所需接口。
- `IPacket`：接收包类型；当前类只用其 `buf_type` 参与类型检查，没有实现接收逻辑。

编译期检查要求 `Linker::socket_type` 与 `Linker::link_init_type` 相同，且 `OPacket::buf_type` 与 `IPacket::buf_type` 相同。类还使用 `Linker` 提供的 `service_type::strand` 及 `size_type`。

## 构造

提供以 `link_init_type` 初始化的构造形式，也提供带 `DHandler`、endpoint 或两者的形式。构造函数将初始化参数转发给 `Linker`，并根据 Boost.Asio 版本从 `io_service` 或 executor context 创建 strand。

## 发送流程

- `send_packet(pak, handler)`：对非空包调用内部 `opackets_queue` 排队。
- `next_send()`：通知发送队列推进后续请求。
- 队列调用 `exec_send_packet()`；该函数使用 `udp_packet_wrap<data_buf_type>` 将包转换为一个或多个输出缓冲区，逐项构造 Asio `const_buffer`，再调用 `async_send_to`，目标为 `linker_type::get_link().remote_endpoint()`。
- 完成 handler 由 `_strand.wrap(handler)` 包装。

异步操作的缓冲区要求在操作完成前持续有效。但当前实现将序列化结果存放在 `exec_send_packet()` 的局部 `data_bufs` 容器中，而 `async_send_to` 返回后该容器即销毁；因此其底层缓冲区可能在异步发送完成前失效。使用或维护此实现前，应先处理该缓冲区生命周期问题。

若 `udp_packet_wrap` 返回的某个输出缓冲区为空，当前代码会清空缓冲区容器并结束循环，随后仍调用 `async_send_to`。

## 接收与关闭

- `recv_packet()` 函数体为空，不执行接收操作。需要接收数据时，须由派生类或其他组件实现（参考 udp_connect_handler.hpp， udp_async_acceptor_handler.hpp ）。
- `close()` 只清空发送队列；源码中调用 `Linker::close()` 的语句已注释，UDP没有关闭的必要。

## 并发与生命周期

- `_strand` 用于串行执行发送完成 handler；`opackets_queue` 管理发送请求。
- strand 不会延长发送缓冲区的生命周期，也不替代对 `Linker` 或派生类其他共享状态的线程安全管理。
- `udp_packet_wrap` 的底层数据缓冲区元素要求为单字节类型。

## 使用注意

该类当前只提供发送路径，且存在异步发送缓冲区生命周期风险。不要假设其 `recv_packet()` 会接收数据，也不要在未解决缓冲区有效期前依赖异步发送结果。若需要完整收发能力，应使用或实现具有明确收发和缓冲区所有权管理的组件。
