// D4405's proof optimization level (DECISIONS.md E162-E168, E166, E206):
// D4405R0's Peter Bindels `expected` example
// (p4405-shadow-callee-premises-bindels.C) with observe in a -O0 build, at
// the default proof level, 2: the shadow is optimized at level 2 and calls
// level copies of the unoptimized callees, which it inlines, so both calls
// are proven as at -O2 (the call of value () through index ()'s premise
// copy, conditionally).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3400 -fcontracts-p4405 -O0" }
// { dg-additional-options "-fcontract-evaluation-semantic=observe -fdump-ipa-contract_shadow_clone" }

#include <contracts>
using namespace std::contracts::controls;

struct Expected {
  int d_value;
  int d_error;
  int d_index;

  int index () const post (r : r == 0 || r == 1) { return d_index; }
  bool is_error () const { return index () == 1; }
  int error () const pre<prove> (index () == 1) { return d_error; }
  int value () const pre<prove> (index () == 0) { return d_value; }
};

Expected get12thPrime ();
void use (int);

void g ()
{
  Expected p = get12thPrime ();
  if (p.is_error ())
    {
      use (p.error ());	// { dg-bogus "cannot be proven" }
    }
  else
    {
      use (p.value ());	// { dg-bogus "cannot be proven" }
    }
}

// { dg-final { scan-ipa-dump "Level copy .*index.*contract_level_" "contract_shadow_clone" } }
// { dg-final { scan-ipa-dump "Level copy .*value.*contract_level_" "contract_shadow_clone" } }
// { dg-final { contracts-same-diagnostics "-O2" "" } }
