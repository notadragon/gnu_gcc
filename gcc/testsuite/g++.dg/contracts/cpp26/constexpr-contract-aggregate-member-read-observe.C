// A constexpr aggregate whose initializer calls a function with a false
// precondition, read by a returned expression in a function that is compiled
// through code generation.  The initializer of v7 is manifestly
// constant-evaluated, so under observe the violation is reported there, once;
// the read of v7.a in g is not a second evaluation of the contract, so
// nothing more is reported when g is compiled.  The dg-regexp prunes one
// report, so a second is an excess error (a dg-warning would match both).
// constexpr-contract-aggregate-member-read-enforce.C is the enforce form.
//
// Mirror: clang/test/Contracts/constexpr-contract-manifest-codegen.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// The call context is not what this tests.
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

constexpr int f (int x) pre (x > 0) { return x; }
// { dg-regexp {[^\n]*constexpr-contract-aggregate-member-read-observe\.C:17:[0-9]+: warning: contract predicate is false in constant expression\n} }

struct S { int a, b; };

constexpr S v7{f (0), 1};

int g () { return v7.a; }
