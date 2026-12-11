// GCC-1045: p3097-outlined-lambda-post-result.C with quick_enforce.
// Mirror: none (outlined checks are GCC-only).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3097 -fcontract-checks-outlined -fcontract-evaluation-semantic=quick_enforce" }

#include "p3097-outlined-lambda-post-result.C"
