// GCC-1018: a precondition that allocates and does not deallocate makes the
// enclosing constant initializer non-constant under observe.
//
// Compile: g++ -std=c++26 -fcontracts -fcontract-evaluation-semantic=observe
//              -fsyntax-only gcc-1018-predicate-allocation-constexpr.cpp
// Expected: at most a warning for the precondition (it is not a constant
// expression, or its effects are discarded); `b' is a constant.
// GCC: "'g(1)' is not a constant expression because allocated storage has
// not been deallocated", and the static_assert is not constant.

constexpr int g (int x) pre (*new int (x) == x) { return x; }
constexpr int b = g (1);
static_assert (b == 1);
