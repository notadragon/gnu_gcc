// GCC-1012: a contract violation found while GCC folds a constexpr call in a
// context that is not manifestly constant-evaluated is diagnosed -- an error
// under a terminating semantic, so a valid program is rejected.  Neither
// call below is manifestly constant-evaluated: x is an automatic variable
// that is not const, and the return value is an ordinary expression.  The
// precondition is evaluated at run time, and under enforce the program
// terminates there ([basic.contract.eval]: only a violation in a manifestly
// constant-evaluated context makes the program ill-formed).
//
//   g++ -std=c++26 -fcontracts -fsyntax-only gcc-1012-non-mce-violation-rejected.cpp

constexpr int f (int x) pre (x > 0) { return x; }

int g1 () { int x = f (0); return x; }
int g2 () { return f (0) + 1; }
