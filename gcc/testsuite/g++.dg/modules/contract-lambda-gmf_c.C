// Importer of contract-lambda-gmf_a.C and _b.C: both export the same
// header's olg_f, one function with one precondition.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts" }

import olg_a;
import olg_b;

int u = olg_f (1);
