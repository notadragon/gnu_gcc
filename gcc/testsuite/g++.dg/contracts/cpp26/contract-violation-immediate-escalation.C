// A contract violation during constant evaluation never makes a function
// immediate-escalating (notadragon_wg21 DECISIONS.md E243 (2a), E225).
// `ce (0)' in h's body violates ce's precondition; under enforce that is
// an error reported at the precondition, and h stays an ordinary constexpr
// function, so `h (v)' with a runtime argument is not itself an error
// (GCC-1032, fixed; stock GCC too promoted h<int> to an immediate function
// and rejected the call).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

consteval int ce (int x) pre (x > 0) { return x; }	// { dg-error "contract predicate is false" }
template <class T> constexpr int h (T t) { return ce (0) + t; }
int rt (int v) { return h (v); }	// { dg-bogus "call to consteval function 'h" }
// { dg-bogus "promoted to an immediate function" "" { target *-*-* } .-1 }
