// P4451, D4405: a terminating contract assertion allows prove, as P3400's
// controls::enforced does: with the analysis evaluations configured prove
// its precondition must be proven at each call, and it is still enforced at
// run time.  p4405-paper-analysis-terminating.C under -fcontracts-p3400 and -fcontracts-p4451 (the P3400 label).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts-p3400 -fcontracts-p4451 -fcontracts-p4405 -O2" }
// { dg-additional-options "-fcontract-evaluation-semantic=ignore -fcontract-analysis-semantic=prove" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

using namespace std::contracts::controls;

int table[101];

int lookup (int p)
  pre<enforced> (p >= 0 && p <= 100)	// { dg-message "the predicate of the contract assertion" }
{
  return table[p];
}

int lookup_clamped (int v)
{
  if (v < 0)
    v = 0;
  if (v > 100)
    v = 100;
  return lookup (v);  // OK, proven	{ dg-bogus "cannot be proven" }
}

int lookup_raw (int v)
{
  return lookup (v);  // Error if proven, otherwise enforced	{ dg-error "contract assertion cannot be proven" }
}
