// A precondition that allocates and never deallocates, evaluated during
// constant evaluation under enforce: the predicate is not a core constant
// expression, which is a contract violation and an error ("contract
// condition is not constant", notadragon_wg21 DECISIONS.md E232, E225),
// with a note at the allocation (GCC-1018, fixed).  Observe is
// constexpr-predicate-allocation.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

constexpr int g (int x) pre (*new int (x) == x) { return x; }	// { dg-error "contract condition is not constant" }
// { dg-message "storage allocated here by the predicate is not deallocated" "" { target *-*-* } .-1 }
constexpr int b = g (1);	// { dg-bogus "allocated storage has not been deallocated" }
