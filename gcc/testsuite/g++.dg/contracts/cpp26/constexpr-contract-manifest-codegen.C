// Under observe, a precondition false in a manifestly constant-evaluated
// context is reported once, as a warning, when the translation unit is
// compiled through code generation: the variables and expressions below are
// also read, returned or emitted by code generation, and none of that reports
// the violation again.  Each context has a callee of its own and one dg-regexp
// per callee, which prunes one report, so a second is an excess error.
// constexpr-contract-manifest-codegen-O2.C is the same at -O2.  The calls
// that are not manifestly constant-evaluated at all are
// non-mce-false-precondition.C.
//
// Mirror: clang/test/Contracts/constexpr-contract-manifest-codegen.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// The call context is not what this tests.
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

constexpr int f1 (int x) pre (x > 0) { return x; }
constexpr int f2 (int x) pre (x > 0) { return x; }
constexpr int f3 (int x) pre (x > 0) { return x; }
constexpr int f4 (int x) pre (x > 0) { return x; }
constexpr int f5 (int x) pre (x > 0) { return x; }
constexpr int f6 (int x) pre (x > 0) { return x; }
constexpr int f7 (int x) pre (x > 0) { return x; }
constexpr int f8 (int x) pre (x > 0) { return x; }
constexpr int f9 (int x) pre (x > 0) { return x; }
constexpr int f10 (int x) pre (x > 0) { return x; }
constexpr int f11 (int x) pre (x > 0) { return x; }
constexpr int f12 (int x) pre (x > 0) { return x; }
constexpr int f13 (int x) pre (x > 0) { return x; }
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

struct S { int a, b; };
template <int N> struct T {};

constexpr int v1 = f1 (0);		// constexpr variable
constinit int v2 = f2 (0);		// constinit variable
static_assert (f3 (0) == 0);		// static_assert
T<f4 (0)> v4;				// template argument
int v5[f5 (0) + 1];			// array bound
consteval int ce (int x) { return f6 (x); }
int v6 = ce (0);			// consteval call
static const int v7 = f7 (0);		// constant-initialized static, read below
int v8 = f8 (0) + 1;			// constant initialization of a global
constexpr S v9{f9 (0), 1};		// aggregate element, read below
enum E { e10 = f10 (0) };		// enumerator

int
g11 (int k)
{
  if constexpr (f11 (0) == 0)		// if constexpr
    return k;
  return 0;
}

int
g12 (int k)
{
  switch (k)
    {
    case f12 (0):			// case label
      return 1;
    }
  return 0;
}

int
g13 ()
{
  int a[f13 (0) + 1] = {};		// a local array bound: a constant, not a VLA
  return a[0];
}

int use () { return v1 + v2 + v5[0] + v6 + v7 + v8 + v9.a + e10; }
int read_static () { return v7; }
int read_member () { return v9.a; }
