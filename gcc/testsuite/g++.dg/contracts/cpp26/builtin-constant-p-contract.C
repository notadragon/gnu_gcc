// __builtin_constant_p evaluates its operand speculatively: a call that is
// not a constant expression makes it false, silently.  A contract violation
// in that evaluation is likewise not reported, and makes the operand not a
// constant, so the builtin is false and is itself a constant (GCC-1019,
// fixed; stock GCC reported the violation, an error under enforce).  This
// holds for a precondition, a contract_assert in the body and a
// postcondition, in a constant context and outside one.  Companions:
// builtin-constant-p-contract-observe.C, builtin-constant-p-contract-ignore.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

constexpr int f (int x) pre (x > 0) { return x; }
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
constexpr bool c = __builtin_constant_p (f (1));
static_assert (c);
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
