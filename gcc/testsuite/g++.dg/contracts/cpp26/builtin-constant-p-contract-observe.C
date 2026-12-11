// __builtin_constant_p evaluates its operand speculatively; under observe as
// under enforce, a contract violation met there is not reported and makes the
// operand not a constant, so the builtin is false.  A violation of the same
// assertion outside the speculation, earlier in the same evaluation, is
// reported once and does not make the speculative call a constant, and
// does not make a speculative call that satisfies its contracts not one.
// Companion of builtin-constant-p-contract.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

constexpr int f (int x) pre (x > 0) { return x; }
// Exactly two violations are reported on line 11: the ones in twice () and
// earlier () below.
// { dg-regexp {[^\n]*builtin-constant-p-contract-observe\.C:11:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*builtin-constant-p-contract-observe\.C:11:[0-9]+: warning: contract predicate is false in constant expression\n} }
constexpr int g (int x) { contract_assert (x > 0); return x; }
constexpr int h (int x) post (r : r > 0) { return x; }

// A precondition, a contract_assert in the body, a postcondition.
static_assert (!__builtin_constant_p (f (0)));
static_assert (!__builtin_constant_p (g (0)));
static_assert (!__builtin_constant_p (h (0)));

// Through a constexpr variable.
constexpr bool a = __builtin_constant_p (f (0));
static_assert (!a);

// A call that satisfies its contracts is a constant.
static_assert (__builtin_constant_p (f (1)));
static_assert (__builtin_constant_p (g (1)));
static_assert (__builtin_constant_p (h (1)));

// Inside a constexpr function.
constexpr bool inside_pre () { return __builtin_constant_p (f (0)); }
constexpr bool inside_assert () { return __builtin_constant_p (g (0)); }
constexpr bool inside_post () { return __builtin_constant_p (h (0)); }
constexpr bool inside_ok () { return __builtin_constant_p (f (1)); }
static_assert (!inside_pre ());
static_assert (!inside_assert ());
static_assert (!inside_post ());
static_assert (inside_ok ());

// Not reported in an initializer that is not required to be constant.
bool not_constexpr = __builtin_constant_p (f (0));
void
local ()
{
  bool b = __builtin_constant_p (g (0));
  bool d = __builtin_constant_p (h (0));
  (void) b;
  (void) d;
}

// The same assertion already violated outside the speculation, in the same
// evaluation: only that violation is reported, and the speculative call is
// still not a constant.
constexpr bool
twice ()
{
  f (0);
  return __builtin_constant_p (f (0));
}
static_assert (!twice ());

// An earlier violation in the same evaluation does not make a speculative
// call that satisfies its contracts not a constant.
constexpr bool
earlier ()
{
  f (0);
  return __builtin_constant_p (f (1));
}
static_assert (earlier ());
