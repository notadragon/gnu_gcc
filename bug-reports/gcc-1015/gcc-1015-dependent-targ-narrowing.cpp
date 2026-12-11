// GCC-1015: a value-dependent non-type template argument that narrows once
// substituted is accepted.  No contracts involved.
//
// Compile: g++ -std=c++20 -fsyntax-only gcc-1015-dependent-targ-narrowing.cpp
// Expected: clean (each substitution fails and the fallback is chosen).
// GCC: two "static assertion failed" errors (the first candidate is chosen).

constexpr int g (int v) { return v; }
struct P { char c[1]; };
struct F { char c[2]; };
template <char> struct XC {};

// THE BUG: 1004 does not fit char, so the converted constant expression is
// ill-formed ([temp.arg.nontype]/1, [expr.const]/12: no narrowing), the
// substitution fails, and the fallback is chosen.
template <class T> P a (XC<sizeof (T) + 1003> *);
template <class T> F a (...);
static_assert (sizeof (a<char> (nullptr)) == sizeof (F), "a");

// The same through a constexpr call.
template <class T> P b (XC<g (sizeof (T) + 1003)> *);
template <class T> F b (...);
static_assert (sizeof (b<char> (nullptr)) == sizeof (F), "b");

// CONTROL: a braced initializer's narrowing does fail the substitution.
template <class T> P c (decltype (char{g (sizeof (T) + 1003)}) *);
template <class T> F c (...);
static_assert (sizeof (c<char> (nullptr)) == sizeof (F), "c");
