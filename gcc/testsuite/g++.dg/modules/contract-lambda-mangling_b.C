// Importer of contract-lambda-mangling_a.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts -fcontract-evaluation-semantic=observe" }

import clm;

int g () { return f (2); }

// { dg-final { scan-assembler "_ZZW3clm1fiEc_NKUliE_clEi:" } }
