// constexpr-contract-manifest-codegen.C at -O2: each manifestly
// constant-evaluated context is still reported once.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O2" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }
// { dg-prune-output "In file included from" }

#include "constexpr-contract-manifest-codegen.C"
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:18:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:19:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:20:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:21:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:22:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:23:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:24:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:25:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:26:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:27:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:28:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:29:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*constexpr-contract-manifest-codegen\.C:30:[0-9]+: warning: contract predicate is false in constant expression\n} }
