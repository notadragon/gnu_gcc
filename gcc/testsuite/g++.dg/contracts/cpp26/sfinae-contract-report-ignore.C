// sfinae-contract-report.C under the ignore semantic: nothing is evaluated,
// nothing is reported, and the same candidates are chosen.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=ignore -O0" }
// { dg-prune-output "the comparison reduces to" }

#include "sfinae-contract-report.C"

// { dg-bogus "static assertion failed" "GCC-1015" { xfail *-*-* } 108 }
