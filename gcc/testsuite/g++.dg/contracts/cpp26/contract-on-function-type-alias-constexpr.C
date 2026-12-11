// The specifiers of a function first declared through a function type alias
// (DECISIONS.md E228.1; GCC-1026) are evaluated when the function is called
// in a constant expression, through the definition, which names the
// parameter the owning declaration does not.
//
// Mirror: clang/test/Contracts/contract-on-function-type-alias-constexpr.cpp
// in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

using cft = int(int);
constexpr cft cf post(r : r > 0);	// { dg-error "contract predicate is false" }
constexpr int cf(int x) { return x; }
static_assert(cf(1) == 1);
constexpr int cf_bad = cf(0);

using cmf = int() const;
struct T {
  int v;
  constexpr cmf get post(r : r == v);
};
constexpr int T::get() const { return v; }
static_assert(T{3}.get() == 3);
