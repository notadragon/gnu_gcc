// GCC-1014: a false precondition reached by the narrowing check of a braced
// initializer in a SFINAE context (decltype (T{fs (5)})), ignore semantic:
// the control for sfinae-narrowing-contract-reentry.C and its -quick-enforce
// and -observe variants.  Nothing evaluates the predicate, so nothing is
// reported and stock trunk does not ICE either.
//
// Pinned: no diagnostic, and the first overload is chosen (the fallback is
// deleted), as E226 (a) asks under every semantic.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=ignore -O0" }
// { dg-prune-output "In substitution of" }
// { dg-prune-output "In instantiation of" }
// { dg-prune-output "required from here" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

constexpr int fs (int v) pre (v < 5) { return v; }

template <class T> int u (decltype (T{fs (5)}) *) { return 1; }
template <class T> int u (...) = delete;

int x = u<char> (nullptr);
