// sfinae-contract-report.C under the observe semantic: each problem is
// a warning, once, and the same candidates are chosen.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// { dg-prune-output "In substitution of" }
// { dg-prune-output "In instantiation of" }
// { dg-prune-output "required from here" }
// { dg-prune-output "required by substitution of" }
// { dg-prune-output "required for the satisfaction of" }
// { dg-prune-output "in requirements" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

#include "sfinae-contract-report.C"

// { dg-regexp {[^\n]*sfinae-contract-report\.C:31:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:32:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:33:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:34:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:35:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:36:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:37:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:38:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:39:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:40:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:41:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:42:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:43:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:44:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:45:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:46:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:46:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:47:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:48:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:49:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:50:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:51:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:52:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-bogus "static assertion failed" "GCC-1015" { xfail *-*-* } 108 }
