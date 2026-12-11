// GCC-1041: client-check-predicate-temporary.C with quick_enforce.
// Mirror: none (Clang has no caller-side checking).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=quick_enforce -fcontracts-client-check=all" }

#include "client-check-predicate-temporary.C"
