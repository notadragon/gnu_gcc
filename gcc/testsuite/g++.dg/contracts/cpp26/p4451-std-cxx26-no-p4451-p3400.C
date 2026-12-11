// C++26 enables -fcontracts-p4451, and an explicit -fno-contracts-p4451
// turns it off under the usual option rule: with -fcontracts-p3400, which
// subsumes P4451, that is still an error.
// { dg-do compile }
// { dg-options "-std=c++26 -fno-contracts-p4451 -fcontracts-p3400" }
// { dg-error ".-fno-contracts-p4451. cannot be combined with .-fcontracts-p3400., which subsumes P4451" "" { target *-*-* } 0 }

int i;
