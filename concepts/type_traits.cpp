#include <type_traits>
#include <string_view>
#include <vector>
#include <string>
#include <utility>
#include <memory>
#include <concepts>
#include <cstdint>
#include <cstddef>


//
// 12/20/2026
//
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




//
// 12/21/2026
//
namespace ex8 {


template<typename T>
constexpr std::string_view describe(T val, std::enable_if_t<std::is_integral_v<T>,void*> ={})
{
    return "integral";
}

template<typename T>
constexpr std::string_view describe(T val, std::enable_if_t<std::is_floating_point_v<T>,void*> ={})
{
    return "floating point";
}


static_assert(describe(42) == "integral");
static_assert(describe(42u) == "integral");
static_assert(describe(true) == "integral");
static_assert(describe(3.14) == "floating point");
static_assert(describe(3.14f) == "floating point");


/*
1. Why have I specified that the second parameter should be a pointer? What problem might you encounter if you simply
   used std::enable_if_t<condition> as its type?
   - You're going to get void and you probably can't have a parameter of type void.  Though you could have used, say, int.
2. Can the caller circumvent your constraint by explicitly supplying a second function argument?
   - No, because enable_if_t does not exist (enable_if has no member typedef) if its conditioon is not satisfied, so the
     function template is not even syntactically valid
3. What disadvantage does this technique have when taking the address of a function specialization? For example, would 
   the following compile?
   using Func = std::string_view (*)(int);
   Func f = &describe<int>;
   - You have to know about the second parameter when you declare the type of your function pointe.  You could use auto though:
   auto f = &describe<double>;
   - You're passing a dummy parameter which is pointless extra work (you have to load the void* into a register)
*/


} // namespace ex8




namespace ex9 {

template<typename T>
constexpr auto get_size(const T& obj) -> decltype(obj.size())
{
    return obj.size();
}

struct Potato {
    constexpr int size() const {
        return 42;
    }
};

struct Carrot {
    constexpr double size() const {
        return 3.14;
    }
};

struct Onion {
    int size;
};

struct Turnip {
    int size() {
        return 7;
    }
};


static_assert(get_size(Potato{}) == 42);
static_assert(get_size(Carrot{}) == 3.14);

static_assert(std::is_same_v<decltype(get_size(Potato{})), int>);
static_assert(std::is_same_v<decltype(get_size(Carrot{})), double>);

std::vector<int> v{1, 2, 3};
std::string s{"hello"};

auto a = get_size(v);
auto b = get_size(s);


/*
1. Why must get_size(Turnip{}) fail even though Turnip has a member function named size that accepts no arguments?
   - Because Turnip::size() is not const, but the function parameter _is_ const
2. Does evaluating the trailing return type cause size() to be called at runtime?
   - No.  What?
3. Suppose we remove the trailing return type entirely and rely on automatic return type deduction.  Would this
   still exhibit SFINAE when passed an int? Why or why not?
   - It will still not compile.  The trt syntax does not change anything.
*/


} // namespace ex9




namespace ex10 {


template<typename T>
constexpr auto has_size(const T& obj) -> decltype((obj.size(),true))
{
    return true;
}

constexpr bool has_size(...)
{
    return false;
}

static_assert(has_size(ex9::Potato{}));
static_assert(has_size(ex9::Carrot{}));

static_assert(!has_size(ex9::Onion{}));
static_assert(!has_size(ex9::Turnip{}));
static_assert(!has_size(42));
static_assert(!has_size(nullptr));
static_assert(!has_size("hello"));

struct Cabbage {
    void size() const;
};

struct Lettuce {
    std::string size() const;
};

static_assert(has_size(Cabbage{}));
static_assert(has_size(Lettuce{}));

static_assert(std::is_same_v<decltype(has_size(ex9::Potato{})), bool>);
static_assert(std::is_same_v<decltype(has_size(ex9::Carrot{})), bool>);
static_assert(std::is_same_v<decltype(has_size(Cabbage{})), bool>);


/*
1. Why does the compiler prefer the function template over the ellipsis overload whenever substitution succeeds?
   - Probably because it's "more specific"
2. Why do neither Cabbage::size() nor Lettuce::size() require a definition?
   - Because we're not actually evaluating anything
3. Is there any danger associated with using the comma operator when the left-hand operand has an arbitrary
   user-defined type?
   - Probably you have to worry about the user-defined type overloading the comma operator

I do not understand the "ellipsis overload" or its syntax.

I do not understand why defining the function template as follows does not work:
template<typename T>
constexpr auto has_size(const T& obj) -> std::enable_if_t<std::is_function_v<decltype(T::size)>,bool>
{
    return true;
}
*/

} // namespace ex10




namespace ex11 {

template<typename T>
constexpr auto measure(const T& t) -> decltype(t.length()) {
    return t.length();
}

constexpr int measure(...) {
    return -1;
}

struct A {
    constexpr int length() const {
        return 42;
    }
};

struct B {
    constexpr double length() const {
        return 3.14;
    }
};

struct C {
    int length;
};

struct D {
    constexpr int length(int multiplier) const {
        return 10 * multiplier;
    }
};

struct E {
    constexpr int length() {
        return 17;
    }
};

struct F {
    constexpr unsigned long length() const {
        return 100;
    }
};

static_assert(measure(A{}) == 42);
static_assert(measure(B{}) == 3.14);
static_assert(measure(C{}) == -1);
static_assert(measure(D{}) == -1);
static_assert(measure(E{}) == -1);
static_assert(measure(F{}) == 100);

static_assert(measure(42) == -1);
static_assert(measure(nullptr) == -1);
static_assert(measure("hello") == -1);

static_assert(std::is_same_v<decltype(measure(A{})), int>);
static_assert(std::is_same_v<decltype(measure(B{})), double>);
static_assert(std::is_same_v<decltype(measure(F{})), unsigned long>);

static_assert(std::is_same_v<decltype(measure(C{})), int>);
static_assert(std::is_same_v<decltype(measure(42)), int>);

struct G {
    constexpr G() = default;
    G(const G&) = delete;

    constexpr int length() const {
        return 99;
    }
};

constexpr G g{};
static_assert(measure(g) == 99);

} // namespace ex11



namespace ex12 {

// Write a function called can_compare that accepts two objects and returns true if the expression lhs == rhs
// is well-formed for const references to those objects, and false otherwise.

template<typename T, typename U>
constexpr auto can_compare(const T& lhs, const U& rhs) -> decltype(decltype(lhs==rhs){},true) {
    return true;
}

constexpr bool can_compare(...) {
    return false;
}


struct A {
    bool operator==(const A&) const;
};

struct B {};

struct C {
    bool operator==(int) const;
};

struct D {
    bool operator==(const D&);
};

struct E {
    int operator==(const E&) const;
};

struct F {
    bool operator==(const F&) const = delete;
};

static_assert(can_compare(1, 2));
static_assert(can_compare(1, 3.14));
static_assert(can_compare('a', 42));
static_assert(can_compare(nullptr, nullptr));

static_assert(can_compare(A{}, A{}));
static_assert(!can_compare(B{}, B{}));

static_assert(can_compare(C{}, 42));
static_assert(can_compare(42, C{}));

static_assert(!can_compare(D{}, D{}));
static_assert(can_compare(E{}, E{}));
static_assert(!can_compare(F{}, F{}));

static_assert(!can_compare(A{}, B{}));
static_assert(!can_compare(42, nullptr));

static_assert(std::is_same_v<
    decltype(can_compare(E{}, E{})), bool>);

static_assert(std::is_same_v<
    decltype(can_compare(B{}, B{})), bool>);

struct G {
    G() = default;
    G(const G&) = delete;

    bool operator==(const G&) const;
};

constexpr G g{};

static_assert(can_compare(g, g));

/*
1. Why can can_compare(A{}, A{}) be a constant expression even though A::operator== is neither constexpr nor defined?
   - It doesn't have to exist because we never evaluate it.  We are only asking if it is declared and what is its
   return type.
2. Why should can_compare(E{}, E{}) return true even though the comparison operator returns an int?
   - Why "should" it?  I mean, maybe it shouldn't, but i am solving arbitrary problems here.
3. What happens to the assertion static_assert(!can_compare(42, C{})); if you compile your solution under C++20?
   - I am using C++26
4. Suppose a user-defined operator== returns a type that overloads the comma operator. Is your implementation robust
   against that possibility?
   - No
*/


} // namespace ex12



namespace ex13 {
// "return type"
template <typename T, typename U>
using rt_noref = std::remove_reference_t<decltype(std::declval<T>()==std::declval<U>())>;

template<typename T, typename U>
constexpr auto can_compare13(const T& lhs, const U& rhs) -> decltype(static_cast<void>(std::declval<rt_noref<T,U>>()),true) {
    return true;
}

constexpr bool can_compare13(...) {
    return false;
}


static_assert(can_compare13(1, 2));
static_assert(can_compare13(1, 3.14));
static_assert(can_compare13('a', 42));
static_assert(can_compare13(nullptr, nullptr));

static_assert(can_compare13(ex12::A{}, ex12::A{}));
static_assert(!can_compare13(ex12::B{}, ex12::B{}));

static_assert(can_compare13(ex12::C{}, 42));
static_assert(can_compare13(42, ex12::C{}));

static_assert(!can_compare13(ex12::D{}, ex12::D{}));
static_assert(can_compare13(ex12::E{}, ex12::E{}));
static_assert(!can_compare13(ex12::F{}, ex12::F{}));

static_assert(!can_compare13(ex12::A{}, ex12::B{}));
static_assert(!can_compare13(42, nullptr));

static_assert(std::is_same_v<
    decltype(can_compare13(ex12::E{}, ex12::E{})), bool>);

static_assert(std::is_same_v<
    decltype(can_compare13(ex12::B{}, ex12::B{})), bool>);

struct G {
    G() = default;
    G(const G&) = delete;

    bool operator==(const G&) const;
};

constexpr G g{};

static_assert(can_compare13(g, g));


// New ex13 cases
struct H {
    int& operator==(const H&) const;
};

struct I {
    const double& operator==(const I&) const;
};

struct J {
    void operator==(const J&) const;
};

struct K {
    struct Result {
        Result() = delete;
        explicit Result(int);
    };

    Result operator==(const K&) const;
};

struct L {
    struct Result {
        double operator,(bool) const;
    };

    Result operator==(const L&) const;
};

struct M {
    struct Result {
        bool operator,(bool) const = delete;
    };

    Result operator==(const M&) const;
};

static_assert(can_compare13(H{}, H{}));
static_assert(can_compare13(I{}, I{}));
static_assert(can_compare13(J{}, J{}));
static_assert(can_compare13(K{}, K{}));
static_assert(can_compare13(L{}, L{}));
static_assert(can_compare13(M{}, M{}));

static_assert(std::is_same_v<decltype(can_compare13(H{}, H{})), bool>);
static_assert(std::is_same_v<decltype(can_compare13(I{}, I{})), bool>);
static_assert(std::is_same_v<decltype(can_compare13(J{}, J{})), bool>);
static_assert(std::is_same_v<decltype(can_compare13(K{}, K{})), bool>);
static_assert(std::is_same_v<decltype(can_compare13(L{}, L{})), bool>);
static_assert(std::is_same_v<decltype(can_compare13(M{}, M{})), bool>);

/*
1. Before compiling, predict which of these assertions your original implementation will fail.
   - ???
2. Is there any difference between the requirements imposed by the following two expressions?
   decltype(lhs == rhs)
   decltype(lhs == rhs){}
   - In the second, it has to be possible to instantiate the type (non-private, non-deleted default ctor)
3. Is a user-defined operator== that returns void actually legal C++?
   - Probably?
4. Suppose K::Result had a default constructor that was declared but never defined. Would that change the
   behavior of your original implementation?
   - Probably not, because we are always trying to work in an unevaluated context
*/

} // namespace ex13


namespace ex14 {

template<typename T, typename U>
constexpr auto can_add(const T& lhs, const U& rhs) -> decltype(static_cast<void>(lhs+rhs),true) {
    return true;
}

constexpr auto can_add(...) {
    return false;
}

struct A {
    int operator+(const A&) const;
};

struct B {
    int operator+(const B&);
};

struct C {
    int operator+(int) const;
};

struct D {
    int operator+(const D&) &&;
};

struct E {
    int operator+(const E&) const &;
};

struct F {
    void operator+(const F&) const;
};

struct G {
    struct Result {
        Result() = delete;
        int operator,(bool) const = delete;
    };

    Result operator+(const G&) const;
};

struct H {
    int& operator+(const H&) const;
};

struct I {
    friend double operator+(const I&, const I&);
};

static_assert(can_add(1, 2));
static_assert(can_add(1, 3.14));
static_assert(can_add("hello", 1));
static_assert(!can_add("hello", "world"));

static_assert(can_add(A{}, A{}));
static_assert(!can_add(B{}, B{}));

static_assert(can_add(C{}, 42));
static_assert(!can_add(42, C{}));

static_assert(!can_add(D{}, D{}));
static_assert(can_add(E{}, E{}));
static_assert(can_add(F{}, F{}));
static_assert(can_add(G{}, G{}));
static_assert(can_add(H{}, H{}));
static_assert(can_add(I{}, I{}));

static_assert(!can_add(A{}, B{}));
static_assert(!can_add(nullptr, nullptr));

static_assert(std::is_same_v<decltype(can_add(G{}, G{})), bool>);
static_assert(std::is_same_v<decltype(can_add(H{}, H{})), bool>);


/*
1. Why is "hello" + 1 valid but "hello" + "world" invalid?
   - Because the language does not allow you to add pointers like that
2. Why do D and E produce different results?
   - I Don't understand the question
3. How does the compiler find the addition operator for I, given that it isn't a member function and there is no
   separate namespace-scope declaration?
   - It doesn't find it.  We aren't running the function, only requiring that it be declared to exist.  Finding it would
     be a problem for the linker, not the compiler, but we never evaluate it, so it doesn't matter that it does not exist.
4. Consider the following two expressions. Are they equivalent for the purposes of this exercise? Can you identify
   any of the supplied types for which they produce different results?
   std::declval<T>() + std::declval<U>()
   std::declval<const T&>() + std::declval<const U&>()
   - Probably D would not work
*/
} // namespace ex14




namespace ex15 {

template<typename T>
constexpr auto can_invoke_mutable(T& obj) -> decltype(static_cast<void>(obj()),true) {
    return true;
}

template<typename T>
constexpr auto can_invoke_mutable(T&& obj) -> decltype(static_cast<void>(obj()),true) {
    return true;
}

constexpr auto can_invoke_mutable(...) -> bool {
    return false;
}


template<typename T>
constexpr auto can_invoke_const(const T& obj) -> decltype(static_cast<void>(obj()),true) {
    return true;
}

constexpr auto can_invoke_const(...) -> bool {
    return false;
}


struct A {
    void operator()();
};

struct B {
    void operator()() const;
};

struct C {
    int operator()() &;
};

struct D {
    int operator()() &&;
};

struct E {
    int operator()() const &;
};

struct F {
    int operator()() const &&;
};

struct G {
    int operator()(int);
};

struct H {
    int operator()(int = 42) const;
};

struct I {
    void operator()() const = delete;
};

struct J {
    struct Result {
        Result() = delete;
        int operator,(bool) const = delete;
    };

    Result operator()() const;
};

static_assert(can_invoke_mutable(A{}));
static_assert(!can_invoke_const(A{}));

static_assert(can_invoke_mutable(B{}));
static_assert(can_invoke_const(B{}));

static_assert(can_invoke_mutable(C{}));
static_assert(!can_invoke_const(C{}));

static_assert(!can_invoke_mutable(D{}));
static_assert(!can_invoke_const(D{}));

static_assert(can_invoke_mutable(E{}));
static_assert(can_invoke_const(E{}));

static_assert(!can_invoke_mutable(F{}));
static_assert(!can_invoke_const(F{}));

static_assert(!can_invoke_mutable(G{}));
static_assert(!can_invoke_const(G{}));

static_assert(can_invoke_mutable(H{}));
static_assert(can_invoke_const(H{}));

static_assert(!can_invoke_mutable(I{}));
static_assert(!can_invoke_const(I{}));

static_assert(can_invoke_mutable(J{}));
static_assert(can_invoke_const(J{}));

static_assert(!can_invoke_mutable(42));
static_assert(!can_invoke_const(nullptr));

struct K {
    constexpr K() = default;
    K(const K&) = delete;

    void operator()() &;
};

static_assert(can_invoke_mutable(K{}));
static_assert(!can_invoke_const(K{}));

/*
1. Why can both a mutable and a const object invoke B::operator()?
   - Because the operator is const
2. Why does can_invoke_mutable(D{}) have to return false, even though D{} is itself an rvalue?
   - I don't know.  It should have selected the can_invoke_mutable(T&& obj)  overload and been true
3. Suppose I write the following function:
   template<typename T>
   void foo(T&& obj) {
       obj();
   }
   Will foo(D{}) compile? Why?
   - No, because the type of obj inside the body of foo is D&, and there is no operator() for a D&
4. What is the difference between decltype(obj) and decltype((obj)) inside that function when called with D{}?
   - No difference
*/

} // namespace ex15




namespace ex16 {
// Implement a single function called can_invoke that determines whether an object can be invoked with
// the same value category and const qualification with which it was supplied to the function.

// Binds to prvalues and const lvalues
template<typename T>
constexpr auto can_invoke(const T& t) -> decltype((static_cast<void>(t()),true)) {
    return true;
}

// Binds to non-const lvalues
template<typename T>
constexpr auto can_invoke(T& t) -> decltype((static_cast<void>(t()),true)) {
    return true;
}

// binds to rvalues and xvalues
// "A named rvalue reference is an lvalue expression"
template<typename T>
constexpr auto can_invoke(T&& t) -> decltype((static_cast<void>(static_cast<T&&>(t)()),true)) {
    return true;
}

constexpr auto can_invoke(...) -> bool {
    return false;
}


struct Potato {
    void operator()() &&;
};

Potato p;

static_assert(!can_invoke(p));
static_assert(can_invoke(std::move(p)));
static_assert(can_invoke(Potato{}));

struct A {
    void operator()() &;
};

struct B {
    void operator()() &&;
};

struct C {
    void operator()() const &;
};

struct D {
    void operator()() const &&;
};

struct E {
    void operator()();
};

struct F {
    void operator()() const;
};

struct G {};

inline A a;
inline B b;
inline C c;
inline D d;
inline E e;
inline F f;
inline G g;

inline const A ca;
inline const B cb;
inline const C cc;
inline const D cd;
inline const E ce;
inline const F cf;

// A
static_assert(can_invoke(a));
static_assert(!can_invoke(ca));
static_assert(!can_invoke(A{}));
static_assert(!can_invoke(std::move(a)));

// B
static_assert(!can_invoke(b));
static_assert(can_invoke(B{}));
static_assert(can_invoke(std::move(b)));
static_assert(!can_invoke(std::move(cb)));

// C
static_assert(can_invoke(c));
static_assert(can_invoke(cc));
static_assert(can_invoke(C{}));
static_assert(can_invoke(std::move(cc)));

// D
static_assert(!can_invoke(d));
static_assert(!can_invoke(cd));
static_assert(can_invoke(D{}));
static_assert(can_invoke(std::move(cd)));

// E
static_assert(can_invoke(e));
static_assert(!can_invoke(ce));
static_assert(can_invoke(E{}));

// F
static_assert(can_invoke(f));
static_assert(can_invoke(cf));
static_assert(can_invoke(F{}));

// G
static_assert(!can_invoke(g));
static_assert(!can_invoke(G{}));


/*
template<typename T>
void inspect(T&& obj) {
    using A = T;
    using B = decltype(obj);
    using C = decltype((obj));
}

int x = 42;
const int y = 42;

Call                     A             B             C
inspect(x)               int           int&          int&&
inspect(y)               int           const int&    const int&
inspect(42)              int           const int&    const int&
inspect(std::move(x))    int           int&          int&&
inspect(std::move(y))    int           const int&    const int&


2. Is it necessary to provide separate T& and T&& function template overloads to accept both lvalues and rvalues?
   - Yes, because an rvalue will preferentially bind to the && overload and once bound there is no way to distinguish
     an rvalue from an lvalue because a named rvalue reference is an lvalue expression.
3. What is the difference between an rvalue reference and a forwarding reference?
   - They are the same thing
4. Why can a member function qualified with const & be invoked on a temporary, whereas one qualified with & cannot?
   - ???
*/

}




namespace ex17 {
// Implement a function called classify_argument that determines whether the caller supplied a mutable lvalue,
// const lvalue, mutable rvalue, or const rvalue.

enum class ArgumentKind {
    MutableLvalue,
    ConstLvalue,
    MutableRvalue,
    ConstRvalue
};

// T&& is a "forwarding reference" because this is a template
template<typename T>
constexpr ArgumentKind classify_argument(T&& obj) {
    using Underlying = std::remove_cv_t<std::remove_reference_t<T>>;
    if constexpr (std::is_same_v<decltype(obj), const Underlying&>) {
        return ArgumentKind::ConstLvalue;
    } else if constexpr (std::is_same_v<decltype(obj), Underlying&>) {
        return ArgumentKind::MutableLvalue;
    } else if constexpr (std::is_same_v<decltype(obj), const Underlying&&>) {
        return ArgumentKind::ConstRvalue;
    }
    return ArgumentKind::MutableRvalue;
}


using enum ArgumentKind;

inline int x = 42;
inline const int y = 42;
static_assert(classify_argument(x) == MutableLvalue);
static_assert(classify_argument(y) == ConstLvalue);

static_assert(classify_argument(42) == MutableRvalue);
static_assert(classify_argument(std::move(x)) == MutableRvalue);
static_assert(classify_argument(std::move(y)) == ConstRvalue);

struct Potato {
    Potato() = default;
    Potato(const Potato&) = delete;
    Potato(Potato&&) = delete;
};

inline Potato p;
inline const Potato cp{};

static_assert(classify_argument(p) == MutableLvalue);
static_assert(classify_argument(cp) == ConstLvalue);

static_assert(classify_argument(Potato{}) == MutableRvalue);
static_assert(classify_argument(std::move(p)) == MutableRvalue);
static_assert(classify_argument(std::move(cp)) == ConstRvalue);

inline int& a = x;
inline int&& b = 42;
inline const int&& c = 42;

static_assert(classify_argument(a) == MutableLvalue);
static_assert(classify_argument(b) == MutableLvalue);
static_assert(classify_argument(c) == ConstLvalue);

static_assert(classify_argument(std::move(b)) == MutableRvalue);
static_assert(classify_argument(std::move(c)) == ConstRvalue);


/*
1)
inline int x = 42;
inline const int y = 42;
inline int&& b = 42;
inline const int&& c = 42;

template<typename T>
void inspect(T&& obj) {
    using A = T;
    using B = T&&;
    using C = decltype(obj);
    using D = decltype((obj));
    using E = decltype(static_cast<T&&>(obj));
}

                          A               B               C               D               E
inspect(x)                int&            int&            int&            int&            int&&
inspect(y)                const int&      const int&      const int&      const int&      const int&&
inspect(42)               const int       const int&&     const int&&     const int       const int&&
inspect(b)                int             int&&           int&&           int&            int&&
inspect(std::move(c))     const int&&     const int&&     const int&&     const int       const int&&


2)  std::is_const_v<const int&>
False.  You are asking if the _reference_ is const, but all references are const, and the language just considers this
to be false by convention.  `const int&` is a reference to a constant int (or at least to an int that we are going to
treat as being const.

3)  std::is_rvalue_reference_v<decltype((b))>
False.  Enclosing b in () changes the "mode" of decltype and causes it to return the "value category" of b.  Since b is
an lvalue, decltype((b)) is int&

4)  Which of these calls compile?
template<typename T>
void foo(T&& obj);

foo(x);
foo<int>(x);
foo<int&>(x);
foo<int&&>(x);
foo<int>(42);
foo<int&>(42);
foo<const int&>(42);

They all compile except for foo<int&>(42);
*/

} // namespace ex17




namespace ex18 {
template<typename ExpectedT, typename ExpectedParameter, typename ExpectedExpression, typename ExpectedCast, typename T>
constexpr void inspect(T&& obj) {
    static_assert(std::is_same_v<T, ExpectedT>);
    static_assert(std::is_same_v<decltype(obj), ExpectedParameter>);
    static_assert(std::is_same_v<decltype((obj)), ExpectedExpression>);
    static_assert(std::is_same_v<decltype(static_cast<T&&>(obj)), ExpectedCast>);
}


int main() {
    int x = 42;
    const int y = 42;
    int& a = x;
    int&& b = 42;
    const int&& c = 42;

    //      T                Parameter        Expression     Cast
    inspect<int&,            int&,            int&,          int&>(x);
    inspect<const int&,      const int&,      const int&,    const int&>(y);
    inspect<int,             int&&,           int&,          int&&>(42);
    inspect<int&,            int&,            int&,          int&>(a);
    inspect<int&,            int&,            int&,          int&>(b);
    inspect<const int&,      const int&,      const int&,    const int&>(c);

    inspect<int,             int&&,           int&,          int&&>(std::move(x));
    inspect<const int,       const int&&,     const int&,    const int&&>(std::move(y));
    inspect<int,             int&&,           int&,          int&&>(std::move(a));
    inspect<int,             int&&,           int&,          int&&>(std::move(b));
    inspect<const int,       const int&&,     const int&,    const int&&>(std::move(c));

    return 0;
}


/*
1. Does an integer literal such as 42 have type int or const int? How could you verify this using static_assert?
   - int; static_assert(std::is_same_v<decltype(42),int>);
2. Are there any circumstances among the eleven calls above where the ExpectedParameter and ExpectedCast template
   arguments differ?
   - No.
3. Are there any circumstances among these calls where ExpectedExpression is an rvalue reference?
   - No.
4. Consider the following two casts:
   static_cast<T&&>(obj)
   static_cast<std::remove_reference_t<T>&&>(obj)
   For which of the eleven calls would these produce expressions of different value categories?
   - Any time T is deduced as a &-type (x,y,a,b,c)
5. What standard library utility corresponds to each of the two casts in question 4?
   - static_cast<std::remove_reference_t<T>&&>(obj) => std::move()
   - static_cast<T&&>(obj) => ???
*/


} // namespace ex18



namespace ex19 {
template<typename T>
constexpr void foo(T&& obj) {}

int x = 42;
const int y = 42;
int& a = x;
int&& b = 42;
const int&& c = 42;

// For each of the following calls, determine:
// 1. Whether it compiles.
//    - This equestion is equivalent to "can the parameter type be implictly cast to the type specified by the
//      supplied template argument
// 2. The resulting function parameter type after substitution and reference collapsing, even if the
//    call doesn't compile.
//    - Only the reference collapsing rules are relevant here.  The forwarding reference deduction rules are irrelevant
//      beause we are "forcibly" supplying the "value" for T

// foo<int>(x);  // yes, int&&
// foo<int&>(x);  // yes, int&
// foo<int&&>(x);  // yes, int&&
// foo<const int>(x);  // yes, const int&&
// foo<const int&>(x);  // yes, const int&
// foo<const int&&>(x);  // yes, const int&&

// foo<int>(y);  // yes, int&&
// foo<int&>(y);  // no, int&
// foo<int&&>(y);  // no, int&&
// foo<const int>(y);  // yes const int&&
// foo<const int&>(y);  // yes, const int&
// foo<const int&&>(y);  // yes, const int&&

// foo<int>(42);  // yes, int&&
// foo<int&>(42);  // no, int&
// foo<int&&>(42);  // no, int&&
// foo<const int>(42);  // yes, const int&&
// foo<const int&>(42);  // yes, const int&
// foo<const int&&>(42);  // yes, const int &&

// foo<int>(b);  // yes, int&&
// foo<int&>(b);  // yes, int&
// foo<int&&>(b);  // yes, int&&
// foo<int>(std::move(b)); // yes, int&&
// foo<int&>(std::move(b));  // yes, int&
// foo<int&&>(std::move(b));  // yes, int&&

// foo<const int&>(std::move(c));  // yes, const int&&
// foo<const int&&>(std::move(c));  // yes, const int&&


/*
Bonus questions
1. Is there any difference between the resulting function parameter types of foo<int> and foo<int&&>?
   - No
2. Are foo<int> and foo<int&&> distinct function template specializations? How could you experimentally
   verify your answer?
   - No.  You can't have, for example, both
   constexpr int g(int i) { return i+1; }
   constexpr int g(int&& i) { return i+2; }
   This is similar to how you can't have both a const& and a by-value overload of a function.
3. Can explicitly specifying a template argument cause a function call to compile that would otherwise fail
   template argument deduction? Can you construct an example?
   - Probably.  No i can't
4. Consider these declarations:
   template<typename T>
   void f(T&&);
   
   template<typename T>
   void g(const T&&);
   
   Given our original x and y, which of these calls compile?
   f(x);
   f(y);
   f(42);
   
   g(x);
   g(y);
   g(42);
   - They all compile
*/


}  // namespace ex19



namespace ex20 {
constexpr void f1(int) {}
constexpr void f2(const int) {}
constexpr void f3(int&) {}
constexpr void f4(const int&) {}
constexpr void f5(int&&) {}
constexpr void f6(const int&&) {}

int x = 42;
const int y = 42;
int& a = x;
int&& b = 42;
const int&& c = 42;

int whatever () {
    f1(x);  // yes
    f2(x);  // yes
    f3(x);  // yes
    f4(x);  // yes
    // f5(x);  // no; predicted yes
    // f6(x);  // no; predicted yes

    f1(y);  // yes
    f2(y);  // yes
    // f3(y);  // no
    f4(y);  // yes
    // f5(y);  // no
    // f6(y);  // no

    f1(42);  // yes
    f2(42);  // yes
    // f3(42);  // no - can't bind an rvalue to a non-const ref?
    f4(42);  // yes
    f5(42);  // yes; guessed no
    f6(42);  // yes

    f1(b);  // yes
    f2(b);  // yes
    f3(b);  // yes
    f4(b);  // yes
    // f5(b);  // no; guessed yes
    // f6(b);  // no; guessed yes 

    f1(std::move(b));  // yes
    f2(std::move(b));  // yes
    // f3(std::move(b));  // no; guessed yes
    f4(std::move(b));  // yes
    f5(std::move(b));  // yes
    f6(std::move(b));  // yes

    f1(std::move(c));  // yes
    f2(std::move(c));  // yes
    // f3(std::move(c));  // no
    f4(std::move(c));  // yes; guessed no
    // f5(std::move(c));  // no
    f6(std::move(c));  // yes

    return 0;
}

/*
1. Which of the following declarations can coexist in the same translation unit without producing a
   redefinition error? Consider each pair independently.
   // Pair A
   void foo(int) {}
   void foo(const int) {}
   - No

   // Pair B
   void foo(int) {}
   void foo(int&) {}
   - Yes

   // Pair C
   void foo(int) {}
   void foo(int&&) {}
   - No

   // Pair D
   void foo(int) {}
   void foo(const int&) {}
   - No

   // Pair E
   void foo(int&) {}
   void foo(int&&) {}
   - Yes

2. For each of the valid pairs above, determine which of the following calls compile and which overload is selected.
   foo(x);  Pair B:  ???;  Pair E:  foo(int&)
   foo(y);  Pair B:  foo(int);  Pair E:  Neither
   foo(42);  Pair B:  ???;  Pair E:  foo(int&&)
   foo(std::move(x));  Pair B:  foo(int);  Pair E:  foo(int&&)

3. Are these two function pointer types identical?
   using A = void(*)(int);
   using B = void(*)(const int);
   - Yes

4. Returning briefly to Exercise 19, predict the outcome of these two assertions, then compile them.
   template<typename T>
   constexpr void foo(T&& obj) {}

   static_assert(std::is_same_v<decltype(&foo<int>),decltype(&foo<int&&>)>);
   static_assert(&foo<int> != &foo<int&&>);

   If both assertions succeed, how do you reconcile those results?
   - Both asseetions succeed.
   - They are the same type but they don't have the same address, which is to say, they can have different implementations.
     It is probably a form of UB if you manage to instantiate both and link them into the same executable.
*/

} // namespace ex20



namespace ex21 {
int x = 42;
constexpr int y = 42;

// returns 1 || returns 2 || ambiguous || no matching fn

namespace A {
    constexpr int foo(int)  { return 1; }
    constexpr int foo(int&) { return 2; }
}

void a() {
    // A::foo(x);  // ambiguous;  'x' is a non-const lvalue
    // A::foo(y);  // 1;  'y' is a const lvalue
    // A::foo(42);  // 1;  '42' is a const rvalue (and also a prvalue)
    // A::foo(std::move(x));  // 1;  std::move(x) is a non-const rvalue
}

namespace B {
    constexpr int foo(int)   { return 1; }
    constexpr int foo(int&&) { return 2; }
}
void b() {
    // B::foo(x);  // 1;  'x' is a non-const lvalue
    // B::foo(y);  // 1;  'y' is a const lvalue
    // B::foo(42);  // 2;  '42' is a const rvalue (and also a prvalue)
    // B::foo(std::move(x));  // 2; std::move(x) is a non-const rvalue
}


namespace C {
    constexpr int foo(int)        { return 1; }
    constexpr int foo(const int&) { return 2; }
}
void c() {
    // C::foo(x);  // ambiguous; x is a non-const lvalue
    // C::foo(y);  // ambiguous; y is a const lvalue
    // C::foo(42);  // 1;  '42' is a const rvalue (ans also a prvalue)
    // C::foo(std::move(x));  // 1; 'std::move(x)' is a non-const rvalue
}


/*
Bonus questions
1. Can two functions legally coexist in an overload set even if every possible call with an int argument is ambiguous?
   - ???
2. Does this program compile, and does it exhibit undefined behavior?
   template<typename T>
   constexpr int identify(T&&) {
       return std::is_reference_v<T> ? 1 : 2;
   }

   static_assert(identify<int>(42) == 2);
   static_assert(identify<int&&>(42) == 1);

   - For identify<int>(42), T~int, decltype(parameter)~int&&, so the signature of the function produced is
     constexpr int identify(int&&);
     For identify<int&&>(42), T~int&&, decltype(parameter)~int, so the signature of the function produced is
     constexpr int identify(int);
     Since 42 is a const rvalue, and a const rvalue will not bind to a non-const && overload, there is no problem
     here
*/


}  // namespace ex21




namespace ex22 {

//
// Expt A
//
static_assert(std::is_same_v<decltype(42), int>);
// Yes.  But how can 42 be both a const rvalue (and a prvalue) and also an int?  int is not an rvalue, nor is it const
//static_assert(std::is_same_v<decltype(42), const int>);
// No, because 42 is a const rvalue, but also sometimes a non-const int.  And here it's behaving as a non-const int for
// whatever reason

static_assert(std::is_same_v<decltype((42)), int>);
// No, for the same reason as above.  An extra pair of () inside decltype gets rid of &&, but there is apparently no &&
// here (even though 45 is a const rvalue and a prvalue)

//static_assert(std::is_same_v<decltype((42)), const int>);
// ???

/*
constexpr int accept(int&& x) {
    return x;
}

static_assert(accept(42) == 42);
*/
// This will not compile, because 45 is a const r-value (and a prvalue), but int&& is a non-const rvalue


//
// Expt B
//
int x = 42;
constexpr int y = 42;
namespace B {
    constexpr int foo(int)   { return 1; }
    constexpr int foo(int&&) { return 2; }
}
void b() {
    //B::foo(42);
    // Does not compile, however, since 42 is an rvalue (and a prvalue) you would think it would bind preferentially
    // to the && overload
    //B::foo(std::move(x));
    // Does not compile, however, since std::move(x) is a non-const rvalue you would think it would bind preferentially
    // to the && overload
}


namespace C {
    constexpr int foo(int)        { return 1; }
    constexpr int foo(const int&) { return 2; }
}
void c() {
    //C::foo(42);
    // Does not compile
    //C::foo(std::move(x));
    // Does not compile
}

constexpr auto b1 = static_cast<int(*)(int)>(&B::foo);
constexpr auto b2 = static_cast<int(*)(int&&)>(&B::foo);

constexpr auto c1 = static_cast<int(*)(int)>(&C::foo);
constexpr auto c2 = static_cast<int(*)(const int&)>(&C::foo);

static_assert(b1(42) == 1);
static_assert(b2(42) == 2);

static_assert(c1(42) == 1);
static_assert(c2(42) == 2);
// Well here you're forcing a particular overload so there is never any ambiguity.  The only issue is whether or not any
// implicit conversion of the argument is going to succeed.


//
// Expt C
//
template<typename T>
constexpr int identify(T&& obj) {
    return std::is_reference_v<T> ? 1 : 2;
}

using F1 = int(*)(int&&);
using F2 = int(*)(int&&);

static_assert(std::is_same_v<decltype(&identify<int>), F1>);
static_assert(std::is_same_v<decltype(&identify<int&&>), F2>);

static_assert(identify<int>(42) == 2);
static_assert(identify<int&&>(42) == 1);


/*
1. Can two distinct functions have identical function pointer types?
   -Of course:  `void f()' and `void g()`
2. Is binding an int prvalue to an int&& ranked higher than passing it by value to an int parameter during
   overload resolution?
   - Who knows?
*/


} // namespace ex22


namespace constProp {
template<typename T>
void f(const T& t) {
    static_assert(!std::is_const_v<T>);
    static_assert(!std::is_const_v<decltype(t)>);
    // Because decltype(t) is a const int& => "reference to a constant int", but the reference itself is not const
    // (there is no such thing)
}

template<typename T>
void g(const T& t) {
    //static_assert(std::is_const_v<T>);  // makes no sense
    static_assert(!std::is_const_v<decltype(t)>);
    // For g(y), decltype(t) is const int&.  Any const Blah& is simply not a constant type as far as is_const is
    // concerned.
}

template<typename T>
void h(const T& t) {
    static_assert(!std::is_const_v<T>);
    static_assert(!std::is_const_v<decltype(t)>);
}

int x = 1;
const int y = 2;
int& z = x;

int whatever() {
    f(x);
    g(y);
    h(z);
    return 0;
}

}  // namespace constProp


namespace dec24 {
int x = 1;
const int y = 2;
static_assert(std::is_same_v<decltype((x)), int&>);

int f() {
    x=2;
    (x) = 3;
    return 0;
}

int a = 1;
int& ra = a;
static_assert(std::is_same_v<decltype(ra), int&>);
static_assert(std::is_same_v<decltype((ra)), int&>);

int&& rrint = 7;
static_assert(std::is_same_v<decltype(rrint), int&&>);
static_assert(std::is_same_v<decltype((rrint)), int&>);

} // namespace dec24




namespace ex23 {
int x = 42;
int&& y = 42;

int& f();
int&& g();
int h();
/*

Expression               Expression type               Value category               decltype result
x                        int                           lvalue                       int
y                        int                           lvalue                       int&&
(y)                      int                           lvalue                       int& <- For some reason
std::move(y)             int                           xvalue                       int&&
f()                      int                           lvalue                       int&
g()                      int                           xvalue                       int&&
h()                      int                           prvalue                      int
x + 1                    int                           prvalue                      int
*/


/*
1)  Given these two overloads:
    void foo(int&);
    void foo(int&&);
    Which overload is selected by each of the following?
    // foo(y); => foo(int&);
    // foo(f()); => foo(int&);
    // foo(g()); => foo(int&&);
    // foo(h()); => foo(int&&);
*/


}  // namespace ex23



namespace ex24 {
// Implement can_execute, which determines whether an object supports calling .execute() with the value category
// and const qualification supplied by the caller.
// The function must return a bool without actually executing anything.

// We have to use a forwarding reference (T&&) to preserve the value category
template<typename T>
constexpr auto can_execute(T&& t) -> decltype((std::declval<decltype(t)>().execute(),true)) {
    return true;
}

constexpr bool can_execute(...) {
    return false;
}



struct A {
    void execute()&;
};

struct B {
    void execute()&&;
};

struct C {
    int execute() const;
};

struct D {};

inline A a;
inline B b;
inline const C c;


static_assert(can_execute(a));
// a:  Expression type = A, value cat = lvalue
// Because the value category of the expression a is 'lvalue', T is deduced, by the forwarding reference rules, to
// A&, and decltype(t) is A& because of reference collapsing.
static_assert(!can_execute(A{}));
// A{}:  Expression type = A, value cat = prvalue
// Because the value category of the expression A{} is prvalue (an rvalue), the forwarding reference deduction rules
// cause T to be deduced as a non-reference type.  T=A, specifically, and therefore decltype(t)==A&&
// A&&, has no .execute(), however, decltype(t.execute()) will NOT fail to compile because t although decltype(t) is 
// A&&, t itself, a named variable, is  an lvalue expression (named variables are always lvalue expressions).  We need
// to use declval to "synthesize" an A&& on which to attempt to call .execute().


static_assert(!can_execute(b));
// b:  Extression type = B, value cat = lvalue
// By the forwarding reference rules, T is deduced to B&.  By the rules for reference collapsing, decltype(t) is B&.
static_assert(can_execute(B{}));
// B{}:  Expression type = B, value cat = prvalue
// T is deduced to B by the forwarding reference rules, and decltype(t) = B&&.  You can't test t.execute() directly
// though, because t, a named variable, is an lvalue expression and t.esecute() would be a probe of B&.  Hence we use
// declval to synthesize a nameless B&&.
static_assert(can_execute(std::move(b)));
// std::move(b):  Expression type = B, value cat = xvalue
// Same argument as above


static_assert(can_execute(c));
// c:  Expression type = const C, value cat = lvalue
// Because the txpression being passed in is an lvalue, T is a const C& by the forwarding reference rules, and decltype(t)
// is a const C& by reference collapsing.  It should be fine to call .execute() on a const C&.  
// std::declval<decltype(t)>() yields a const C&.
static_assert(can_execute(C{}));
// C{}:  Expression type = C, value cat = prvalue
// T is deduced to C, decltype(t) is C&&.  I guess it's ok to call .execute() on a C&&
// Same argument as for static_assert(can_execute(B{}));

static_assert(!can_execute(D{}));
// D{}:  Expression type = D, value cat = prvalue
// T is D, decltype(t) is D&&.  The value category and reference-ness is not particularly important here however since
// there is no D::execute() what *any* qualifcations.
static_assert(!can_execute(42));
// 42:  Expression type = int, value cat = prvalue
// T is int, decltype(t) is int&&

/*
1)  If your implementation uses a forwarding reference, why would replacing std::forward<T>(obj) with
    std::move(obj) be incorrect?
    - I don't understand.  I am using a forwarding reference (a template with a &&-qualified template parameter) but
      I am not using std::forward anywhere..  I don't see any place to use either std::forward or std::move.
*/

}  // namespace ex24



namespace ex25 {
// This time, implement a function called execute that actually invokes the argument's .execute() member function,
// preserving the caller's const qualification and lvalue/rvalue distinction.
// If the operation is unsupported, return -1.

template<typename T>
constexpr auto execute2(T&& t) -> decltype((std::declval<decltype(t)>().execute(),1)) {
    return std::forward<T>(t).execute();
}

constexpr auto execute2(...) -> int {
    return -1;
}

template<typename T>
constexpr auto execute(T&& t) -> decltype((std::forward<T>(t).execute(),1)) {
    return std::forward<T>(t).execute();
}

constexpr auto execute(...) -> int {
    return -1;
}


struct A {
    constexpr int execute() &  { return 1; }
    constexpr int execute() && { return 2; }
};

struct B {
    constexpr int execute() const { return 3; }
};

struct C {};

struct D {
    constexpr int execute() && { return 4; }
};

inline A a;
inline const B b;
inline D d;


static_assert(execute(a) == 1);
static_assert(execute(A{}) == 2);
static_assert(execute(std::move(a)) == 2);
// The type of the expression std::move(a) is A and its value category us xvalue.

static_assert(execute(b) == 3);
static_assert(execute(B{}) == 3);

static_assert(execute(C{}) == -1);
static_assert(execute(42) == -1);
// The type of the expression 42 is int and its value category is prvalue.  

static_assert(execute(d) == -1);
static_assert(execute(D{}) == 4);
// The expression D{} is a prvalue of type D.  T is deduced to D, and decltype(t) is D&&.  't.execute()' inside decltype
// would cause compilation of the T&& template to fail, because 't' is a named variable, which is always an lvalue
// expression.  So decltype(t.execute()) would be probing for the existence of a D or D&-callable overload of D::execute.
// 

/*
1)  Suppose you correctly constrain the function using std::declval, but simply write return t.execute(); in the
    function body. Which of the above assertions would present problems, and why?
    - Anywhere where execute can't be called on an lvalue; that is, where it can't be called on a T or a T&.  D is an
      example.  It would also select the wrong overload for A.
*/

}  // namespace 25




namespace ex26 {
// Extend your previous implementation so that a successful call to execute preserves the exact return type of
// the underlying member function, including references.  Continue returning an int with value -1 when the operation
// is unsupported.

template<typename T>
constexpr auto execute(T&& t) -> decltype(std::forward<T>(t).execute()) {
    return std::forward<T>(t).execute();
} 

constexpr auto execute(...) -> int {
    return -1;
}


struct A {
    constexpr int execute() &  { return 1; }
    constexpr int execute() && { return 2; }
};

struct B {
    constexpr int execute() const { return 3; }
};

struct C {};

struct D {
    constexpr int execute() && { return 4; }
};

struct E {
    constexpr double execute() const { return 3.14; }
};

struct F {
    int value = 42;

    constexpr int& execute() { return value; }
    constexpr const int& execute() const { return value; }
};

struct G {
    constexpr void execute() const {}
};

struct H {
    constexpr int execute() & { return 5; }
    constexpr double execute() && { return 6.5; }
};

inline A a;
inline const B b;
inline D d;
inline F f;
inline const F cf;
inline H h;

// Previous requirements
static_assert(execute(a) == 1);
static_assert(execute(A{}) == 2);
static_assert(execute(std::move(a)) == 2);

static_assert(execute(b) == 3);
static_assert(execute(B{}) == 3);

static_assert(execute(C{}) == -1);
static_assert(execute(42) == -1);

static_assert(execute(d) == -1);
static_assert(execute(D{}) == 4);

// Return type preservation
static_assert(execute(E{}) == 3.14);

static_assert(std::is_same_v<decltype(execute(E{})), double>);
static_assert(std::is_same_v<decltype(execute(f)), int&>);
static_assert(std::is_same_v<decltype(execute(cf)), const int&>);
static_assert(std::is_same_v<decltype(execute(G{})), void>);
static_assert(std::is_same_v<decltype(execute(C{})), int>);

// Different return types depending on value category
static_assert(execute(h) == 5);
static_assert(execute(H{}) == 6.5);

static_assert(std::is_same_v<decltype(execute(h)), int>);
static_assert(std::is_same_v<decltype(execute(H{})), double>);

// Verify reference semantics and void invocation
static_assert([] {
    F obj{};
    execute(obj) = 100;
    execute(G{});
    return obj.value == 100;
}());

/*
1)  Is it legal for a function returning void to contain a return statement with an expression?
    - Sure is:
    void f();
    void test() {
        return f();
    }
    void test2() {
        return (void)7;
    }
*/
}  // namespace ex26




namespace ex27 {
// Implement can_execute_v<T> so that it determines whether .execute() can be called on an expression
// produced by std::declval<T>().


template<typename T, typename U = bool>
struct can_execute_t : std:: false_type {
   //...
};

template<typename T>
struct can_execute_t<T, decltype((std::declval<T>().execute(),true))> : std::true_type {
    //...
};

template<typename T>
constexpr bool can_execute_v = can_execute_t<T>::value;



struct A {
    void execute() &;
};

struct B {
    void execute() &&;
};

struct C {
    int execute() const;
};

struct D {};

struct E {
    E() = delete;
    double execute() const;
};

struct F {
    void execute() const = delete;
};

static_assert(can_execute_v<A&>);  // Fails
static_assert(!can_execute_v<A>);
static_assert(!can_execute_v<A&&>);
static_assert(!can_execute_v<const A&>);

static_assert(can_execute_v<B>);
static_assert(can_execute_v<B&&>);  // Fails
static_assert(!can_execute_v<B&>);
static_assert(!can_execute_v<const B&&>);

static_assert(can_execute_v<C>);  // Fails
static_assert(can_execute_v<const C&>);  // Fails

static_assert(!can_execute_v<D>);
static_assert(can_execute_v<E>);  // Fails
static_assert(!can_execute_v<F>);

static_assert(!can_execute_v<int>);
static_assert(!can_execute_v<void>);

// For the purposes of this exercise, is there any difference between std::declval<A>() and std::declval<A&&>()?
// - Yes.  declval<A>() is an expression of type A with value category lvalue.  declval<A&&>() is an expression
//   of type A&& with a value catgory xvalue.

} // namespace ex27



namespace ex28a {
// Predict the value of each of the six instantiations below, then verify your predictions using static_assert.

// Primary template
template<typename T, typename U = int>
struct Potato {
    static constexpr int value = 1;
};

// Partial specialization for double
template<typename T>
struct Potato<T, double> {
    static constexpr int value = 2;
};

// Partial specialization for T
template<typename T>
struct Potato<T, T> {
    static constexpr int value = 3;
};

// Potato<float>::value
// Complete arg list is <float,int>; matches neither specialization (<float, double> and <float, float>), so the
// primary wins
static_assert(Potato<float>::value==1);

// Potato<int>::value
// Complete arg list is <int,int>; matches the specialization <int, int> but not the specialization <int,double>,
// so the <int,int> specialization wins.
static_assert(Potato<int>::value==3);

// Potato<int, double>::value
// Matches only the <T,double> specialization
static_assert(Potato<int,double>::value==2);

// Potato<float, float>::value
// Matches only the <T,T> specialization, so that one wins
static_assert(Potato<float,float>::value==3);

// Potato<double, int>::value
// Matches only the primary
static_assert(Potato<double,int>::value==1);


// Potato<void, void>::value
// Matches the <T,T> specialization
static_assert(Potato<void,void>::value==3);

/*
What happens when you request Potato<double, double>::value, and why?
- I think this matches the <T,T> specialization and the primary.  It does not match the <T,double> specialization, since
  this specialization has only one template argument but we're providing two.  The <T,double> specialization will only
  ever match an instantiation with a single template argument.  Since it matches exactly one specialization, the
  <T,T> specialization, ::value==3
*/

} // namespace ex28a




namespace ex28b {

template<typename T, typename U = double>
struct Potato {
    static constexpr int value = 1;
};

template<typename T>
struct Potato<T, double> {
    static constexpr int value = 2;
};

// Predict the results
// Potato<int>::value
// The full argument list is <int,double>, which matches the partial specializtion, so that wins
static_assert(Potato<int>::value==2);

// Potato<int, double>::value
// The full argument list is <int,double>, which matches the partial specializtion, so that wins
static_assert(Potato<int,double>::value==2);

// Potato<double>::value
// The full argument list is <double,double>, which matches the partial specializtion, so that wins
static_assert(Potato<double>::value==2);

// Potato<double, double>::value
// The full argument list is <double,double>, which matches the partial specializtion, so that wins
static_assert(Potato<double,double>::value==2);

// Potato<double, int>::value
// The full argument list is <double,int>, which only matches the primary
static_assert(Potato<double,int>::value==1);


// Do these assertions succeed?
static_assert(std::is_same_v<Potato<int>, Potato<int, double>>);
static_assert(std::is_same_v<Potato<double>, Potato<double, double>>);
// Yes, both succeed

/*
If Potato<int> and Potato<int, double> are identical types, is it possible for them to select different partial
specializations based on how many arguments the programmer explicitly supplied?
- No
*/

} // namespace ex28b



namespace ex28c {

template<typename T, typename U = void>
struct Potato {
    static constexpr int value = 1;
};

template<typename T>
struct Potato<T, typename T::value_type> {
    static constexpr int value = 2;
};

struct A {
    using value_type = int;
};

struct B {
    using value_type = void;
};

struct C {};

// Potato<A>::value
// The full argument list is <A,void>.  The argument list for the specialization is <A,A::value_type>, which is <A,int>,
// which does not match, so the primary is selected.
static_assert(Potato<A>::value==1);

// Potato<A, int>::value
// The full argument list is <A,int>.  The argument list for the specialization is <A,A::value_type>, which is <A,int>,
// which matches, so the specialization is selected
static_assert(Potato<A,int>::value==2);

// Potato<A, double>::value
// The full argument list is <A,double>.  The argument list for the specialization is <A,A::value_type>, which is <A,int>,
// which does not match, so the primary is selected
static_assert(Potato<A,double>::value==1);

// Potato<B>::value
// The full argument list is <B,void>.  The argument list for the specialization is <B,B::value_type>, which is <B,void>,
// which matches, so the specialization is selected
static_assert(Potato<B>::value==2);

// Potato<C>::value
// The full argument list is <C,void>.  The argument list for the specialization is <C,C::value_type>, which does not
// compile, so the primary is selected
static_assert(Potato<C>::value==1);

// Potato<int>::value
// The full argument list is <int,void>.  The argument list for the specialization is <int,int::value_type>, which does not
// compile, so the primary is selected
static_assert(Potato<int>::value==1);


/*
If Potato<A> and Potato<C> both select the primary template, is the reason for selecting it the same in both cases?
- No.  Potato<A> fails to select the specialization, but for Potato<C> the specialization will not compile
*/

} // namespace ex28c



namespace ex28d {

template<typename T, typename U = void>
struct Potato {
    static constexpr int value = 1;
};

template<typename T>
struct Potato<T, std::void_t<typename T::value_type>> {
    static constexpr int value = 2;
};

struct A {
    using value_type = int;
};

struct B {
    using value_type = void;
};

struct C {};

// Potato<A>::value
// The complete argument list is <A,void>.  The argument list for the specialization is <A,void_t<A::value_type>>, which
// is <A,void>, which matches, so the specialization is selected.
static_assert(Potato<A>::value==2);


// Potato<A, int>::value
// The complete argument list is <A,int>.  The argument list for the specialization is <A,void_t<A::value_type>>, which
// is <A,void>.  This does not match, so the primary is selected
static_assert(Potato<A,int>::value==1);

// Potato<A, double>::value
// The complete argument list is <A,double>.  The argument list for the specialization is <A,void_t<A::value_type>>, which
// is <A,void>, which does not match, so the primary is selected.
static_assert(Potato<A,double>::value==1);

// Potato<B>::value
// The complete argument list is <B,void>.  The argument list for the specialization is <B,void_t<B::value_type>>, which
// is <B,void>, which matches, so the specialization is selected.
static_assert(Potato<B>::value==2);

// Potato<C>::value
// The complete argument list is <C,void>.  The argument list for the specialization is <C,void_t<C::value_type>>, which
// fails substitution, so the primary is selected
static_assert(Potato<C>::value==1);

// Potato<int>::value
// The complete argument list is <int,void>.  The argument list for the specialization is <int,void_t<int::value_type>>, which
// fails substitution, so the primary is selected
static_assert(Potato<int>::value==1);

/*
Why doesn't std::void_t<typename C::value_type> simply evaluate to void, given that std::void_t completely ignores
its template arguments?
- It ignores them but substitution still has to succeed
*/

} // namespace ex28d




namespace ex28e {
// Implement a variable template called has_value_type_v<T> that evaluates to true if T has an accessible nested
// type named value_type.

template<typename T, typename U=void>
struct has_value_type_impl {
    static constexpr bool value = false;
};

template<typename T>
struct has_value_type_impl<T, std::void_t<typename T::value_type>> {
    static constexpr bool value = true;
};

template<typename T>
constexpr bool has_value_type_v = has_value_type_impl<T>::value;

struct A {
    using value_type = int;
};

struct B {
    typedef double value_type;
};

struct C {
    int value_type;
};

struct D {};

struct E {
    using value_type = void;
};

struct F {
private:
    using value_type = int;
};

static_assert(has_value_type_v<A>);
static_assert(has_value_type_v<B>);
static_assert(!has_value_type_v<C>);
static_assert(!has_value_type_v<D>);
static_assert(has_value_type_v<E>);
static_assert(!has_value_type_v<F>);

static_assert(has_value_type_v<std::vector<int>>);
static_assert(has_value_type_v<std::string>);
static_assert(!has_value_type_v<int>);
static_assert(!has_value_type_v<void>);

/*
Why is the typename keyword necessary in std::void_t<typename T::value_type>?
- Because T::value_type is a "dependent name" (it's dependent on T).  For some T, T::value_type might be a member variable
  instead of a type alias.
*/

} // namespace ex28e



namespace ex29 {
// Implement a variable template called has_container_types_v<T> that evaluates to true if T has both an accessible
// nested value_type and an accessible nested size_type.

template<typename T, typename U = void>
struct has_container_types_impl : std::false_type {
    //...
};

template<typename T>
struct has_container_types_impl<T, std::void_t<typename T::value_type, typename T::size_type>> : std::true_type {
    //...
};


template<typename T>
constexpr bool has_container_types_v = has_container_types_impl<T>::value;

struct A {
    using value_type = int;
    using size_type = unsigned;
};

struct B {
    using value_type = int;
};

struct C {
    using size_type = unsigned;
};

struct D {
    using value_type = void;
    using size_type = void;
};

struct E {
    using value_type = int;
    int size_type;
};

static_assert(has_container_types_v<A>);
static_assert(!has_container_types_v<B>);
static_assert(!has_container_types_v<C>);
static_assert(has_container_types_v<D>);
static_assert(!has_container_types_v<E>);

static_assert(has_container_types_v<std::vector<int>>);
static_assert(has_container_types_v<std::string>);
static_assert(!has_container_types_v<std::unique_ptr<int>>);
static_assert(!has_container_types_v<int>);

/*
What type does std::void_t<> denote when supplied with zero template arguments?
- void
*/

} // namespace ex29




namespace ex30 {
// Implement can_execute_v<T> that determines whether .execute() can be invoked on an expression produced by
// std::declval<T>().


template<typename T, typename U=void>
struct can_execute_impl : std::false_type {
    //...
};

template<typename T>
struct can_execute_impl<T, std::void_t<decltype(std::declval<T>().execute())>> : std::true_type {
//struct can_execute_impl<T, std::void_t<decltype(std::declval<T>().execute())>> : std::true_type {
    //...
};

template<typename T>
constexpr bool can_execute_v = can_execute_impl<T>::value;


struct A {
    void execute() &;
};

struct B {
    void execute() &&;
};

struct C {
    int execute() const;
};

struct D {};

struct E {
    E() = delete;
    double execute() const;
};

struct F {
    void execute() const = delete;
};

static_assert(can_execute_v<A&>);
static_assert(!can_execute_v<A>);
static_assert(!can_execute_v<A&&>);
static_assert(!can_execute_v<const A&>);

static_assert(can_execute_v<B>);
static_assert(can_execute_v<B&&>);
static_assert(!can_execute_v<B&>);
static_assert(!can_execute_v<const B&&>);

static_assert(can_execute_v<C>);
static_assert(can_execute_v<const C&>);

static_assert(!can_execute_v<D>);
static_assert(can_execute_v<E>);
static_assert(!can_execute_v<F>);

static_assert(!can_execute_v<int>);
static_assert(!can_execute_v<void>);

// Why does std::declval<T>() work for a type whose default constructor is deleted, whereas T{} does not,
// even inside an unevaluated context?
// -Seems like a language defficiency.  T{} should absolutely work in an unevaluated context.  But the answer is
//  probably that declval doesn't have a body that actually tries to "run" T{}.  We're only looking at the declaration
//  to determine its return type.  In other words, declval is never defined.

} // namespace ex30





namespace ex31 {
// Implement executes_to_int_v<T>, which evaluates to true if .execute() can be invoked on an expression produced
// by std::declval<T>() and its return type is exactly int.

template<typename T>
using ExecuteType = decltype(std::declval<T>().execute());

template<typename T, typename U=void>
struct executes_to_int_impl : std::false_type {
    //...
};

template<typename T>
struct executes_to_int_impl<T, std::enable_if_t<std::is_same_v<ExecuteType<T>,int>,void>> : std::true_type {
    //...
};


template<typename T>
constexpr bool executes_to_int_v = executes_to_int_impl<T>::value;

struct A {
    int execute() &;
};

struct B {
    int execute() &&;
};

struct C {
    double execute() const;
};

struct D {};

struct E {
    E() = delete;
    int execute() const;
};

struct F {
    int execute() const = delete;
};

struct G {
    int& execute();
};

struct H {
    void execute();
};

struct I {
    int execute() &;
    double execute() &&;
};

static_assert(executes_to_int_v<A&>);
static_assert(!executes_to_int_v<A>);
static_assert(!executes_to_int_v<const A&>);

static_assert(executes_to_int_v<B>);
static_assert(!executes_to_int_v<B&>);

static_assert(!executes_to_int_v<C>);
static_assert(!executes_to_int_v<D>);
static_assert(executes_to_int_v<E>);
static_assert(!executes_to_int_v<F>);
static_assert(!executes_to_int_v<G>);
static_assert(!executes_to_int_v<H>);

static_assert(executes_to_int_v<I&>);
static_assert(!executes_to_int_v<I>);

static_assert(!executes_to_int_v<int>);
static_assert(!executes_to_int_v<void>);

/*
Would wrapping std::is_same<decltype(std::declval<T>().execute()), int> inside std::void_t be sufficient to
enforce the return type requirement? Why or why not?
- Probably that's what i should have done
*/

} // namespace ex31





namespace ex32 {
// Implement executes_to_v<T, R> that evaluates to true if .execute() can be invoked on an expression produced
// by std::declval<T>() and returns exactly R.

template<typename T>
using ExecuteType = decltype(std::declval<T>().execute());


template<typename T, typename R, typename D = void>
struct executes_to_impl : std::false_type {
    //...
};

template<typename T, typename R>
struct executes_to_impl<T, R, std::enable_if_t<std::is_same_v<ExecuteType<T>,R>>> : std::true_type {
    //...
};


template<typename T, typename R>
constexpr bool executes_to_v = executes_to_impl<T,R>::value;


struct A {
    int execute() &;
    double execute() &&;
};

struct B {
    int& execute();
    const int& execute() const;
};

struct C {
    void execute() const;
};

struct D {};

struct E {
    int execute() const = delete;
};


static_assert(executes_to_v<A&, int>);
static_assert(executes_to_v<A, double>);
static_assert(!executes_to_v<A, int>);
static_assert(!executes_to_v<const A&, int>);

static_assert(executes_to_v<B&, int&>);
static_assert(executes_to_v<const B&, const int&>);
static_assert(!executes_to_v<B&, int>);
static_assert(!executes_to_v<B&, const int&>);

static_assert(executes_to_v<C, void>);
static_assert(!executes_to_v<C, int>);

static_assert(!executes_to_v<D, void>);
static_assert(!executes_to_v<E, int>);
static_assert(!executes_to_v<int, int>);
static_assert(!executes_to_v<void, void>);

/*
If we wanted to accept return types implicitly convertible to R instead of requiring an exact match, which
standard library type trait would you use?
- Probably std::is_convertible
*/

} // namespace ex32





namespace ex33 {
// Implement a function called execute_if_int that invokes .execute() if its return type is exactly int. Otherwise,
// return -1.


template<typename T>
constexpr int execute_if_int(T&& t) {
    if constexpr (ex32::executes_to_v<T,int>) {
        return std::forward<T>(t).execute();
        //return t.execute();
    }
    return -1;
}

struct A {
    constexpr int execute() & { return 1; }
    constexpr double execute() && { return 2.5; }
};

struct B {
    constexpr int execute() && { return 3; }
};

struct C {
    constexpr int execute() const { return 4; }
};

struct D {
    void execute();
};

struct E {
    int& execute();
};

struct F {};

inline A a;
inline B b;
inline const C c;

static_assert(execute_if_int(a) == 1);
static_assert(execute_if_int(A{}) == -1);
static_assert(execute_if_int(std::move(a)) == -1);

static_assert(execute_if_int(b) == -1);
static_assert(execute_if_int(B{}) == 3);
// If i do t.execute() instead of std::forward<T>(t).execute(), this fails.  B{} is an expression of type B with value
// caregory prvalue.  In the execute_if_int that is instantiated, T is deduced to B (forwarding rules), so decltype(t)
// is B&&.  However, t is an lvalue expression.  Because it is an lvalue, although its type is B&&, the .execute() call
// is to the &-overload (actually, is it B::execute(B&*) or B::execute(B*)???), which does not exist.  std::forward<T>(t)
// synthesizes a B&& xvalue so the && overload is selected.

static_assert(execute_if_int(c) == 4);
static_assert(execute_if_int(D{}) == -1);
static_assert(execute_if_int(E{}) == -1);
static_assert(execute_if_int(F{}) == -1);
static_assert(execute_if_int(42) == -1);


/*
If your function takes a forwarding reference T&& obj, is there any difference between using executes_to_v<T, int>
and executes_to_v<T&&, int> as the constraint?
- Apparently not
*/

} // namespace ex33



namespace ex34 {
// Implement an overload of execute that invokes .execute() whenever its return type is exactly int, preserving
// the caller's value category and const qualification.
// ex32::executes_to_v

template<typename T>
constexpr auto execute(T&& t) -> std::enable_if_t<ex32::executes_to_v<T,int>,int> {
    return std::forward<T>(t).execute();
}

struct Device {};

constexpr int execute(const Device&) {
    return -2;
}

constexpr int execute(...) {
    return -1;
}

struct A : Device {
    constexpr int execute() const { return 10; }
};

struct B : Device {
    constexpr double execute() const { return 3.14; }
};

struct C : Device {};

struct D : Device {
    constexpr int execute() && { return 20; }
};

struct E {
    constexpr int execute() const { return 30; }
};

inline D d;

static_assert(execute(A{}) == 10);
static_assert(execute(B{}) == -2);
static_assert(execute(C{}) == -2);
static_assert(execute(d) == -2);
static_assert(execute(D{}) == 20);
static_assert(execute(E{}) == 30);
static_assert(execute(42) == -1);


/*
Why is the const Device& overload preferred over the ellipsis overload when calling execute(C{})?
- Because the match is more specific
*/

} // namespace ex34



namespace ex35 {
// Define a concept named ExecutesToInt using your existing ex32::executes_to_v trait. Then use that concept to
// constrain your function template so that the existing fallback overloads continue to work.
// ex32::executes_to_v

template<typename T>
concept ExecutesToInt = ex32::executes_to_v<T,int>;

template<typename T>
requires ExecutesToInt<T>
constexpr int execute(T&& t) {
    return std::forward<T>(t).execute();
}

struct Device {};

constexpr int execute(const Device&) {
    return -2;
}

constexpr int execute(...) {
    return -1;
}


struct A : Device {
    constexpr int execute() const { return 10; }
};

struct B : Device {
    constexpr double execute() const { return 3.14; }
};

struct C : Device {};

struct D : Device {
    constexpr int execute() && { return 20; }
};

struct E {
    constexpr int execute() const { return 30; }
};

inline D d;

// Concept tests
static_assert(ExecutesToInt<A>);
static_assert(!ExecutesToInt<B>);
static_assert(!ExecutesToInt<C>);
static_assert(ExecutesToInt<D>);
static_assert(!ExecutesToInt<D&>);
static_assert(ExecutesToInt<E>);
static_assert(!ExecutesToInt<int>);

// Overload resolution tests
static_assert(execute(A{}) == 10);
static_assert(execute(B{}) == -2);
static_assert(execute(C{}) == -2);
static_assert(execute(d) == -2);
static_assert(execute(D{}) == 20);
static_assert(execute(E{}) == 30);
static_assert(execute(42) == -1);

/*
Can you write a requires clause directly using ex32::executes_to_v<T, int> without defining a named concept?
- Yes
*/


} // namespace ex35




namespace ex36 {
// Reimplement Exercise 35 using a requires expression to define ExecutesToInt, eliminating the dependency on our
// previous SFINAE implementation.  The concept must determine whether .execute() is callable with the appropriate
// const qualification and value category and returns exactly int.

template<typename T>
concept ExecutesToInt = requires(T&& t) {
    { std::forward<T>(t).execute() } -> std::same_as<int>;
};

template<typename T>
requires ExecutesToInt<T>
constexpr int execute(T&& t) {
    return std::forward<T>(t).execute();
}


struct Device {};

constexpr int execute(const Device&) {
    return -2;
}

constexpr int execute(...) {
    return -1;
}

struct A : Device {
    constexpr int execute() const { return 10; }
};

struct B : Device {
    constexpr double execute() const { return 3.14; }
};

struct C : Device {};

struct D : Device {
    constexpr int execute() && { return 20; }
};

struct E {
    constexpr int execute() const { return 30; }
};

struct F {
    int& execute();
};

struct G {
    void execute();
};

struct H {
    int execute() = delete;
};

inline D d;

// Concept tests
static_assert(ExecutesToInt<A>);
static_assert(!ExecutesToInt<B>);
static_assert(!ExecutesToInt<C>);
static_assert(ExecutesToInt<D>);
static_assert(!ExecutesToInt<D&>);
static_assert(ExecutesToInt<E>);
static_assert(!ExecutesToInt<F>);
static_assert(!ExecutesToInt<G>);
static_assert(!ExecutesToInt<H>);
static_assert(!ExecutesToInt<int>);
static_assert(!ExecutesToInt<void>);

// Overload resolution tests
static_assert(execute(A{}) == 10);
static_assert(execute(B{}) == -2);
static_assert(execute(C{}) == -2);
static_assert(execute(d) == -2);
static_assert(execute(D{}) == 20);
static_assert(execute(E{}) == 30);
static_assert(execute(F{}) == -1);
static_assert(execute(G{}) == -1);
static_assert(execute(H{}) == -1);
static_assert(execute(42) == -1);


/*
What would change if you replaced std::same_as<int> with std::convertible_to<int> in your compound requirement?
- Well we'd run execute() on any object where execute() returned either an int or something implictly convertable
  thereto.
*/

} // namespace ex36



namespace ex37 {
// Implement a concept called Readable that requires:
// - An accessible nested type named value_type.
// - A .read() operation returning exactly value_type.
// - A .reset() operation with no restriction on its return type.
// - Both operations must be callable on a mutable lvalue of the supplied object type.

template<typename T>
concept Readable = requires(T& t) {
    typename T::value_type;
    { t.read() } -> std::same_as<typename T::value_type>;
    t.reset();
};

struct A {
    using value_type = int;
    int read();
    void reset();
};

struct B {
    using value_type = int;
    double read();
    void reset();
};

struct C {
    int read();
    void reset();
};

struct D {
    using value_type = int;
    int read();
};

struct E {
    using value_type = double;
    double read() const;
    bool reset();
};

struct F {
    using value_type = int;
    int read() &&;
    void reset();
};

struct G {
    using value_type = int;
    int& read();
    void reset();
};

static_assert(Readable<A>);
static_assert(!Readable<B>);
static_assert(!Readable<C>);
static_assert(!Readable<D>);
static_assert(Readable<E>);
static_assert(!Readable<F>);
static_assert(!Readable<G>);

static_assert(!Readable<int>);
static_assert(!Readable<void>);

/*
If your compound requirement for .read() already references typename T::value_type, is a separate type requirement
for value_type necessary?
- Apparently not but from the perspective of wanting good error message it's probably better to have a distinct
  requirement for the alias.
*/

} // namespace ex37




namespace ex38 {

template<typename T>
concept First = requires {
    T::value_type;
};

template<typename T>
concept Second = requires {
    typename T::value_type;
};

struct A {
    using value_type = int;
};

struct B {
    static constexpr int value_type = 42;
};

struct C {};

// First<A> => true
static_assert(!First<A>);
// First<B> => true
static_assert(First<B>);
// First<C> => false
static_assert(!First<C>);

// Second<A> => true
static_assert(Second<A>);
// Second<B> => false
static_assert(!Second<B>);
// Second<C> => false
static_assert(!Second<C>);


/*
What precisely is the compiler being asked to establish in each of the two concepts?
- I suppose the first doesn't work when value_type is a type alias because you can't just write
  TypeName;
  Ex, you can't just write
  int;
*/


} // namespace ex38




namespace ex39 {
// Implement a concept called IntegerReader that requires:
// - An accessible nested type named value_type.
// - value_type must be an integral type.
// - value_type must occupy at least four bytes.
// - .read() must be callable on a mutable lvalue and return exactly value_type.

template<typename T>
concept IntegerReader = requires(T& t) {
    typename T::value_type;
    requires std::is_integral_v<typename T::value_type>;
    requires sizeof(typename T::value_type) >= 4;
    { t.read() } -> std::same_as<typename T::value_type>;
};

struct A {
    using value_type = std::int32_t;
    value_type read();
};

struct B {
    using value_type = std::uint64_t;
    value_type read();
};

struct C {
    using value_type = std::int16_t;
    value_type read();
};

struct D {
    using value_type = double;
    value_type read();
};

struct E {
    using value_type = std::int32_t;
    double read();
};

struct F {
    int read();
};

static_assert(IntegerReader<A>);
static_assert(IntegerReader<B>);
static_assert(!IntegerReader<C>);
static_assert(!IntegerReader<D>);
static_assert(!IntegerReader<E>);
static_assert(!IntegerReader<F>);
static_assert(!IntegerReader<void>);

/*
What would the following requirement actually establish?
requires(T& t) {
    std::integral<typename T::value_type>;
};
- Only that T::value_type is a type alias
*/

} // namespace ex39




namespace ex40 {
// Implement a concept called FixedBuffer with the following requirements:
// - An accessible nested type named value_type.
// - A static constant capacity whose value is greater than zero.
// - The total storage implied by capacity * sizeof(value_type) must not exceed 4096 bytes.
// - A .data() operation returning exactly value_type* on a mutable lvalue.
// - A .data() operation returning exactly const value_type* on a const lvalue.


template<typename T>
concept FixedBuffer = requires(T& t) {
    typename T::value_type;
    requires T::capacity > 0;  // Require a static T::capacity exists, is comparable to int, and is > 0
    requires T::capacity * sizeof(typename T::value_type) <= 4096;
    { t.data() } -> std::same_as<typename T::value_type*>;
    { static_cast<const T&>(t).data() } -> std::same_as<const typename T::value_type*>;
};


template<typename T>
concept FixedBuffer2 = requires(T& t, const T& ct) {
    typename T::value_type;
    requires T::capacity > 0;  // Require a static T::capacity exists, is comparable to int, and is > 0
    requires T::capacity * sizeof(typename T::value_type) <= 4096;
    { t.data() } -> std::same_as<typename T::value_type*>;
    { ct.data() } -> std::same_as<const typename T::value_type*>;
};

template<typename T, std::size_t N>
struct Buffer {
    using value_type = T;
    static constexpr std::size_t capacity = N;

    T* data();
    const T* data() const;
};

struct A {
    using value_type = int;
    static constexpr std::size_t capacity = 10;

    int* data();
};

struct B {
    using value_type = int;
    static constexpr std::size_t capacity = 10;

    int* data();
    int* data() const;
};

struct C {
    using value_type = int;

    int* data();
    const int* data() const;
};

static_assert(FixedBuffer<Buffer<char, 4096>>);
static_assert(!FixedBuffer<Buffer<char, 4097>>);
static_assert(!FixedBuffer<Buffer<char, 0>>);

static_assert(FixedBuffer<Buffer<std::uint32_t, 1024>>);
static_assert(!FixedBuffer<Buffer<std::uint32_t, 1025>>);

static_assert(!FixedBuffer<A>);
static_assert(!FixedBuffer<B>);
static_assert(!FixedBuffer<C>);
static_assert(!FixedBuffer<int>);

/*
Can a single requires expression declare multiple hypothetical parameters, including both a mutable and a const
reference to the same type?
- Yes, see FixedBuffer2, but i'm not sure it gets you all that much
*/

} // namespace ex40






namespace ex41 {
// Implement a concept called SafeDevice with the following requirements:
// - .open() must return exactly bool. It may throw.
// - .close() must return exactly void and be non-throwing.
// - .is_open() must be callable on a const object, return exactly bool, and be non-throwing.

template<typename T>
concept SafeDevice = requires(T& t) {
    { t.open() } -> std::same_as<bool>;
    { t.close() } noexcept -> std::same_as<void>;
    { static_cast<const T&>(t).is_open() } noexcept -> std::same_as<bool>;
};

struct A {
    bool open();
    void close() noexcept;
    bool is_open() const noexcept;
};

struct B {
    bool open();
    void close();
    bool is_open() const noexcept;
};

struct C {
    bool open();
    void close() noexcept;
    bool is_open() noexcept;
};

struct D {
    bool open();
    void close() noexcept;
    bool is_open() const;
};

struct E {
    int open();
    void close() noexcept;
    bool is_open() const noexcept;
};

struct F {
    bool open() noexcept;
    void close() noexcept;
    bool is_open() const noexcept;
};

static_assert(SafeDevice<A>);
static_assert(!SafeDevice<B>);
static_assert(!SafeDevice<C>);
static_assert(!SafeDevice<D>);
static_assert(!SafeDevice<E>);
static_assert(SafeDevice<F>);
static_assert(!SafeDevice<int>);

/*
Would the following simple requirement establish that close() is non-throwing?
requires(T& t) {
    noexcept(t.close());
}
- No.  It would need to be
  requires(T& t) {
      requires noexcept(t.close());
  }
*/

} // namespace ex41




namespace ex42 {
// Implement three concepts:
// - ReadableDevice — supports a non-throwing .read() returning exactly int.
// - WritableDevice — supports a non-throwing .write(int) returning exactly void.
// - DuplexDevice — satisfies both of the preceding concepts.
// All operations should be tested on mutable lvalues.

template<typename T>
concept ReadableDevice = requires(T& t) {
    { t.read() } noexcept -> std::same_as<int>;
};

template<typename T>
concept WritableDevice = requires(T& t) {
    { t.write(7) } noexcept -> std::same_as<void>;
};

template<typename T>
concept DuplexDevice = ReadableDevice<T> && WritableDevice<T>;

struct A {
    int read() noexcept;
};

struct B {
    void write(int) noexcept;
};

struct C {
    int read() noexcept;
    void write(int) noexcept;
};

struct D {
    int read();
    void write(int) noexcept;
};

struct E {
    int read() noexcept;
    bool write(int) noexcept;
};

static_assert(ReadableDevice<A>);
static_assert(!WritableDevice<A>);

static_assert(!ReadableDevice<B>);
static_assert(WritableDevice<B>);

static_assert(ReadableDevice<C>);
static_assert(WritableDevice<C>);

static_assert(!DuplexDevice<A>);
static_assert(!DuplexDevice<B>);
static_assert(DuplexDevice<C>);
static_assert(!DuplexDevice<D>);
static_assert(!DuplexDevice<E>);
static_assert(!DuplexDevice<int>);


/*
Would a device with the following member function satisfy your WritableDevice concept?
void write(double) noexcept;
- Probably
*/

} // namespace ex42



namespace ex43 {
// Implement three overloads of classify returning:
// - 0 for arbitrary types.
// - 1 for readable devices.
// - 2 for duplex devices.

template<typename T>
concept ReadableDevice = requires(T& t) {
    { t.read() } noexcept -> std::same_as<int>;
};

template<typename T>
concept WritableDevice = requires(T& t) {
    { t.write(7) } noexcept -> std::same_as<void>;
};

template<typename T>
concept DuplexDevice = ReadableDevice<T> && WritableDevice<T>;


template<typename T>
requires ReadableDevice<T>
constexpr int classify(const T& t) {
    return 1;
}

template<typename T>
requires DuplexDevice<T>
constexpr int classify(const T& t) {
    return 2;
}

constexpr int classify(...) {
    return 0;
}


struct A {
    int read() noexcept;
};

struct B {
    void write(int) noexcept;
};

struct C {
    int read() noexcept;
    void write(int) noexcept;
};

struct D {};

static_assert(classify(A{}) == 1);
static_assert(classify(B{}) == 0);
static_assert(classify(C{}) == 2);
static_assert(classify(D{}) == 0);
static_assert(classify(42) == 0);

/*
When calling classify(C{}), how many of your overloads are viable, and why is the call unambiguous?
- All the overloads are viable but the return 2 variant is chosen because it is the most constrained.
*/

} // namespace ex43



namespace ex44 {
// The following program fails to compile because of an ambiguous call. Fix the concept definitions so that all
// assertions succeed, preserving the intended meanings of the concepts and the existing overloads.

template<typename T>
concept Integer = std::integral<T>;

template<typename T>
concept SignedInteger = std::integral<T> && std::is_signed_v<T>;

template<typename T>
constexpr int classify(T) {
    return 0;
}

template<Integer T>
constexpr int classify(T) {
    return 1;
}

template<SignedInteger T>
constexpr int classify(T) {
    return 2;
}

static_assert(Integer<int>);
static_assert(Integer<unsigned>);
static_assert(SignedInteger<int>);
static_assert(!SignedInteger<unsigned>);
static_assert(!SignedInteger<double>);

static_assert(classify(3.14) == 0);
static_assert(classify(42u) == 1);
static_assert(classify(42) == 2);

/*
Would replacing both occurrences of std::is_integral_v<T> with std::integral<T> resolve the ambiguity? Why?
- Yes.  Who knows.
*/

} // namespace ex44



namespace ex45 {
// We want to classify a device according to its capabilities.
// The existing implementation works for devices that support only one operation, but produces an ambiguous call
// for devices supporting both.  Extend the overload set to resolve the ambiguity while preserving the existing
// overloads.

template<typename T>
concept Readable = requires(T& t) {
    { t.read() } -> std::same_as<int>;
};

template<typename T>
concept Writable = requires(T& t) {
    { t.write(42) } -> std::same_as<void>;
};

template<typename T>
constexpr int classify(const T&) {
    return 0;
}

template<Readable T>
constexpr int classify(const T&) {
    return 1;
}

template<Writable T>
constexpr int classify(const T&) {
    return 2;
}

template<typename T>
requires Readable<T> && Writable<T>
constexpr int classify(const T&) {
    return 3;
}

// Your addition here


struct A {
    int read();
};

struct B {
    void write(int);
};

struct C {
    int read();
    void write(int);
};

struct D {};

static_assert(classify(A{}) == 1);
static_assert(classify(B{}) == 2);
static_assert(classify(C{}) == 3);
static_assert(classify(D{}) == 0);
static_assert(classify(42) == 0);

/*
Would adding an overload constrained by Readable<T> || Writable<T> resolve the ambiguity? Why or why not?
- No; that would compete with everything else
*/

} // namespace ex45



namespace ex46 {
// Implement a class template called NumberTraits containing a static constexpr member named kind.
//  Use a primary template and constrained partial specializations to classify numeric types.

template<typename T>
concept SignedInteger = std::integral<T> && std::is_signed_v<T>;


enum class Kind {
    Other,
    Integer,
    SignedInteger,
    FloatingPoint
};


template<typename T>
struct NumberTraits {
    static constexpr Kind kind {Kind::Other};
};

template<typename T>
requires std::integral<T>
struct NumberTraits<T> {
    static constexpr Kind kind {Kind::Integer};
};

template<typename T>
requires std::floating_point<T>
struct NumberTraits<T> {
    static constexpr Kind kind {Kind::FloatingPoint};
};

template<typename T>
requires SignedInteger<T>
struct NumberTraits<T> {
    static constexpr Kind kind {Kind::SignedInteger};
};


static_assert(NumberTraits<int>::kind == Kind::SignedInteger);
static_assert(NumberTraits<const long>::kind == Kind::SignedInteger);

static_assert(NumberTraits<unsigned>::kind == Kind::Integer);
static_assert(NumberTraits<bool>::kind == Kind::Integer);

static_assert(NumberTraits<float>::kind == Kind::FloatingPoint);
static_assert(NumberTraits<double>::kind == Kind::FloatingPoint);

static_assert(NumberTraits<int*>::kind == Kind::Other);
static_assert(NumberTraits<int&>::kind == Kind::Other);
static_assert(NumberTraits<void>::kind == Kind::Other);

/*
Given that int satisfies both std::integral<int> and std::signed_integral<int>, why should the compiler prefer
the signed integral specialization?
- Because it is more constrained
*/

} // namespace ex46



namespace ex47 {
// Implement a class template called DeviceWrapper<T> that stores a device by value and exposes the following
// operations whenever the underlying device supports them:
// - read() returning exactly int.
// - write(int) returning exactly void.
// The wrapper itself must be instantiable even when neither operation is supported.

template<typename U>
concept SupportsReadInt = requires(U& u) {
    { u.read() } -> std::same_as<int>;
};

template<typename U>
concept SupportsWriteIntVoid = requires (U& u) {
    { u.write(1) } -> std::same_as<void>;
};

template<typename T>
class DeviceWrapper {
    T device_ {};

public:
    DeviceWrapper()=default;  // device_ is a default-constructed T
    DeviceWrapper(T device) : device_(std::move(device)) {
        //...
    }

    constexpr int read() requires SupportsReadInt<T> {
        return device_.read();
    }
    
    constexpr void write(int i) requires SupportsWriteIntVoid<T> {
        return device_.write(i);
    }
};


struct Reader {
    constexpr int read() { return 42; }
};

struct Writer {
    constexpr void write(int) {}
};

struct Duplex {
    int value{};

    constexpr int read() { return value; }
    constexpr void write(int n) { value = n; }
};

struct Unsupported {};

struct WrongTypes {
    double read();
    bool write(int);
};

// Test infrastructure
template<typename T>
concept CanRead = requires(T& t) {
    { t.read() } -> std::same_as<int>;
};

template<typename T>
concept CanWrite = requires(T& t) {
    { t.write(42) } -> std::same_as<void>;
};

static_assert(CanRead<DeviceWrapper<Reader>>);
static_assert(!CanWrite<DeviceWrapper<Reader>>);

static_assert(!CanRead<DeviceWrapper<Writer>>);
static_assert(CanWrite<DeviceWrapper<Writer>>);

static_assert(CanRead<DeviceWrapper<Duplex>>);
static_assert(CanWrite<DeviceWrapper<Duplex>>);

static_assert(!CanRead<DeviceWrapper<Unsupported>>);
static_assert(!CanWrite<DeviceWrapper<Unsupported>>);

static_assert(!CanRead<DeviceWrapper<WrongTypes>>);
static_assert(!CanWrite<DeviceWrapper<WrongTypes>>);

static_assert([] {
    DeviceWrapper<Duplex> device{};
    device.write(73);
    return device.read() == 73;
}());

/*
Why wouldn't putting a static_assert inside each member function's body be sufficient to satisfy these tests?
- Because the concepts only verify that the member function exists and has the correct signature.  It does not attempt
  to "run" or "instantiate" the body.
*/

} // namespace ex47



namespace ex48 {
// Implement a function called transfer that reads an integer from a source device and writes it to a destination
// device, repeating this operation count times.
//
// The function must:
// - Accept the source and destination by mutable reference.
// - Require that the source's read() returns exactly int.
// - Require that the destination's write() accepts the integer stored in a local variable and returns exactly void.
// - Participate in overload resolution only when both operations are supported.


template<typename T>
concept CanReadInt = requires(T& t) {
    { t.read() } -> std::same_as<int>;
};

template<typename T>
concept CanWriteIntLvalue = requires(T& t, int i) {
    { t.write(i) } -> std::same_as<void>;
};

template<CanReadInt Src, CanWriteIntLvalue Dest>
constexpr void transfer(Src& s, Dest& d, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        int curr = s.read();
        d.write(curr);
    }
}

struct Counter {
    int current = 0;

    constexpr int read() {
        return ++current;
    }
};

struct Accumulator {
    int sum = 0;

    constexpr void write(int n) {
        sum += n;
    }
};

struct BadSource {
    double read();
};

struct BadDestination {
    bool write(int);
};

struct LvalueDestination {
    void write(int&);
};

struct RvalueDestination {
    void write(int&&);
};

// Test infrastructure
template<typename S, typename D>
concept CanTransfer = requires(S& src, D& dst) {
    { transfer(src, dst, 5) } -> std::same_as<void>;
};

static_assert(CanTransfer<Counter, Accumulator>);
static_assert(!CanTransfer<BadSource, Accumulator>);
static_assert(!CanTransfer<Counter, BadDestination>);
static_assert(!CanTransfer<Accumulator, Counter>);
static_assert(!CanTransfer<int, int>);

static_assert(CanTransfer<Counter, LvalueDestination>);
static_assert(!CanTransfer<Counter, RvalueDestination>);

static_assert([] {
    Counter src;
    Accumulator dst;

    transfer(src, dst, 5);

    return src.current == 5 && dst.sum == 15;
}());

} // namespace ex48



namespace ex49 {
// Rewrite the following legacy code using concepts and requires expressions. Preserve its behavior, including
// overload selection and reference qualification.

// What the legacy sfinae does
// -.flush() exists
// -.flush() returns void
// -.flush() is noexcept

template<typename T>
concept IsFlushable = requires(T&& t) {
    { std::forward<T>(t).flush() } noexcept -> std::same_as<void>;
};

template<typename T>
requires IsFlushable<T>
constexpr bool try_flush(T&& t) {
    std::forward<T>(t).flush();
    return true;
}

constexpr bool try_flush(...) {
    return false;
}

namespace legacy {
template<typename T, typename = void>
struct is_flushable : std::false_type {};

template<typename T>
struct is_flushable<T, std::void_t<
    decltype(std::declval<T>().flush())
>> : std::bool_constant<
    std::is_same_v<decltype(std::declval<T>().flush()), void> &&
    noexcept(std::declval<T>().flush())
> {};

template<typename T>
constexpr auto try_flush(T&& obj) -> std::enable_if_t<is_flushable<T>::value, bool> {
    std::forward<T>(obj).flush();
    return true;
}

constexpr bool try_flush(...) {
    return false;
}
} // namespace legacy

// End of legacy implementation


struct A {
    constexpr void flush() noexcept {}
};

struct B {
    constexpr void flush() {}
};

struct C {
    constexpr int flush() noexcept { return 1; }
};

struct D {
    constexpr void flush() && noexcept {}
};

struct E {};

inline D d;

static_assert(try_flush(A{}));
static_assert(!try_flush(B{}));
static_assert(!try_flush(C{}));
static_assert(!try_flush(d));
static_assert(try_flush(D{}));
static_assert(!try_flush(E{}));
static_assert(!try_flush(42));

/*
Could you eliminate the ellipsis overload entirely by using if constexpr while preserving the behavior exercised
by these assertions?
- Probably
*/
} // namespace ex49




