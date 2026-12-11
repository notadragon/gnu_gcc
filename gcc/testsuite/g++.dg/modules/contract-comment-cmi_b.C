// Consumer for contract-comment-cmi_a.C: each violation's comment is the
// predicate text from the CMI.

// { dg-module-do run { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

import contract_comment_cmi;
#include <contracts>
#include <cstring>

int seen;
const char *const expected[] = { "x > 0", "x != 5", "r > 0" };

void handle_contract_violation (const std::contracts::contract_violation &v)
{
  if (seen > 2 || std::strcmp (v.comment (), expected[seen]) != 0)
    __builtin_abort ();
  ++seen;
}

int main ()
{
  f (0);
  f (5);
  g (-1);
  if (seen != 3)
    __builtin_abort ();
}
