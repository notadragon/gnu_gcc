// GCC-1045: a captureless lambda in the precondition of a member function
// defined in its class left the postcondition's result binding outside the
// function, so the outlined postcondition check function
// (-fcontract-checks-outlined) read an uninitialized value instead of the
// returned one, and reported a violation for a returned 7.  Each check now
// runs once per call, reads the returned value and reports its violation,
// as inline checks do (outlined-lambda-post-result-run-inline.C).
// Mirror: none (outlined checks are GCC-only).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-checks-outlined -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations, pre_runs, post_runs, made, live;

void
handle_contract_violation (const std::contracts::contract_violation &)
{
  ++violations;
}

/* A predicate sees these as const; count through calls.  */

bool
pre_ran ()
{
  ++pre_runs;
  return true;
}

bool
post_ran ()
{
  ++post_runs;
  return true;
}

struct D
{
  int v;
  D (int v) : v (v) { ++made; ++live; }
  D (const D &) = delete;
  ~D () { --live; }
  bool ok () const { return v > 5; }
};

struct B
{
  int v (int x)
    pre ([] (int q) { return pre_ran () && q > 0; } (x))
    post (r: post_ran () && r > 5)
  { return x; }
};

struct C
{
  int v (int x)
    pre ([] (int q) { return pre_ran () && q > 0; } (x))
    post (r: [] (int q) { return post_ran () && q > 5; } (r))
    post (s: D{s}.ok ())
  { return x; }
};

void
expect (int v, int pr, int po, int m)
{
  if (violations != v || pre_runs != pr || post_runs != po || made != m
      || live != 0)
    __builtin_abort ();
  violations = pre_runs = post_runs = made = 0;
}

int
main ()
{
  B b;
  b.v (7);
  expect (0, 1, 1, 0);
  b.v (1);
  expect (1, 1, 1, 0);
  b.v (0);
  expect (2, 1, 1, 0);

  C c;
  c.v (7);
  expect (0, 1, 1, 1);
  c.v (1);
  expect (2, 1, 1, 1);
  c.v (0);
  expect (3, 1, 1, 1);
}
