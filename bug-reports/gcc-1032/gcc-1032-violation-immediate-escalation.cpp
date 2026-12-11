// GCC-1032: a contract violation in an immediate invocation makes the
// enclosing constexpr function template specialization an immediate
// function.
//
// Compile: g++ -std=c++26 -fcontracts -fsyntax-only
//              gcc-1032-violation-immediate-escalation.cpp
// Expected: the violation of ce's precondition is diagnosed (enforce,
// the default); h<int> stays an ordinary constexpr function and the call
// in rt is not an error.
// GCC: h<int> is "promoted to an immediate function because its body
// contains an immediate-escalating expression", and `h (v)' is rejected.

consteval int ce (int x) pre (x > 0) { return x; }
template <class T> constexpr int h (T t) { return ce (0) + t; }
int rt (int v) { return h (v); }
