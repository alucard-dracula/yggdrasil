// static_reference.hpp

/****************************************************************************
Copyright (c) 2010-2026 yggdrasil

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

#ifndef __YGGR_UTILITY_STATIC_REFERENCE_HPP__
#define __YGGR_UTILITY_STATIC_REFERENCE_HPP__

#include <yggr/base/yggrdef.h>
#include <yggr/base/obj_creator.hpp>
#include <boost/type_traits/add_reference.hpp>
#include <boost/type_traits/add_const.hpp>

namespace yggr
{
namespace utility
{

template<typename T>
struct static_reference
{
public:
	typedef T value_type;
	typedef typename obj_creator<value_type>::reference_type reference_type; 

public:
	inline static reference_type s_ref(void)
	{
		return static_create_object<value_type>(value_type());
	}
};

template<typename T>
struct static_const_reference
{
public:
	typedef T value_type;
	typedef typename obj_creator<value_type>::const_reference_type reference_type; 

public:
	inline static reference_type s_ref(void)
	{
		return static_const_create_object<value_type>(value_type());
	}
};

} // namespace utility
} // namespace yggr

#endif // __YGGR_UTILITY_STATIC_REFERENCE_HPP__
