// Watch test for an open bug (GCC-1055, PR126746; stock GCC too, not a
// contracts bug): an object of a [[clang::trivial_abi]] class passed by value
// is destroyed by the callee, and destroyed again at the end of the caller's
// full-expression.  Expected: made once, never copied, and destroyed exactly
// once, by the callee, before the full-expression ends.  It sits with the
// other watch tests and uses no contracts.  When it is fixed,
// dg-xfail-run-if reports an XPASS.
// { dg-do run { target c++26 } }
// { dg-xfail-run-if "GCC-1055" { *-*-* } }

static int made, copied, destroyed;

struct [[clang::trivial_abi]] S
{
  int val;
  S (int v) : val (v) { ++made; }
  S (const S &o) : val (o.val) { ++copied; }
  ~S () { ++destroyed; }
};

[[gnu::noinline]] int
f (S s)
{ return s.val; }

int main ()
{
  int seen = (f (S (5)), destroyed);
  if (seen != 1)		// not destroyed exactly once by the callee
    return 1;
  if (made != 1 || copied != 0)
    return 2;
  if (destroyed != 1)		// destroyed again by the caller
    return 3;
}
