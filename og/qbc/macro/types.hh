//$TOKEN INTEGER

#include <cstdint>
#include <type_traits>
#include <limits>
#include <string>

    typedef std::int_least8_t   BAS_BYTE;
    typedef std::uint_least8_t  BAS_UBYTE;
    typedef std::int_least16_t  BAS_INT;
    typedef std::int_least32_t  BAS_LNG;
    typedef std::uint_least16_t BAS_UINT;
    typedef std::uint_least32_t BAS_ULONG;
    typedef std::int_least64_t  BAS_OFFS;
    typedef std::uint_least64_t BAS_UOFFS;

    typedef float BAS_SNG;
    typedef double BAS_DBL;
    typedef long double BAS_FLT;

    template<typename T> struct B_IsUnsignedType: public std::is_unsigned<T> {};
    template<> struct B_IsUnsignedType<BAS_UBYTE>: public std::true_type {};
    template<> struct B_IsUnsignedType<BAS_UINT>:  public std::true_type {};
    template<> struct B_IsUnsignedType<BAS_ULONG>: public std::true_type {};
    template<> struct B_IsUnsignedType<BAS_UOFFS>: public std::true_type {};

    template<typename T> struct B_IsFloatType: public std::is_floating_point<T> {};
    template<> struct B_IsFloatType<BAS_SNG>:  public std::true_type {};
    template<> struct B_IsFloatType<BAS_DBL>: public std::true_type {};
    template<> struct B_IsFloatType<BAS_FLT>: public std::true_type {};

    template<typename T> struct B_MinValue : public std::integral_constant<unsigned long long, std::numeric_limits<T>::min()> {};
    template<typename T> struct B_MaxValue : public std::integral_constant<unsigned long long, std::numeric_limits<T>::max()> {};
    template<> struct B_MinValue<BAS_SNG>  : public std::integral_constant<unsigned long long, 0> {};
    template<> struct B_MinValue<BAS_DBL>  : public std::integral_constant<unsigned long long, 0> {};
    template<> struct B_MinValue<BAS_FLT>  : public std::integral_constant<unsigned long long, 0> {};
    template<> struct B_MaxValue<BAS_SNG>  : public std::integral_constant<unsigned long long, 0> {};
    template<> struct B_MaxValue<BAS_DBL>  : public std::integral_constant<unsigned long long, 0> {};
    template<> struct B_MaxValue<BAS_FLT>  : public std::integral_constant<unsigned long long, 0> {};

    template<> struct B_MinValue<BAS_BYTE> : public std::integral_constant<unsigned long long, B_MaxValue<BAS_UBYTE>::value/2ul+1ul> {};
    template<> struct B_MinValue<BAS_INT>  : public std::integral_constant<unsigned long long, B_MaxValue<BAS_UINT> ::value/2ul+1ul> {};
    template<> struct B_MinValue<BAS_LNG>  : public std::integral_constant<unsigned long long, B_MaxValue<BAS_ULONG>::value/2ul+1ul> {};
    template<> struct B_MinValue<BAS_OFFS> : public std::integral_constant<unsigned long long, B_MaxValue<BAS_UOFFS>::value/2ull+1ull> {};
