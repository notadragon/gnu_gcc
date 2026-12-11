// GCC-1014: a false precondition reached by the narrowing check of a braced
// initializer in a SFINAE context (decltype (T{fs (5)})), quick_enforce semantic.
// Stock trunk reports the violation four times and then ICEs with "error
// reporting routines re-entered": printing the instantiation context
// re-substitutes the decltype, whose narrowing check evaluates fs (5) again
// and diagnoses the contract from inside the diagnostic machinery, though
// that substitution does not complain.  Here the substitution reports the
// problem (E226 (a)), nothing is reported while another diagnostic is being
// emitted, and the same signature substituted again does not report again.
//
// Pinned: no ICE, the first overload is chosen (the fallback is deleted), as
// E226 (a) asks under every semantic, and exactly one report (the dg-regexp
// prunes one, so a second is an excess error).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=quick_enforce -O0" }
// { dg-prune-output "In substitution of" }
// { dg-prune-output "In instantiation of" }
// { dg-prune-output "required from here" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

constexpr int fs (int v) pre (v < 5) { return v; }

template <class T> int u (decltype (T{fs (5)}) *) { return 1; }
template <class T> int u (...) = delete;

int x = u<char> (nullptr);

// { dg-regexp {[^\n]*sfinae-narrowing-contract-reentry-quick-enforce\.C:22:[0-9]+: error: contract predicate is false in constant expression\n} }
