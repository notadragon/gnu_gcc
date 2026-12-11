// A lambda in a precondition of a function and the first lambda of the
// same signature in its function-body have mangled names of their own
// (_ZZ1fiEc_NKUlvE_clEv and _ZZ1fiENKUlvE_clEv), so the translation unit
// assembles and links (GCC-1036, fixed; notadragon_wg21 DECISIONS.md
// E276 (b)).  contract-lambda-mangling.C checks the names.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

int f (int x) pre ([] { return true; } ())
{
  auto l = [] { return 2; };
  return l () + [] { return 3; } ();
}

int
main ()
{
  if (f (1) != 5)
    __builtin_abort ();
}
