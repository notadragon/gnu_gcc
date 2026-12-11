// Implementation unit of contract-p4451-impl-both_a.C: the interface's
// import of std precedes the assertion-control-specifier.
// { dg-additional-options "-fmodules -fcontracts-p3400 -fcontracts-p4451" }

module p4451m_both;
using std::contracts::controls::enforced;

static int g (int x) pre<enforced> (x > 0) { return x; }

int f (int x)
{
  contract_assert<enforced> (x > 0);
  return g (x);
}
