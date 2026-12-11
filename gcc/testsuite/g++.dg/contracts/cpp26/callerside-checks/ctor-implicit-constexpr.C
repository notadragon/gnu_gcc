// ctor.C with -fimplicit-constexpr, which makes X's constructor constexpr.
// X x(-42) in main still initializes an automatic variable, which is not
// manifestly constant-evaluated, so the false precondition, checked
// caller-side, is a run-time violation only: no diagnostic (GCC-1012).
// { dg-do compile { target c++20 } }
// { dg-additional-options "-fcontracts -fcontracts-client-check=pre -fimplicit-constexpr -Wno-c++26-extensions" }

#include "ctor.C"
