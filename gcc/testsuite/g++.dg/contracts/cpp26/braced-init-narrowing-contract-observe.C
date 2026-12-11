// braced-init-narrowing-contract.C under the observe semantic: each contract
// problem is a warning, once; the values that do not fit are still narrowing
// errors, and the template argument is accepted.
// braced-init-narrowing-contract-run.C runs the observe case.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

#include "braced-init-narrowing-contract.C"

// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:31:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:32:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:33:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:34:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:35:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:36:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:37:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:42:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:43:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:45:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:46:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:47:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:57:[0-9]+: error: narrowing conversion of .1000. from .int. to .char.[^\n]*\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:58:[0-9]+: error: narrowing conversion of .1005. from .int. to .char.[^\n]*\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:98:[0-9]+: error: narrowing conversion of .nc_fits[^\n]*\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:102:[0-9]+: warning: contract predicate is false in constant expression\n} }
