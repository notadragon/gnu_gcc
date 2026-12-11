// A lambda in the precondition of a function declaration that is not a
// definition, in a header unit, once segfaulted while the CMI was written
// (trees_out::decl_value, from depset::hash::find_dependencies; GCC-1024,
// fixed): the closure was keyed to a declaration the keyed-decl table had
// no entry for.  The header compiles and produces its CMI, and
// contract-lambda-hu_b.C imports it (notadragon_wg21 DECISIONS.md E233:
// never crash).
// { dg-additional-options "-fmodule-header -fcontracts" }
// { dg-do compile { target c++26 } }
// { dg-module-cmi {} }

int f (int x) pre ([x] { return x > 0; } ());
inline int g (int x) pre ([x] { return x > 0; } ()) { return x; }
