// A declaration with the replaceable violation handler's parameter list
// but a return type other than void is diagnosed: it declares the
// replaceable function ([dcl.fct.def.replace]) and does not match it.
// An overload with another parameter list is a different function
// (violation-handler-signature-wording.C; notadragon_wg21 DECISIONS.md
// E239).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }

#include <contracts>

int handle_contract_violation (const std::contracts::contract_violation &); // { dg-error "'::handle_contract_violation' must return 'void'" }
