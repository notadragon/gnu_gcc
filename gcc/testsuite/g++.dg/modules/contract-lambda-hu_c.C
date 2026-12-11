// A redeclaration of contract-lambda-hu_a.H's f that writes the lambda in
// its precondition again is a second lambda-expression, so the predicates
// are not equivalent, and with both declarations visible it is rejected as
// in one translation unit (notadragon_wg21 DECISIONS.md E228.4, E233).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts" }

import "contract-lambda-hu_a.H";

int f (int x) pre ([x] { return x > 0; } ());	// { dg-error "mismatched contract" }
