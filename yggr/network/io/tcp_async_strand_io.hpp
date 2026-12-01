//tcp_async_strand_io.hpp

/****************************************************************************
Copyright (c) 2010-2024 yggdrasil

author: xu yang

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
****************************************************************************/

#ifndef __YGGR_NETWORK_IO_TCP_ASYNC_STRAND_IO_HPP__
#define __YGGR_NETWORK_IO_TCP_ASYNC_STRAND_IO_HPP__

#include <yggr/base/yggrdef.h>

#include <yggr/network/type_traits/tags.hpp>
#include <yggr/network/packets_support/packets_queue.hpp>
#include <yggr/network/io/io_error_def.hpp>

#include <yggr/system_controller/system_code.hpp>

#include <yggr/container/array.hpp>
#include <yggr/safe_container/safe_buffered_object.hpp>

#include <yggr/bind/bind.hpp>
#include <yggr/move/move.hpp>

#include <yggr/smart_ptr_ex/shared_ptr.hpp>
#include <yggr/utility/args_holder_nv.hpp>
#include <yggr/tuple/tuple.hpp>

#include <yggr/ppex/friend.hpp>
#include <yggr/mplex/static_assert.hpp>

#include <boost/smart_ptr/enable_shared_from_raw.hpp>
#include <boost/type_traits/is_same.hpp>

namespace yggr
{
namespace network
{
namespace io
{

template<typename Linker,
			typename OPacket,
			typename IPacket>
class tcp_async_strand_io
	: public Linker
{
public:

	typedef Linker linker_type;
	typedef OPacket opacket_type;
	typedef IPacket ipacket_type;

	typedef typename linker_type::protocol_tag_type protocol_tag_type;
	typedef typename linker_type::service_type service_type;
	typedef typename linker_type::protocol_type protocol_type;
	typedef typename linker_type::socket_type socket_type;
	typedef typename linker_type::endpoint_type endpoint_type;
	typedef typename linker_type::link_address_type link_address_type;
	typedef typename linker_type::deadline_timer_type deadline_timer_type;

	typedef typename linker_type::link_init_type link_init_type;
	typedef typename linker_type::link_type link_type;
	
	typedef opacket_type send_data_type;
	typedef ipacket_type recv_data_type;

private:
	BOOST_MPL_ASSERT((boost::is_same<service_type, link_init_type>));

	typedef yggr::network::type_traits::tag_pak_static tag_static_type;
	typedef yggr::network::type_traits::tag_pak_dynamic tag_dynamic_type;

private:
	typedef typename recv_data_type::buf_type recv_buf_type;
	typedef recv_buf_type wrap_recv_buf;

	typedef wrap_recv_buf wrap_recv_buf_type;
	typedef safe_container::safe_buffered_object<wrap_recv_buf_type> recv_buf_queue_type;

	typedef typename service_type::strand strand_type;
	typedef ::yggr::shared_ptr<recv_data_type> recv_data_ptr_type;
	typedef typename send_data_type::buf_type send_data_buf_type;
	typedef typename recv_data_type::buf_type recv_data_buf_type;

	BOOST_MPL_ASSERT((boost::is_same<send_data_buf_type, recv_data_buf_type>));

public:
	typedef send_data_buf_type data_buf_type;

private:
	YGGR_PP_NETWORK_IO_ERROR_DEF("tcp_async_strand_io")

private:
	typedef utility::basic_args_holder_nv basic_args_holder_nv_type;

private:
	typedef tcp_async_strand_io this_type;

private:
	typedef yggr::network::packets_support::opackets_queue<this_type> out_queue_type;
	
	YGGR_PP_FRIEND_TYPENAME(out_queue_type);
	
	template<typename T1, typename T2, typename T3>
	friend class packets_support::detail::opacket_container;

protected:
	explicit tcp_async_strand_io(link_init_type& link_init)
		: linker_type(link_init), _strand(link_init)
	{
	}

	~tcp_async_strand_io(void)
	{
	}

protected:
	template<typename Pak, typename Handler> inline
	void send_packet(Pak& pak, const Handler& handler)
	{
		if(pak.size())
		{
			_out_queue.send_packet(*this, pak, handler);
		}
	}

	inline void next_send(void)
	{
		_out_queue.next_send(*this);
	}

	template<typename Pak, typename Tuple_Handler> inline
	void recv_packet(const Tuple_Handler& handler)
	{
		typedef Pak pak_type;
		typedef typename pak_type::packet_tag_type tag_type;

		this_type::prv_recv_packet<pak_type>(handler, static_cast<tag_type*>(0));
	}

	inline void close(void)
	{
		_out_queue.clear();
		linker_type::close();
	}

private:
	template<typename Pak, typename Handler> inline
	void exec_send_packet(Pak& pak, const Handler& handler)
	{
		typedef Pak pak_type;
		typedef typename pak_type::packet_tag_type tag_type;

		if(pak.size())
		{
			this_type::prv_send_packet(pak, handler, static_cast<tag_type*>(0));
		}
	}

private:
	template<typename Pak, typename Handler>
	void prv_send_packet(Pak& pak, const Handler& handler, const tag_static_type*)
	{
		::yggr::array<boost::asio::const_buffer, 1> bufs;

		if(pak.size() && pak.data_buf())
		{
			bufs[0] = boost::asio::const_buffer(
						reinterpret_cast<const void*>(pak.data_buf()),
						static_cast<size_t>(pak.size()));
		}

		boost::asio::async_write(linker_type::get_link(), bufs, _strand.wrap(handler));
	}

	template<typename Pak, typename Handler>
	void prv_send_packet(Pak& pak, const Handler& handler, const tag_dynamic_type*)
	{
		typedef Pak pak_type;
		typedef typename pak_type::size_container_type size_container_type;
		typedef typename pak_type::net_info_type net_info_type;

		if(!pak.size())
		{
			return;
		}

		size_container_type size_cont = yggr::network::hton(size_container_type(pak.net_info_size(), pak.data_size()));

		const net_info_type& net_info = pak.net_info();

		::yggr::array<boost::asio::const_buffer, 3> bufs;

		if(size_cont.buf() && net_info.buf() && pak.data_buf())
		{
			bufs[0] = boost::asio::const_buffer(
						reinterpret_cast<const void*>(size_cont.buf()),
						static_cast<std::size_t>(pak_type::size_container_size()));

			bufs[1] = boost::asio::const_buffer(
						reinterpret_cast<const void*>(net_info.buf()),
						static_cast<std::size_t>(net_info.buf_size()));

			bufs[2] = boost::asio::const_buffer(
						reinterpret_cast<const void*>(pak.data_buf()),
						static_cast<std::size_t>(pak.data_size()));
		}

		boost::asio::async_write(linker_type::get_link(), bufs, _strand.wrap(handler));
	}

	// static recv
	template<typename Pak, typename Tuple_Handler>
	void prv_recv_packet(const Tuple_Handler& handler, const tag_static_type*)
	{
		typedef Pak pak_type;
		typedef typename pak_type::size_type size_type;
		
		typedef Tuple_Handler handler_type;
		typedef utility::args_holder_nv<handler_type> holder_handler_type;

		typedef typename recv_buf_queue_type::obj_ptr_type recv_buf_ptr_type;

		recv_buf_ptr_type precv_buf = _s_recv_buf_queue.drop();

		if(!precv_buf)
		{
			boost::system::error_code err(boost::asio::error::no_buffer_space);
			pak_type pak;
			yggr::get<0>(handler)(err, pak);
			return;
		}

		assert(!pak_type::size_size());
		size_type buf_size = pak_type::buf_size();
		if(!buf_size)
		{
			_s_recv_buf_queue.back(precv_buf);
			boost::system::error_code err(boost::asio::error::no_buffer_space);
			pak_type pak;
			yggr::get<0>(handler)(err, pak);
			return;
		}

		precv_buf->resize(buf_size);
		::yggr::array<boost::asio::mutable_buffer, 1> bufs;
		bufs[0] = boost::asio::mutable_buffer(
					reinterpret_cast<void*>(boost::addressof((*precv_buf)[0])), 
					buf_size);

		holder_handler_type any_handler(handler);

		boost::asio::async_read(
			linker_type::get_link(),
			bufs,
			_strand.wrap(
				boost::bind(
					&this_type::handler_recv_data_of_static
					<	pak_type,
						recv_buf_ptr_type,
						handler_type
					>,
					boost::shared_from_raw(this),
					boost::asio::placeholders::error, 
					buf_size,
					boost::asio::placeholders::bytes_transferred, 
					precv_buf,
					any_handler ) ) );
	}

	template<typename Pak, typename Recv_Buf_Ptr, typename Tuple_Handler>
	void handler_recv_data_of_static(const boost::system::error_code& e,
										std::size_t need_bytes_trans,
										std::size_t real_bytes_trans,
										Recv_Buf_Ptr precv_buf,
										const basic_args_holder_nv_type& any_handler)
	{
		typedef Pak pak_type;
		typedef typename pak_type::size_type size_type;
		typedef Recv_Buf_Ptr recv_buf_ptr_type;
		typedef Tuple_Handler handler_type;
		typedef utility::args_holder_nv<handler_type> holder_handler_type;

		assert((utility::args_holder_check<handler_type>(any_handler)));

		if(!precv_buf)
		{
			boost::system::error_code err(boost::asio::error::no_buffer_space);
			pak_type pak;
			this_type::prv_s_call_handler_0<handler_type>(any_handler, err, pak);
			return;
		}

		if(need_bytes_trans != real_bytes_trans)
		{
			if(!e)
			{
				::yggr::array<boost::asio::mutable_buffer, 1> bufs;
				bufs[0] = boost::asio::mutable_buffer(reinterpret_cast<void*>(
							boost::addressof((*precv_buf)[0])), 
							need_bytes_trans);

				boost::asio::async_read(
					linker_type::get_link(), 
					bufs,
					_strand.wrap(
						boost::bind(
							&this_type::handler_recv_data_of_static
							<
								pak_type,
								recv_buf_ptr_type,
								handler_type
							>,
							boost::shared_from_raw(this),
							boost::asio::placeholders::error,
							need_bytes_trans,
							boost::asio::placeholders::bytes_transferred,
							precv_buf,
							reinterpret_cast<const holder_handler_type&>(any_handler) ) ) );
			}
			else
			{
				_s_recv_buf_queue.back(precv_buf);
				pak_type pak;
				this_type::prv_s_call_handler_0<handler_type>(any_handler, e, pak);

				exception::exception::throw_error(
					error_maker_type::make_error(
						error_maker_type::E_invalid_recv_data, 
						"static_packet_recv_data"));

				this_type::prv_s_call_handler_1<handler_type>(any_handler);
			}
			return;
		}

		const recv_buf_type& recv_buf_cref = *precv_buf;
		pak_type pak(recv_buf_cref);
		_s_recv_buf_queue.back(precv_buf);
		this_type::prv_s_call_handler_0<handler_type>(any_handler, e, pak);
	}

	// dynamic_recv

	template<typename Pak, typename Tuple_Handler>
	void prv_recv_packet(const Tuple_Handler& handler, const tag_dynamic_type*)
	{
		typedef Pak pak_type;
		typedef typename pak_type::size_type size_type;

		typedef Tuple_Handler handler_type;
		typedef utility::args_holder_nv<handler_type> holder_handler_type;

		typedef typename recv_buf_queue_type::obj_ptr_type recv_buf_ptr_type;

		recv_buf_ptr_type precv_buf = _s_recv_buf_queue.drop();

		if(!precv_buf)
		{
			boost::system::error_code err(boost::asio::error::no_buffer_space);
			pak_type pak;
			yggr::get<0>(handler)(err, pak);
			return;
		}

		assert(pak_type::size_container_size());
		if(!pak_type::size_container_size())
		{
			_s_recv_buf_queue.back(precv_buf);
			boost::system::error_code err(boost::asio::error::invalid_argument);
			pak_type pak;
			yggr::get<0>(handler)(err, pak);
			return;
		}

		size_type size_cont_buf_size = pak_type::size_container_size();
		precv_buf->resize(size_cont_buf_size);

		::yggr::array<boost::asio::mutable_buffer, 1> bufs;

		bufs[0] = boost::asio::mutable_buffer(
					reinterpret_cast<void*>(boost::addressof((*precv_buf)[0])), 
					size_cont_buf_size);

		holder_handler_type any_handler(handler);
		boost::asio::async_read(
			linker_type::get_link(), 
			bufs,
			_strand.wrap(
				boost::bind(
					&this_type::handler_recv_size
					<
						pak_type,
						recv_buf_ptr_type,
						handler_type
					>,
					boost::shared_from_raw(this),
					boost::asio::placeholders::error,
					size_cont_buf_size,
					boost::asio::placeholders::bytes_transferred, 
					precv_buf,
					any_handler ) ) );

	}

	template<typename Pak, typename Recv_Buf_Ptr, typename Tuple_Handler>
	void handler_recv_size(const boost::system::error_code& e,
								std::size_t need_bytes_trans,
								std::size_t real_bytes_trans,
								Recv_Buf_Ptr precv_buf,
								const basic_args_holder_nv_type& any_handler)
	{
		typedef Pak pak_type;
		typedef typename pak_type::size_type size_type;
		typedef typename pak_type::size_container_type size_container_type;
		typedef Recv_Buf_Ptr recv_buf_ptr_type;

		typedef Tuple_Handler handler_type;
		typedef utility::args_holder_nv<handler_type> holder_handler_type;

		assert((utility::args_holder_check<handler_type>(any_handler)));

		if(!precv_buf)
		{
			boost::system::error_code err(boost::asio::error::no_buffer_space);
			pak_type pak;
			this_type::prv_s_call_handler_0<handler_type>(any_handler, err, pak);
			return;
		}

		if(!e)
		{
			if(need_bytes_trans != real_bytes_trans)
			{
				::yggr::array<boost::asio::mutable_buffer, 1> bufs;
				bufs[0] = boost::asio::mutable_buffer(
							reinterpret_cast<void*>(boost::addressof((*precv_buf)[0])), 
							need_bytes_trans);

				boost::asio::async_read(
					linker_type::get_link(), 
					bufs,
					_strand.wrap(
						boost::bind(
							&this_type::handler_recv_size
							<
								pak_type,
								recv_buf_ptr_type,
								handler_type
							>,
							boost::shared_from_raw(this),
							boost::asio::placeholders::error,
							need_bytes_trans,
							boost::asio::placeholders::bytes_transferred,
							precv_buf,
							reinterpret_cast<const holder_handler_type&>(any_handler) ) ) );
				return;
			}

			size_container_type size_cont(yggr::network::ntoh(size_container_type(*precv_buf)));

			size_type count_buf_size = size_cont.count_size();

			if(!count_buf_size)
			{
				_s_recv_buf_queue.back(precv_buf);

				boost::system::error_code err(boost::asio::error::invalid_argument);
				pak_type pak;		
				this_type::prv_s_call_handler_0<handler_type>(any_handler, err, pak);
				return;
			}

			size_type header_buf_size = size_cont.info_size();
			size_type data_buf_size = size_cont.data_size();

			if(count_buf_size - header_buf_size != data_buf_size
			   || precv_buf->max_size() < count_buf_size)
			{
				_s_recv_buf_queue.back(precv_buf);
				boost::system::error_code err(boost::asio::error::message_size);
				pak_type pak;
				this_type::prv_s_call_handler_0<handler_type>(any_handler, err, pak);
				return;
			}

#	if defined(_DEBUG)
			try {
#	endif // _DEBUG
			precv_buf->resize(count_buf_size);
#	if defined(_DEBUG)
			} catch(...) { assert(false); }
#	endif // _DEBUG

			if(!(header_buf_size && data_buf_size && count_buf_size == precv_buf->size()))
			{
				_s_recv_buf_queue.back(precv_buf);
				boost::system::error_code err(boost::asio::error::no_buffer_space);
				pak_type pak;
				this_type::prv_s_call_handler_0<handler_type>(any_handler, err, pak);
				return;
			}

			::yggr::array<boost::asio::mutable_buffer, 2> bufs;
			bufs[0] = boost::asio::mutable_buffer(
						reinterpret_cast<void*>(boost::addressof((*precv_buf)[0])),
						header_buf_size);

			bufs[1] = boost::asio::mutable_buffer(
						reinterpret_cast<void*>(boost::addressof((*precv_buf)[0]) + header_buf_size),
						data_buf_size);

			boost::asio::async_read(
				linker_type::get_link(), 
				bufs,
				_strand.wrap(
					boost::bind(
						&this_type::handler_recv_data_of_dynamic
						<
							pak_type,
							recv_buf_ptr_type,
							handler_type
						>,
						boost::shared_from_raw(this),
						boost::asio::placeholders::error,
						count_buf_size,
						boost::asio::placeholders::bytes_transferred,
						size_cont,
						precv_buf,
						reinterpret_cast<const holder_handler_type&>(any_handler) ) ) );

			return;
		}

		_s_recv_buf_queue.back(precv_buf);
		
		pak_type pak;
		this_type::prv_s_call_handler_0<handler_type>(any_handler, e, pak);

		exception::exception::throw_error(
			error_maker_type::make_error(
				error_maker_type::E_invalid_recv_size, 
				"dynamic_packet_recv_size"));

		this_type::prv_s_call_handler_1<handler_type>(any_handler);
	}

	template<typename Pak, typename Recv_Buf_Ptr, typename Tuple_Handler>
	void handler_recv_data_of_dynamic(const boost::system::error_code& e,
										std::size_t need_bytes_trans,
										std::size_t real_bytes_trans,
										const typename Pak::size_container_type& size_cont,
										Recv_Buf_Ptr precv_buf,
										const basic_args_holder_nv_type& any_handler)
	{
		typedef Pak pak_type;
		typedef typename pak_type::size_type size_type;
		typedef typename pak_type::net_info_type net_info_type;
		typedef Recv_Buf_Ptr recv_buf_ptr_type;

		typedef Tuple_Handler handler_type;
		typedef utility::args_holder_nv<handler_type> holder_handler_type;

		assert((utility::args_holder_check<handler_type>(any_handler)));

		if(!precv_buf)
		{
			boost::system::error_code err(boost::asio::error::no_buffer_space);
			pak_type pak;
			this_type::prv_s_call_handler_0<handler_type>(any_handler, err, pak);
			return;
		}

		size_type info_buf_size = size_cont.info_size();
		size_type data_buf_size = size_cont.data_size();

		if(need_bytes_trans != real_bytes_trans)
		{
			if(!e)
			{
				::yggr::array<boost::asio::mutable_buffer, 1> bufs;

				bufs[0] = boost::asio::mutable_buffer(
							reinterpret_cast<void*>(boost::addressof((*precv_buf)[0])),
							info_buf_size);

				bufs[1] = boost::asio::mutable_buffer(
							reinterpret_cast<void*>(boost::addressof((*precv_buf)[0]) + info_buf_size),
							data_buf_size);

				boost::asio::async_read(
					linker_type::get_link(), 
					bufs,
					_strand.wrap(
						boost::bind(
							&this_type::handler_recv_data_of_dynamic
							<
								pak_type,
								recv_buf_ptr_type,
								handler_type
							>,
							boost::shared_from_raw(this),
							boost::asio::placeholders::error,
							need_bytes_trans,
							boost::asio::placeholders::bytes_transferred,
							size_cont,
							precv_buf,
							reinterpret_cast<const holder_handler_type&>(any_handler) ) ) );
			}
			else
			{
				_s_recv_buf_queue.back(precv_buf);

				pak_type pak;
				this_type::prv_s_call_handler_0<handler_type>(any_handler, e, pak);

				exception::exception::throw_error(
					error_maker_type::make_error(
						error_maker_type::E_invalid_recv_data, 
						"dynamic_packet_recv_data"));

				this_type::prv_s_call_handler_1<handler_type>(any_handler);
			}
			return;
		}

		net_info_type net_info;
		net_info.assign(
			boost::addressof((*precv_buf)[0]), 
			boost::addressof((*precv_buf)[0]) + info_buf_size);
		
		pak_type pak(boost::move(net_info),
						boost::addressof((*precv_buf)[0]) + info_buf_size,
						boost::addressof((*precv_buf)[0]) + need_bytes_trans);

		_s_recv_buf_queue.back(precv_buf);
		this_type::prv_s_call_handler_0<handler_type>(any_handler, e, pak);
	}

private:
	template<typename Tuple_Handler, typename Err, typename Pak> inline
	static void prv_s_call_handler_0(const basic_args_holder_nv_type& any_handler, Err& err, Pak& pak)
	{
		typedef Tuple_Handler handler_type;

		const handler_type* phandler = utility::args_holder_static_cast<handler_type>(any_handler);
		assert(phandler);
		if(phandler)
		{
			yggr::get<0>(*phandler)(err, pak);
		}
	}

	template<typename Tuple_Handler> inline
	static void prv_s_call_handler_1(const basic_args_holder_nv_type& any_handler)
	{
		typedef Tuple_Handler handler_type;

		const handler_type* phandler = utility::args_holder_static_cast<handler_type>(any_handler);
		assert(phandler);
		if(phandler)
		{
			yggr::get<1>(*phandler)();
		}
	}

private:
	strand_type _strand;
	out_queue_type _out_queue;
	static recv_buf_queue_type _s_recv_buf_queue;
};

template<typename Linker, typename OPacket, typename IPacket>
    typename tcp_async_strand_io<Linker, OPacket, IPacket>::recv_buf_queue_type
        tcp_async_strand_io<Linker, OPacket, IPacket>::_s_recv_buf_queue;

} // namespcae io
} // namespace network
} // namespace yggr

#endif //__YGGR_NETWORK_IO_TCP_ASYNC_STRAND_IO_HPP__
