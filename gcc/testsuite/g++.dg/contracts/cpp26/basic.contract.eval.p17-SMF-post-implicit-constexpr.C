// basic.contract.eval.p17-SMF-post.C with -fimplicit-constexpr, which makes X's
// constructor constexpr.  X x(-42) in main still initializes an automatic
// variable, which is not manifestly constant-evaluated, so the false
// postcondition is a run-time violation only: no diagnostic (GCC-1012).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fimplicit-constexpr" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include "basic.contract.eval.p17-SMF-post.C"
