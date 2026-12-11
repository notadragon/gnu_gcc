// non-mce-false-precondition-run.C under the enforce semantic at -O0:
// the first violation, in g1, terminates.
// { dg-do run { target c++26 } }
// { dg-shouldfail "a violated precondition terminates under enforce" }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -O0" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include "non-mce-false-precondition-run.C"

// The handler runs once, and nothing runs after it.
// { dg-output "start reports=0\[\r\n\]+violation\[\r\n\]+(?!violation|after)" }
