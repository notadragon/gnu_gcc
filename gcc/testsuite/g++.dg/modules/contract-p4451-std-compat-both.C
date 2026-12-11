// P4451: "import std.compat;" declares std::contracts::controls::enforced, so
// an assertion-control-specifier naming it after it is accepted.
// Under -fcontracts-p3400 and -fcontracts-p4451 (the P3400 label).

// { dg-additional-options "-fmodules --compile-std-module -fcontracts-p3400 -fcontracts-p4451" }
// { dg-do compile { target c++26 } }
// { dg-module-cmi std }
// { dg-module-cmi std.compat }
// { dg-module-cmi <bits/stdc++.h> }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }

import std.compat;
using namespace std::contracts::controls;

int f (int x) pre<enforced> (x > 0) post<enforced> (r : r > 0)
{
  contract_assert<enforced> (x > 1);
  return x;
}

struct S
{
  int m (int x) pre<enforced> (x > 0) { return x; }
};

constexpr auto &t = std::contracts::controls::enforced;
