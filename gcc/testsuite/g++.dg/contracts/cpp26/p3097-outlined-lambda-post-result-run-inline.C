// GCC-1045: p3097-outlined-lambda-post-result-run.C with inline checks,
// whose counts the outlined ones must match.
// Mirror: none (outlined checks are GCC-only).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3097 -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include "outlined-lambda-post-result-run.C"
