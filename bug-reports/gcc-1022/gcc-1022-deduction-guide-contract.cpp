// GCC-1022: a deduction guide with a function contract specifier is
// accepted.
//
// Compile: g++ -std=c++26 -fcontracts -fsyntax-only
//              gcc-1022-deduction-guide-contract.cpp
// Expected: an error on each guide ([temp.deduct.guide] has no contract
// specifiers).
// GCC: clean.

template <class T> struct A { A (T); };
template <class T> A (T) -> A<T> pre (true);
A (int) -> A<int> post (true);
