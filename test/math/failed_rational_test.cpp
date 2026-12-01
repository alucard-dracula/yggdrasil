// failed_rational_test.cpp

#include <test/wait_any_key/wait_any_key.hpp>

#include <yggr/math/rational.hpp>

#ifdef _MSC_VER
#	include <vld.h>
#endif //_MSC_VER


int main(int argc, char* argv[])
{

	typedef yggr::rational<yggr::s32> rational_type;

	rational_type failed_val = yggr::math::gen_failed_rational<yggr::s32>();

	rational_type zero_val(0);

	yggr_test_assert(failed_val != zero_val);
	yggr_test_assert(yggr::math::failed_rational_cref<yggr::s32>() != zero_val);
	yggr_test_assert(yggr::math::failed_rational_cref<yggr::s32>() == failed_val);
	yggr_test_assert(yggr::math::failed_rational_ref<yggr::s32>() != zero_val);
	yggr_test_assert(yggr::math::failed_rational_ref<yggr::s32>() == failed_val);

	yggr_test_assert(yggr::math::failed_rational_cref<yggr::s32>() == yggr::math::failed_rational_ref<yggr::s32>());
	yggr_test_assert(
		boost::addressof(yggr::math::failed_rational_cref<yggr::s32>())
		!= boost::addressof(yggr::math::failed_rational_ref<yggr::s32>()));

	wait_any_key(argc, argv);
	return 0;
}