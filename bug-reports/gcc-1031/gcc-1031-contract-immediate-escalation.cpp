// GCC-1031: an immediate invocation in a precondition or postcondition of
// a constexpr function template specialization escalates it to an
// immediate function, though contract assertions are not the
// function-body.
//
// Compile: g++ -std=c++26 -fcontracts -fsyntax-only
//              gcc-1031-contract-immediate-escalation.cpp
// Expected: an error at each `ce (...)' in a contract ("call to consteval
// function ... is not a constant expression"); no promotion.
// GCC: both specializations promoted to immediate functions; only the
// calls with a runtime argument are diagnosed.

consteval int ce (int x) { return x; }
template <class T> constexpr int in_pre (T x) pre (ce (x) > 0) { return x; }
template <class T> constexpr int in_post (T x) post (r: ce (r) > 0) { return x; }
int rt (int v) { return in_pre (v) + in_post (v); }
