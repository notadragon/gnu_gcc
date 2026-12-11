// Under ignore no contract assertion is evaluated, so a call whose contracts
// would fail is a constant and __builtin_constant_p is true for it, in a
// constant context and inside a constexpr function alike.  Companion of
// builtin-constant-p-contract.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=ignore" }

constexpr int f (int x) pre (x > 0) { return x; }
constexpr int g (int x) { contract_assert (x > 0); return x; }
constexpr int h (int x) post (r : r > 0) { return x; }

static_assert (__builtin_constant_p (f (0)));
static_assert (__builtin_constant_p (g (0)));
static_assert (__builtin_constant_p (h (0)));

constexpr bool a = __builtin_constant_p (f (0));
static_assert (a);

constexpr bool inside_pre () { return __builtin_constant_p (f (0)); }
constexpr bool inside_assert () { return __builtin_constant_p (g (0)); }
constexpr bool inside_post () { return __builtin_constant_p (h (0)); }
static_assert (inside_pre ());
static_assert (inside_assert ());
static_assert (inside_post ());
