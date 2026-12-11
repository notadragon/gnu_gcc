// GCC-1014: a false precondition reached by the narrowing check of a braced
// initializer in a SFINAE context.  Stock trunk reports the violation four
// times and then ICEs with "error reporting routines re-entered"; 16.2.0
// reports it once and does not ICE.
//
//   g++ -std=c++26 -fcontracts -fsyntax-only gcc-1014-sfinae-narrowing-contract-reentry.cpp

constexpr int fs (int v) pre (v < 5) { return v; }
template <class T> int t (decltype (T{fs (5)}) *) { return 1; }
template <class T> int t (...) { return 2; }
int x = t<char> (nullptr);
