// GCC-1041: client-check-predicate-temporary.C with outlined checks
// (-fcontract-checks-outlined).
// Mirror: none (Clang has no caller-side checking).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -fcontracts-client-check=all -fcontract-checks-outlined" }

#include "client-check-predicate-temporary.C"
