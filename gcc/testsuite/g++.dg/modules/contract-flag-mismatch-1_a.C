// A CMI built with contracts enabled is rejected by an importer that has
// them disabled: contracts change the keywords and the AST, so the module
// is a different language dialect (notadragon_wg21 DECISIONS.md E241).
// contract-flag-mismatch-1_b.C imports it; contract-flag-mismatch-2_*.C is
// the other direction.  The evaluation semantic is not part of the dialect
// and may differ.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts" }

export module contract_on;
// { dg-module-cmi contract_on }

export int f (int x) pre (x > 0) { return x; }
