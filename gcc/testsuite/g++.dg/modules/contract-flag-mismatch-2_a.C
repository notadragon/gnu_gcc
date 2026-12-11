// A CMI built with contracts disabled is rejected by an importer that has
// them enabled (notadragon_wg21 DECISIONS.md E241); see
// contract-flag-mismatch-1_a.C for the other direction.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fno-contracts" }

export module contract_off;
// { dg-module-cmi contract_off }

export int g (int x) { return x; }
