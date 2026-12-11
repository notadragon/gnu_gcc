// The replaceable contract-violation handler's parameter is exactly "lvalue
// reference to const std::contracts::contract_violation"
// ([basic.contract.handler]).  A function of that name taking a reference to
// const volatile has another parameter-type-list, so it is an overload, not
// a declaration of the handler, and is valid (notadragon_wg21 DECISIONS.md
// E239, GCC-1029).
//
// Mirror: clang/test/Contracts/violation-handler-cv-param.cpp.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }
#include <contracts>
void handle_contract_violation (const volatile std::contracts::contract_violation&) {}
