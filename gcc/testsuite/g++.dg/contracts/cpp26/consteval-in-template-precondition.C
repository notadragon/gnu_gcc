// An immediate invocation in the precondition or postcondition of a
// constexpr function template specialization does not make the
// specialization an immediate function: a function's contract assertions
// are not its function-body, and only an immediate-escalating expression
// in the function-body escalates it ([expr.const]; notadragon_wg21
// DECISIONS.md E243 (1a)).  So `ce (x)' is an immediate invocation outside
// an immediate function context whose argument is not a constant, and the
// specialization is ill-formed however it is called.
//
// GCC-1031 (fixed; stock GCC too): GCC promoted the specialization to an
// immediate function and then rejected only the call with a runtime
// argument.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, which crashed in code generation emitting the immediate call.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }
// { dg-prune-output "'(v|x|r)' is not a constant expression" }

consteval int ce (int x) { return x; }
template <class T> constexpr int in_pre (T x) pre (ce (x) > 0) { return x; }	// { dg-error "call to consteval function 'ce" }
// { dg-bogus "promoted to an immediate function" "" { target *-*-* } .-1 }
template <class T> constexpr int in_post (T x) post (r: ce (r) > 0) { return x; }	// { dg-error "call to consteval function 'ce" }
// { dg-bogus "promoted to an immediate function" "" { target *-*-* } .-1 }

int rt (int v) { return in_pre (v); }	// { dg-bogus "call to consteval function 'in_pre" }
int rt2 (int v) { return in_post (v); }	// { dg-bogus "call to consteval function 'in_post" }
int ct () { return in_pre (1) + in_post (1); }
