// P4451: "import std;" declares std::contracts::controls::enforced, so
// an assertion-control-specifier naming it after it is accepted.
// Under -fcontracts-p3400 and -fcontracts-p4451 (the P3400 label).

// { dg-additional-options "-fmodules --compile-std-module -fcontracts-p3400 -fcontracts-p4451" }
// { dg-do compile { target c++26 } }
// { dg-module-cmi std }
// { dg-module-cmi std.compat }
// { dg-module-cmi <bits/stdc++.h> }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }

import std;
namespace scl = std::contracts::controls;

int f (int x) pre<std::contracts::controls::enforced> (x > 0)
  post<::std::contracts::controls::enforced> (r : r > 0)
{
  using std::contracts::controls::enforced;
  contract_assert<enforced> (x > 1);
  return x;
}

struct S
{
  int m (int x) pre<scl::enforced> (x > 0) { return x; }
};

constexpr auto &t = std::contracts::controls::enforced;
