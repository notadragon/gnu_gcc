// Consumer for contract-p4451-hu-both_a.X: "import <contracts>;" precedes
// the assertion-control-specifiers.
// { dg-additional-options "-fmodules -fcontracts-p3400 -fcontracts-p4451" }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }

import <contracts>;
namespace scl = std::contracts::controls;

int f (int x) pre<std::contracts::controls::enforced> (x > 0) post<scl::enforced> (r : r > 0)
{
  using namespace std::contracts::controls;
  contract_assert<enforced> (x > 1);
  return x;
}
