// non-mce-false-precondition.C under the observe semantic at -O0,
// through code generation: still no diagnostic.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }

#include "non-mce-false-precondition.C"
