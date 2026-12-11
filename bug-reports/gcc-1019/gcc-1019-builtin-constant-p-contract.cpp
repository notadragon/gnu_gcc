// GCC-1019: __builtin_constant_p reports a contract violation in its
// operand instead of answering false.
//
// Compile: g++ -std=c++26 -fcontracts -fsyntax-only
//              gcc-1019-builtin-constant-p-contract.cpp
// Expected: clean (`a' is false, nothing is reported).
// GCC: "contract predicate is false in constant expression", then
// "non-constant condition for static assertion".

constexpr int f (int x) pre (x > 0) { return x; }
constexpr bool a = __builtin_constant_p (f (0));
static_assert (!a);

// control: a non-constant operand that is not a contract is quiet
int nc ();
constexpr int h (int x) { if (x <= 0) nc (); return x; }
constexpr bool c = __builtin_constant_p (h (0));
static_assert (!c);
