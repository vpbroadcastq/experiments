#include <type_traits>
#include <string_view>
#include <vector>
#include <string>
#include <utility>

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






