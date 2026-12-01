//size_container.hpp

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

#ifndef __YGGR_NETWOR_SIZE_CONTAINER_HPP__
#define __YGGR_NETWOR_SIZE_CONTAINER_HPP__

#include <yggr/base/yggrdef.h>
#include <yggr/base/static_constant.hpp>

#include <yggr/utility/copy_or_move_or_swap.hpp>
#include <yggr/mplex/static_assert.hpp>
#include <yggr/network/hn_conv.hpp>

#include <boost/mpl/integral_c.hpp>

#include <boost/type_traits/is_integral.hpp>
#include <boost/type_traits/is_unsigned.hpp>


namespace yggr
{
namespace network
{

/*
Explanation of SizeLim: 
	The default setting is 128KB. In the worst-case scenario on a 32-bit system with a single server handling 10,000 users, 
	each linker would need to allocate a cache, which is estimated to use over 1GB of memory for receiving packets.
	However, since packet caching uses an object pool, it won't actually reach this theoretical maximum. 
	In practice, adjustments should also be made according to the hardware, operating system, and the maximum packet size in the protocol. 

	Don't directly change the default value here; instead, set your own SizeLim when defining "network_packet".
*/

template<typename Size = u32, Size SizeLim = static_cast<Size>(128) << 10 /*128 KB*/>
class size_container
{
	BOOST_MPL_ASSERT((boost::is_integral<Size>));
	BOOST_MPL_ASSERT((boost::is_unsigned<Size>));

public:
	typedef Size size_type;
	typedef boost::mpl::integral_c<size_type, SizeLim> size_limit_type;

	YGGR_STATIC_CONSTANT(size_type, E_length = sizeof(size_type) * 3);

private:
	typedef size_container this_type;
	BOOST_COPYABLE_AND_MOVABLE(this_type)

public:
	size_container(void)
		: _size_t_size(sizeof(yggr::ser_size_type)),
			_info_size(size_type()),
			_data_size(size_type())
	{
	}

	size_container(const size_type& info_size,
					const size_type& data_size)
		: _size_t_size(sizeof(yggr::ser_size_type)),
			_info_size(info_size),
			_data_size(data_size)
	{
	}

	template<typename Buffer>
	size_container(const Buffer& buf)
		: _size_t_size(),
			_info_size(),
			_data_size()
	{
		assert(buf.size() >= this_type::E_length);
		memcpy(&_buf[0], &buf[0], E_length);
	}

	template<typename InputIter>
	size_container(InputIter s, InputIter e)
	{
		assert((e - s >= E_length));
		memcpy(&_buf[0], &(*s), E_length);
	}

	size_container(BOOST_RV_REF(this_type) right)
		: _size_t_size(boost::move(right._size_t_size)),
			_info_size(boost::move(right._info_size)),
			_data_size(boost::move(right._data_size))
	{
	}

	size_container(const this_type& right)
		: _size_t_size(right._size_t_size),
			_info_size(right._info_size),
			_data_size(right._data_size)
	{
	}

private:
	size_container(const size_type& size_t_size,
					const size_type& info_size,
					const size_type& data_size)
		: _size_t_size(size_t_size),
			_info_size(info_size),
			_data_size(data_size)
	{
	}

public:
	~size_container(void)
	{
	}

public:
	template<typename Buffer> inline
	this_type& operator=(const Buffer& buf)
	{
		assert(buf.size() >= this_type::E_length);
		memcpy(&_buf[0], &buf[0], E_length);
		return *this;
	}

	inline this_type& operator=(BOOST_RV_REF(this_type) right)
	{
		this_type& right_ref = right;
		if(this == boost::addressof(right_ref))
		{
			return *this;
		}

		copy_or_move_or_swap(_size_t_size, boost::move(right._size_t_size));
		copy_or_move_or_swap(_info_size, boost::move(right._info_size));
		copy_or_move_or_swap(_data_size, boost::move(right._data_size));

		return *this;
	}

	inline this_type& operator=(const this_type& right)
	{
		if(this == boost::addressof(right))
		{
			return *this;
		}

		_size_t_size = right._size_t_size;
		_info_size = right._info_size;
		_data_size = right._data_size;
		return *this;
	}

public:
	inline void swap(BOOST_RV_REF(this_type) right)
	{
		this_type& right_ref = right;
		this_type::swap(right_ref);
	}

	inline void swap(this_type& right)
	{
		if(this == boost::addressof(right))
		{
			return;
		}

		yggr::swap(_size_t_size, right._size_t_size);
		yggr::swap(_info_size, right._info_size);
		yggr::swap(_data_size, right._data_size);
	}

public:
	inline bool effective(void) const
	{
		return
			sizeof(yggr::ser_size_type) == _size_t_size
			&& _info_size
			&& _data_size
			&& _info_size < size_limit_type::value
			&& _data_size < size_limit_type::value
			&& _data_size <= size_limit_type::value - _info_size;
	}

public:
	inline size_type& info_size(void)
	{
		return _info_size;
	}

	inline size_type info_size(void) const
	{
		return _info_size;
	}

	inline size_type& data_size(void)
	{
		return _data_size;
	}

	inline size_type data_size(void) const
	{
		return _data_size;
	}

	inline size_type count_size(void) const
	{
		return this_type::effective()? _info_size + _data_size : 0;
	}

	YGGR_STATIC_CONSTEXPR_OR_INLINE_STATIC size_type size(void)
	{
		return this_type::E_length;
	}

	YGGR_STATIC_CONSTEXPR_OR_INLINE_STATIC size_type size_size(void)
	{
		return sizeof(size_type);
	}

	YGGR_STATIC_CONSTEXPR_OR_INLINE_STATIC size_type limit_size(void)
	{
		return size_limit_type::value;
	}

	inline u8* buf(void)
	{
		return _buf;
	}

	inline const u8* buf(void) const
	{
		return _buf;
	}

public:
	inline this_type hton(void) const
	{
		return
			this_type(
				yggr::network::hton(_size_t_size),
				yggr::network::hton(_info_size),
				yggr::network::hton(_data_size));
	}

	inline this_type ntoh(void) const
	{
		return
			this_type(
				yggr::network::ntoh(_size_t_size),
				yggr::network::ntoh(_info_size),
				yggr::network::ntoh(_data_size));
	}

private:
	union
	{
		struct
		{
			size_type _size_t_size;
			size_type _info_size;
			size_type _data_size;
		};

		u8 _buf[E_length];
	};
};

} // namespace network
} // namespace yggr

namespace yggr
{
namespace network
{
namespace swap_support
{

template<typename Size, Size SizeLim> inline
void swap(size_container<Size, SizeLim>& l, size_container<Size, SizeLim>& r)
{
	l.swap(r);
}

} // namespace swap_support

using swap_support::swap;

} // namespace network
} // namespace yggr

namespace std
{
	using ::yggr::network::swap_support::swap;
} // namespace std

namespace boost
{
	using ::yggr::network::swap_support::swap;
} // namespace boost

#endif //__YGGR_NETWOR_SIZE_CONTAINER_HPP__
