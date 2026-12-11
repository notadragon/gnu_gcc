// A precondition that allocates and never deallocates, evaluated during
// constant evaluation under observe: the leak belongs to the predicate's
// evaluation, so the predicate is not a core constant expression, which is
// a contract violation, reported ("contract condition is not constant") and
// continued past, the allocation being discarded with the predicate's other
// effects (notadragon_wg21 DECISIONS.md E232, E225, E8).  So `b' is a
// constant (GCC-1018, fixed; stock GCC too rejected the initializer as
// "not a constant expression because allocated storage has not been
// deallocated").  Enforce is constexpr-predicate-allocation-enforce.C.
//
// Mirror: clang/test/Contracts/constexpr-predicate-leak.cpp in the
// llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

constexpr int g (int x) pre (*new int (x) == x) { return x; }	// { dg-warning "contract condition is not constant" }
constexpr int b = g (1);	// { dg-bogus "allocated storage has not been deallocated" }
static_assert (b == 1);
