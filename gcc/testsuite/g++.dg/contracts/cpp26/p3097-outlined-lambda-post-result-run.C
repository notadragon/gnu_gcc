// GCC-1045: under P3097 with -fcontract-checks-outlined, a virtual function
// with a captureless lambda in its precondition and a postcondition, called
// both virtually and directly, ICEd.  Each check now runs once per check
// site on each call path -- a direct call checks the function's own
// contracts, a virtual call those in the interface wrapper and then the
// function's own -- reads the returned value and reports its violation, as
// inline checks do (p3097-outlined-lambda-post-result-run-inline.C).
// Mirror: none (outlined checks are GCC-only).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3097 -fcontract-checks-outlined -fcontract-evaluation-semantic=observe" }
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
  virtual int v (int x)
    pre ([] (int q) { return pre_ran () && q > 0; } (x))
    post (r: post_ran () && r > 5)
  { return x; }
};

struct C
{
  virtual int v (int x)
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

__attribute__ ((noipa)) int
call (B &b, int x)
{
  return b.v (x);
}

__attribute__ ((noipa)) int
call (C &c, int x)
{
  return c.v (x);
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
  call (b, 7);
  expect (0, 2, 2, 0);
  call (b, 1);
  expect (2, 2, 2, 0);
  call (b, 0);
  expect (4, 2, 2, 0);

  C c;
  c.v (7);
  expect (0, 1, 1, 1);
  c.v (1);
  expect (2, 1, 1, 1);
  call (c, 7);
  expect (0, 2, 2, 2);
  call (c, 1);
  expect (4, 2, 2, 2);
  call (c, 0);
  expect (6, 2, 2, 2);
}
