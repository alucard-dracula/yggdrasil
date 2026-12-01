//rational.hpp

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

#ifndef __YGGR_MATH_RATIONAL_HPP__
#define __YGGR_MATH_RATIONAL_HPP__

#include <yggr/base/yggrdef.h>
#include <yggr/utility/failed_reference.hpp>

#include <boost/ref.hpp>
#include <boost/rational.hpp>

#include <boost/type_traits/add_const.hpp>
#include <boost/type_traits/add_reference.hpp>

#include <cstring>

namespace yggr
{
namespace math
{

using boost::rational;

template<typename T> inline
rational<T> gen_failed_rational(void)
{
	typedef rational<T> rational_type;

	rational_type val;
	memset(boost::addressof(val), 0, sizeof(rational_type));

	return val;
}

} // namespace math

using math::rational;

} // namespace yggr


namespace yggr
{
namespace utility
{

template<typename T>
struct failed_reference< math::rational<T> >
{
private:
	typedef T int_type;

public:
	typedef math::rational<int_type> value_type;
	typedef typename boost::add_reference<value_type>::type reference_type; 

public:
	inline static reference_type s_ref(void)
	{
		static value_type failed_val = math::gen_failed_rational<int_type>();
		return failed_val;
	}
};

template<typename T>
struct failed_const_reference< math::rational<T> >
{
private:
	typedef T int_type;

public:
	typedef math::rational<int_type> value_type;
	typedef typename boost::add_reference<const value_type>::type reference_type; 

public:
	inline static reference_type s_ref(void)
	{
		static const value_type failed_val = math::gen_failed_rational<int_type>();
		return failed_val;
	}
};

} // namespace utility
} // namespace yggr

// failed_rational
namespace yggr
{
namespace math
{

template<typename T> inline
static rational<T>& failed_rational_ref(void)
{
	typedef rational<T> value_type;
	typedef utility::failed_reference<value_type> failed_ref_type;
	return failed_ref_type::s_ref();
}

template<typename T> inline
static const rational<T>& failed_rational_cref(void)
{
	typedef rational<T> value_type;
	typedef utility::failed_const_reference<value_type> failed_ref_type;
	return failed_ref_type::s_ref();
}

} // namespace math
} // namespace yggr


#endif // __YGGR_MATH_RATIONAL_HPP__
