// Consumer for contract-lambda-hu_a.H: the declarations with a lambda in
// their preconditions are usable from the header unit.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts" }

import "contract-lambda-hu_a.H";

int use (int x) { return g (x) + f (x); }
