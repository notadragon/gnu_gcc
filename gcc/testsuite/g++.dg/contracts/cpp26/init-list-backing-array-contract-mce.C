// The manifestly constant-evaluated counterparts of
// init-list-backing-array-contract.C (GCC-1011): a lifetime-extended
// temporary's initialization is manifestly constant-evaluated when the
// extending variable is potentially-constant (a reference) or the temporary
// has static storage duration, so a contract violation in an evaluation that
// otherwise completes is diagnosed -- once, though the narrowing check of a
// braced initializer may report it first.  One dg-regexp per expected
// diagnostic, so that a second one is an excess error.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }
// What is not constant, and the call context, are not what this tests.
// { dg-prune-output "is not a constant expression" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }
// { dg-prune-output "could not convert template argument" }

#include <initializer_list>

struct R1 { int n; constexpr int peek (int o) const pre (o < n) { return o; } };
struct R2 { int n; constexpr int peek (int o) const pre (o < n) { return o; } };
struct R3 { int n; constexpr int peek (int o) const pre (o < n) { return o; } };
struct R4 { int n; constexpr int peek (int o) const pre (o < n) { return o; } };
// { dg-regexp {[^\n]*init-list-backing-array-contract-mce\.C:19:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*init-list-backing-array-contract-mce\.C:20:[0-9]+: error: contract condition is not constant\n} }
// { dg-regexp {[^\n]*init-list-backing-array-contract-mce\.C:21:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*init-list-backing-array-contract-mce\.C:22:[0-9]+: error: contract predicate is false in constant expression\n} }

// A reference is potentially-constant.
int
ref (const R1 &r)
{
  const int &x = r.peek (0);
  return x;
}

// A temporary with static storage duration.
unsigned
static_list (const R2 &r)
{
  static std::initializer_list<int> l{r.peek (0)};
  return l.size ();
}

// A constexpr variable's braced initializer, whose narrowing check reports
// the violation; the variable's own evaluation does not report it again.
constexpr R3 c3{1};
constexpr char x3{c3.peek (5)};

// A template argument's: widening, reported by the argument's evaluation.
template<long N> struct X {};
constexpr R4 c4{1};
X<long{c4.peek (5)}> x4;
