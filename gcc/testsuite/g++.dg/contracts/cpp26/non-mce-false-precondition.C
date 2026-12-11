// A precondition that is false for a constant argument, on a constexpr
// function whose evaluation otherwise completes as a constant, in calls that
// are not manifestly constant-evaluated.  [basic.contract.eval] makes a
// violation ill-formed only in a manifestly constant-evaluated context, so
// these are well-formed and nothing is diagnosed under enforce, quick_enforce
// or observe, at -O0 or -O2, through code generation; a call that is reached
// is checked at run time (non-mce-false-precondition-run.C).  The siblings
// non-mce-false-precondition-{observe,quick-enforce}{,-O2}.C and
// non-mce-false-precondition-O2.C include this file under the other semantics
// and -O2.
//
// Mirror: clang/test/Contracts/non-mce-false-precondition.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -O0" }

// h is never called, so c (1) is never evaluated at all.
constexpr int c (int x) pre (x > 5) { return x; }
constexpr int h () { return c (1); }

// An automatic, non-const local initialized by the call.
constexpr int f (int x) pre (x > 0) { return x; }

int
g1 ()
{
  int x = f (0);
  return x;
}

// Returned expressions, directly and through a constexpr function whose body
// calls f (0).  Code generation may fold them, but that fold is not manifestly
// constant-evaluated either, so it reports nothing.
constexpr int k () { return f (0); }

int r1 () { return f (0); }
int r2 () { return f (0) + 1; }

int
r3 ()
{
  int b = k ();
  return b;
}

int r4 () { return k (); }
