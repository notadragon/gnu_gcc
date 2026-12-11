// non-mce-false-precondition.C under the quick_enforce semantic at -O0,
// through code generation: still no diagnostic.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=quick_enforce -O0" }

#include "non-mce-false-precondition.C"
