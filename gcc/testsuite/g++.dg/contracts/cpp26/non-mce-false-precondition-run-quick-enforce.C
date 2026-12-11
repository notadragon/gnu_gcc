// non-mce-false-precondition-run.C under the quick_enforce semantic at -O0:
// the first violation, in g1, terminates.
// { dg-do run { target c++26 } }
// { dg-shouldfail "a violated precondition terminates under quick_enforce" }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=quick_enforce -O0" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include "non-mce-false-precondition-run.C"

// quick_enforce traps without calling the handler.
// { dg-output "start reports=0\[\r\n\]+(?!violation|after)" }
