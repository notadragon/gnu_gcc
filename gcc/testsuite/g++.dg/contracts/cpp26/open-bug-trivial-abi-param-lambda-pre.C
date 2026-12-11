// Watch test for an open bug (GCC-1049, PR129386): a lambda taking a
// [[clang::trivial_abi]] class by value, with a precondition naming the
// parameter, ICEs in gimplify_var_or_parm_decl.  When it is fixed, dg-ice
// reports an XPASS.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }
// { dg-ice "GCC-1049" }

struct [[clang::trivial_abi]] S
{
  int val;
  S (int v) : val (v) {}
  ~S () {}
};

int
use ()
{
  int cap = 10;
  auto lam = [cap] (const S s) pre (cap > 0 && s.val > 0)
  { return s.val + cap; };
  return lam (S (5));
}
