// Implementation unit of contract-p4451-impl_a.C: the interface's
// import of std precedes the assertion-control-specifier.
// { dg-additional-options "-fmodules -fcontracts-p4451" }

module p4451m;
using std::contracts::controls::enforced;

static int g (int x) pre<enforced> (x > 0) { return x; }

int f (int x)
{
  contract_assert<enforced> (x > 0);
  return g (x);
}
