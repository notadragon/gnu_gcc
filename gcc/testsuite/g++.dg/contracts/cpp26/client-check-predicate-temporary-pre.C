// GCC-1041: client-check-predicate-temporary.C with
// -fcontracts-client-check=pre.
// Mirror: none (Clang has no caller-side checking).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -fcontracts-client-check=pre" }

#include "client-check-predicate-temporary.C"
