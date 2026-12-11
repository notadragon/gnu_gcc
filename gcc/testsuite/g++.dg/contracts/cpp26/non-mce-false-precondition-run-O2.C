// non-mce-false-precondition-run.C at -O2: each violation is still reported
// once at run time.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O2" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include "non-mce-false-precondition-run.C"

// { dg-output "start reports=0\[\r\n\]+violation\[\r\n\]+after g1 0 reports=1\[\r\n\]+" }
// { dg-output "violation\[\r\n\]+after r1 0 reports=2\[\r\n\]+" }
// { dg-output "violation\[\r\n\]+after r4 0 reports=3\[\r\n\]+" }
// { dg-output "violation\[\r\n\]+after h 1 reports=4" }
