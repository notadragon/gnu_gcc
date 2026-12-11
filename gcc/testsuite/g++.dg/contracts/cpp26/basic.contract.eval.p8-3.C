// basic.contract.eval/p8
// If a contract violation occurs in a context that is manifestly
// constant-evaluated ([expr.const]), and the evaluation semantic is a
// terminating semantic, the program is ill-formed.
// { dg-do compile { target c++23 } }
// { dg-additional-options "-fcontracts -Wno-c++26-extensions" }

consteval auto foo( auto x ) pre( false ) { return x; }
// { dg-error {contract predicate is false in constant expression} "" { target *-*-* } .-1 }

static_assert(foo( 42 ) == 42, "");

int main() {
  foo( 42 ); // { dg-bogus {call to consteval function} "a contract violation does not make it not a constant (E243 (2a))" }
}
