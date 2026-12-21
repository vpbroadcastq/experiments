#include <type_traits>


namespace ex1 {

template<typename T>
inline constexpr bool is_signed_integer_v = std::is_integral_v<T> && std::is_signed_v<T>;

/*
1. What should is_signed_integer_v<char> evaluate to?
- Depends on platform and compiler flags.  By default, true on MSVC but false on linux.
2. Why would using std::is_signed_v<T> alone be insufficient?
- Because T might be a floating point type
3. Is the inline keyword necessary here?
- Not if this is a helper confined to a single cpp file, but since it's probably in a header, the linker needs to be able to see multiple definitions.
*/

} // namespace ex1


namespace ex2 {

template<typename T>
using noref = std::remove_reference_t<T>;

template<typename T>
using nocv = std::remove_cv_t<T>;

template<typename T>
using unqualified_t = nocv<noref<T>>;

template<typename T, typename U>
inline constexpr bool is_same_underlying_type_v
    = std::is_same_v<nocv<noref<T>>,nocv<noref<U>>>;

static_assert(is_same_underlying_type_v<int, int>);
static_assert(is_same_underlying_type_v<int, const int>);
static_assert(is_same_underlying_type_v<int&, int>);
static_assert(is_same_underlying_type_v<int&&, int&>);
static_assert(is_same_underlying_type_v<const int&, volatile int&&>);
static_assert(is_same_underlying_type_v<const volatile int&, int>);

static_assert(is_same_underlying_type_v<int*, int* const>);
static_assert(is_same_underlying_type_v<int*&, int*>);
static_assert(is_same_underlying_type_v<const int*, const int* const&>);

static_assert(!is_same_underlying_type_v<int, unsigned int>);
static_assert(!is_same_underlying_type_v<int, double>);
static_assert(!is_same_underlying_type_v<int, int*>);
static_assert(!is_same_underlying_type_v<int*, const int*>);
static_assert(!is_same_underlying_type_v<int[3], int*>);
static_assert(!is_same_underlying_type_v<int[3], int[4]>);


/*
 1  Does the order in which you remove references and cv-qualifiers matter? Why?
 - Yes.  You have to remove the reference first.  std::remove_cv_t won't do anything to a reference to a cv-qualified object
   because the reference itself isn't what is cv-qualified.  Same with a pointer to a cv-qualified type
 2. Why wouldn't std::decay_t be appropriate for this exercise?
 - std::decay_t is going to remove the reference but not the cv qualification
 3. What is the difference between const int* and int* const from the perspective of std::remove_const_t?
 - The first will leave you with a const int*, the second will leave you with an int*
*/
}  // namespace ex2

namespace ex3{

template<typename T>
constexpr std::enable_if_t<std::is_integral_v<T>,T> double_val(T val) {
    return 2*val;
}

/*
1. What is the difference between std::enable_if<true, int> and std::enable_if_t<true, int>?
- std::enable_if is a struct with member alias definitoons for "value" and "type".  std::enable_if_t is a type alias equivalent
  to its second template argument.
2. What happens when the compiler attempts to instantiate std::enable_if_t<false, int>?
- There is no "false" specialization of the type alias, so it fails
3. Why would putting a static_assert(std::is_integral_v<T>) inside the function body be an inadequate solution to this problem?
- Because the static_assert is not evaluated until after overload resolution.  The template would be selected, compilation would
  fail, but other members of the overload set would not be explored
*/
} // namespace ex3



namespace ex4 {
template<typename T, typename U = std::enable_if_t<std::is_integral_v<T>,void>>
constexpr T double_val(T val) {
    return 2*val;
}

auto x = double_val(7);

/*
1. Does the second template parameter need a name?
- Apparently not
2. What is the second template argument of std::enable_if_t if you omit it?
- void
3. Suppose a particularly mischievous caller writes the following. Will your implementation prevent it from compiling?
double_value<double, void>(3.14);
- No.
*/

//auto x = double_val(7);


} // namespace ex4



namespace ex5 {

template<typename T, std::enable_if_t<std::is_integral_v<T>,int> = 0>
constexpr T double_val(T val) {
    return 2*val;
}

auto x = double_val(7);
//auto y = double_val<double>(7.0);

/*
1. Does the non-type template parameter need a name?
- Apparently not
2. Why can a caller no longer circumvent the constraint by explicitly supplying the second template argument?
- Because the type of the second argument is a function of the type of the first argument; it is not independently variable and
  can not be specified by the user.
3. Is the choice of int significant? Could we use bool instead, with an appropriate default value?
- You could use whatever type you want (so long as it is compatible with the NTTP restrictions)
*/

} // namespace ex5



namespace ex6 {

enum class NumberKind {
    Integral,
    FloatingPoint
};

template<typename T, std::enable_if_t<std::is_integral_v<T>,int> u = 7>
constexpr NumberKind classify(T val) {
    return NumberKind::Integral;
}

template<typename T, std::enable_if_t<std::is_floating_point_v<T>,int> u = 7>
constexpr NumberKind classify(T val) {
    return NumberKind::FloatingPoint;
}

static_assert(classify(42) == NumberKind::Integral);
static_assert(classify(42u) == NumberKind::Integral);
static_assert(classify('a') == NumberKind::Integral);
static_assert(classify(true) == NumberKind::Integral);
static_assert(classify(3.14) == NumberKind::FloatingPoint);
static_assert(classify(3.14f) == NumberKind::FloatingPoint);
static_assert(classify(3.14L) == NumberKind::FloatingPoint);

template<typename T, std::enable_if_t<std::is_floating_point_v<T> || std::is_integral_v<T>,int> u = 7>
constexpr NumberKind classify_alternate_approach(T val) {
    if constexpr(std::is_integral_v<T>) {
        return NumberKind::Integral;
    }
    return NumberKind::FloatingPoint;
}

static_assert(classify_alternate_approach(42) == NumberKind::Integral);
static_assert(classify_alternate_approach(42u) == NumberKind::Integral);
static_assert(classify_alternate_approach('a') == NumberKind::Integral);
static_assert(classify_alternate_approach(true) == NumberKind::Integral);
static_assert(classify_alternate_approach(3.14) == NumberKind::FloatingPoint);
static_assert(classify_alternate_approach(3.14f) == NumberKind::FloatingPoint);
static_assert(classify_alternate_approach(3.14L) == NumberKind::FloatingPoint);

/*
1. Would the technique from Exercise 4 work here? Actually try it and explain the result.
- If you define two templates, one with an integral default type and the other with a floating point default type, no,
  because you get function redefinition errors.  But this makes absolutely no sense
2. Would the return-type technique from Exercise 3 work here if I lifted the restrictions?
- Lifted what restrictions?
3. Suppose you accidentally replaced std::is_integral_v<T> with std::is_arithmetic_v<T> in the first overload. What
   would happen when calling classify(3.14)? Would the compiler recognize that the floating-point overload is more specific?
*/

} // namespace ex6






namespace ex7 {
enum class NumberKind {
    SignedInteger,
    UnsignedInteger,
    FloatingPoint,
    Other
};

template<typename T>
inline constexpr bool is_int_v = std::is_integral_v<T> && !std::is_same_v<T,bool> && !std::is_null_pointer_v<T>;

template<typename T, std::enable_if_t<is_int_v<T> && std::is_signed_v<T>,int> u = 1>
constexpr NumberKind classify(T val) {
    return NumberKind::SignedInteger;
}

template<typename T, std::enable_if_t<is_int_v<T> && std::is_unsigned_v<T>,int> u = 1>
constexpr NumberKind classify(T val) {
    return NumberKind::UnsignedInteger;
}

template<typename T, std::enable_if_t<std::is_floating_point_v<T>,int> u = 1>
constexpr NumberKind classify(T val) {
    return NumberKind::FloatingPoint;
}

template<typename T, std::enable_if_t<std::is_same_v<T,bool>||std::is_null_pointer_v<T>||std::is_pointer_v<T>||std::is_enum_v<T>,int> u = 1>
constexpr NumberKind classify(T val) {
    return NumberKind::Other;
}


static_assert(classify(42) == NumberKind::SignedInteger);
static_assert(classify(-42L) == NumberKind::SignedInteger);

static_assert(classify(42u) == NumberKind::UnsignedInteger);
static_assert(classify(42ULL) == NumberKind::UnsignedInteger);

static_assert(classify(3.14) == NumberKind::FloatingPoint);
static_assert(classify(3.14f) == NumberKind::FloatingPoint);

static_assert(classify(true) == NumberKind::Other);
static_assert(classify(nullptr) == NumberKind::Other);
static_assert(classify("hello") == NumberKind::Other);
static_assert(classify(NumberKind::Other) == NumberKind::Other);

/*
1. Can you leave the Other overload entirely unconstrained and rely on the other three being preferred when applicable?
- No because then you get multiple matching overloads.
2. What does std::is_unsigned_v<bool> evaluate to, and why?
- bool is unsigned because if any bit is set it evaluates to true and we want false < true.
3. Can you implement the Other overload's constraint without explicitly negating each of the other three predicates?
- I kind of did this
*/


} // namespace ex7









