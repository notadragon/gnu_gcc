// GCC-1012, the strongest form: h is never called, so c (1) is never
// evaluated at all, and nothing here is manifestly constant-evaluated.  The
// program is well-formed and must be accepted ([basic.contract.eval]: only a
// violation in a manifestly constant-evaluated context makes the program
// ill-formed).  Stock trunk rejects it under enforce (the default) and
// quick_enforce, and warns under observe.
//
//   g++ -std=c++26 -fcontracts -fsyntax-only gcc-1012-never-called.cpp

constexpr int c (int x) pre (x > 5) { return x; }
constexpr int h () { return c (1); }   // never called

int main () { return 0; }
