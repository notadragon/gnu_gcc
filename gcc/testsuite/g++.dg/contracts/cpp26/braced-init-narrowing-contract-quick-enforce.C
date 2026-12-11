// braced-init-narrowing-contract.C under the quick_enforce semantic: the same
// errors, once each.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=quick_enforce -O0" }
// { dg-prune-output "is not a constant expression" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }
// { dg-prune-output "could not convert template argument" }

#include "braced-init-narrowing-contract.C"

// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:31:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:32:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:33:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:34:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:35:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:36:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:37:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:42:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:43:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:45:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:46:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:47:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:57:[0-9]+: error: narrowing conversion of .1000. from .int. to .char.[^\n]*\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:58:[0-9]+: error: narrowing conversion of .1005. from .int. to .char.[^\n]*\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:98:[0-9]+: error: narrowing conversion of .nc_fits[^\n]*\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:102:[0-9]+: error: contract predicate is false in constant expression\n} }
