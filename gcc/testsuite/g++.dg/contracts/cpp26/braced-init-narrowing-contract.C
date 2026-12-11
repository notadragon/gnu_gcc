// The narrowing check of a braced initializer judges a source whose only
// non-constant part is a contract predicate as a constant: its value decides
// whether the conversion narrows, and the contract violation -- a predicate
// that is not constant, or is false -- is diagnosed as for an array bound,
// an error under a terminating semantic and a warning under observe, once.
// A value that does not fit is a narrowing error as well.  A conversion that
// cannot narrow (the same type, widening, an int list, an aggregate) needs
// nothing from the value and is not diagnosed where the construct is not
// manifestly constant-evaluated; where it is, the construct's own evaluation
// reports, and a construct whose source the narrowing check evaluated too
// still reports once.  Each case has a callee of its own, and each expected
// diagnostic one dg-regexp, which prunes one report, so a second is an
// excess error.  Compiled through code generation.
// braced-init-narrowing-contract-quick-enforce.C and -observe.C include this
// file; -run.C runs the observe case.  The last case is an array bound, whose
// conversion to size_t is narrowing-checked too.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -O0" }
// What is not constant, the call context and the template argument's
// conversion are not what this tests.
// { dg-prune-output "is not a constant expression" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }
// { dg-prune-output "could not convert template argument" }

#include <initializer_list>

struct R { int n; };

// Not constant: the predicate reads r.n.
constexpr int nc_fits (const R &r, int o) pre (o < r.n) { return o; }
constexpr int nc_nofit (const R &r, int o) pre (o < r.n) { return o + 1000; }
constexpr int nc_float (const R &r, int o) pre (o < r.n) { return o; }
constexpr int nc_ret (const R &r, int o) pre (o < r.n) { return o; }
constexpr int nc_cast (const R &r, int o) pre (o < r.n) { return o; }
constexpr int nc_const (const R &r, int o) pre (o < r.n) { return o; }
constexpr int nc_static (const R &r, int o) pre (o < r.n) { return o; }
constexpr int nc_cannot (const R &r, int o) pre (o < r.n) { return o; }
constexpr float nc_widen (const R &r, int o) pre (o < r.n) { return o; }

// False.
constexpr int f_fits (int o) pre (o < 1) { return o; }
constexpr int f_nofit (int o) pre (o < 1) { return o + 1000; }
constexpr int f_cannot (int o) pre (o < 1) { return o; }
constexpr int f_mce (int o) pre (o < 1) { return o; }
constexpr int f_mce_cannot (int o) pre (o < 1) { return o; }
constexpr int f_targ (int o) pre (o < 1) { return o; }

struct A { int i; long l; };
template<char N> struct X {};

// Fits.
char nc_fits_1 (const R &r) { char x{nc_fits (r, 0)}; return x; }
char f_fits_1 () { char x{f_fits (5)}; return x; }

// Does not fit.
char nc_nofit_1 (const R &r) { char x{nc_nofit (r, 0)}; return x; }
char f_nofit_1 () { char x{f_nofit (5)}; return x; }

// int to float can narrow; float to double cannot.
float nc_float_1 (const R &r) { float x{nc_float (r, 0)}; return x; }
double nc_widen_1 (const R &r) { double x{nc_widen (r, 0)}; return x; }

// A return statement's and a functional cast's braced initializers.
char nc_ret_1 (const R &r) { return {nc_ret (r, 0)}; }
int nc_cast_1 (const R &r) { return char{nc_cast (r, 0)}; }

// Cannot narrow: the same type, widening, an int list, an aggregate.
long
nc_cannot_1 (const R &r)
{
  int i{nc_cannot (r, 0)};
  long l{nc_cannot (r, 0)};
  std::initializer_list<int> li{nc_cannot (r, 0)};
  A a{nc_cannot (r, 0), nc_cannot (r, 0)};
  return i + l + li.size () + a.i + a.l;
}

long
f_cannot_1 ()
{
  int i{f_cannot (5)};
  long l{f_cannot (5)};
  std::initializer_list<int> li{f_cannot (5)};
  A a{f_cannot (5), f_cannot (5)};
  return i + l + li.size () + a.i + a.l;
}

// Manifestly constant-evaluated: the variable's own evaluation reaches the
// same call as the narrowing check.
constexpr char mce{f_mce (5)};
constexpr long mce_cannot{f_mce_cannot (5)};
X<char{f_targ (6)}> targ;
int nc_const_1 (const R &r) { const char x{nc_const (r, 0)}; return x; }
int nc_static_1 (const R &r) { static char x{nc_static (r, 0)}; return x; }

// Not constant for another reason: no contract diagnostic, and narrowing.
char other (int k) { char x{nc_fits (R{k}, k)}; return x; } // { dg-error "narrowing conversion" }

// An array bound: a constant bound under every semantic (M9), so not a VLA,
// which the testsuite's -pedantic-errors would reject.
constexpr int f_bound (int o) pre (o < 1) { return o; }
int bound () { char a[f_bound (7)]; return sizeof a; }

// Once each: the not-constant predicates (nc_cannot and nc_widen are not
// diagnosed), the false ones (f_cannot is not), and the two narrowing errors.
// { dg-regexp {[^\n]*braced-init-narrowing-contract\.C:102:[0-9]+: error: contract predicate is false in constant expression\n} }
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
