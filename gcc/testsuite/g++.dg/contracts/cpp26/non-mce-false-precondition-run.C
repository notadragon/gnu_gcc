// A precondition that is false for a constant argument, on a constexpr
// function whose evaluation otherwise completes as a constant, is checked at
// run time when the call is not manifestly constant-evaluated: an automatic,
// non-const local initialized by the call, a returned call, a returned call
// through a constexpr function, and a call reached through a constexpr
// function that is called at run time.  Under observe each violation is
// reported once and execution continues.  The siblings run it at -O2 and
// under enforce and quick_enforce, which terminate at the first violation.
// The compile-time half, with no diagnostic, is non-mce-false-precondition.C.
//
// Mirror: clang/test/Contracts/Runnable/non-mce-false-precondition-run.cpp
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>
#include <cstdio>

static int reports;

void
handle_contract_violation (const std::contracts::contract_violation &)
{
  ++reports;
  std::printf ("violation\n");
  std::fflush (stdout);
}

constexpr int c (int x) pre (x > 5) { return x; }
constexpr int h () { return c (1); }

constexpr int f (int x) pre (x > 0) { return x; }
constexpr int k () { return f (0); }

[[gnu::noinline]] int
g1 ()
{
  int x = f (0);
  return x;
}

[[gnu::noinline]] int r1 () { return f (0); }
[[gnu::noinline]] int r4 () { return k (); }

int
main ()
{
  std::printf ("start reports=%d\n", reports);
  std::fflush (stdout);
  int a = g1 ();
  std::printf ("after g1 %d reports=%d\n", a, reports);
  std::fflush (stdout);
  int r = r1 ();
  std::printf ("after r1 %d reports=%d\n", r, reports);
  std::fflush (stdout);
  int s = r4 ();
  std::printf ("after r4 %d reports=%d\n", s, reports);
  std::fflush (stdout);
  int b = h ();
  std::printf ("after h %d reports=%d\n", b, reports);
  std::fflush (stdout);
  return reports == 4 ? 0 : 1;
}

// { dg-output "start reports=0\[\r\n\]+violation\[\r\n\]+after g1 0 reports=1\[\r\n\]+" }
// { dg-output "violation\[\r\n\]+after r1 0 reports=2\[\r\n\]+" }
// { dg-output "violation\[\r\n\]+after r4 0 reports=3\[\r\n\]+" }
// { dg-output "violation\[\r\n\]+after h 1 reports=4" }
