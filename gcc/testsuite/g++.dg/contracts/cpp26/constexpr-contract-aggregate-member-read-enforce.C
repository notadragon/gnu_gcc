// constexpr-contract-aggregate-member-read-observe.C under the enforce
// semantic: the false precondition in the manifestly constant-evaluated
// initializer of v7 is an error, reported once; compiling the read of v7.a
// in g reports nothing more.  The dg-regexp prunes one report, so a second is
// an excess error.
//
// Mirror: clang/test/Contracts/constexpr-contract-manifest-codegen.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -O0" }
// The call context is not what this tests.
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

constexpr int f (int x) pre (x > 0) { return x; }
// { dg-regexp {[^\n]*constexpr-contract-aggregate-member-read-enforce\.C:14:[0-9]+: error: contract predicate is false in constant expression\n} }

struct S { int a, b; };

constexpr S v7{f (0), 1};

int g () { return v7.a; }
