// A lambda in a contract assertion of an exported function that is not
// inline is not a TU-local entity: the contents of a function contract
// specifier are treated as inline whether or not the function is, so the
// closure has the function as its mangling scope and linkage, and f is not
// an exposure, as the same lambda in g's function-body is not (GCC-1034,
// fixed; notadragon_wg21 DECISIONS.md E255, E285).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts" }

export module contract_lambda;
// { dg-module-cmi contract_lambda }

export int f (int x) pre ([] (int y) { return y > 0; } (x)) { return x; }
export int g (int x) { return [] (int y) { return y; } (x); }
