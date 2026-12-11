// The diagnostics for a declaration of ::handle_contract_violation that
// cannot replace the violation handler, worded with "must" like GCC's other
// signature diagnostics ("'::main' must return 'int'"; notadragon_wg21
// DECISIONS.md A10).  Overloads, so that each declaration is checked on its
// own.
//
// Only a declaration with the replaceable function's parameter list is a
// declaration of the replaceable function ([dcl.fct.def.replace]); a
// function of that name with any other parameter list is a different
// function, and the name is not reserved, so it is accepted
// (notadragon_wg21 DECISIONS.md E239).  GCC rejected the declarations
// with another parameter list (GCC-1029, fixed).
// violation-handler-wrong-return.C covers the replaceable parameter list
// with the wrong return type.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }

#include <contracts>

using std::contracts::contract_violation;

inline void handle_contract_violation (const contract_violation &) {} // { dg-error "'::handle_contract_violation' must not be declared 'inline'" }
void handle_contract_violation ();
void handle_contract_violation (const contract_violation &, int);
void handle_contract_violation (contract_violation &&);
void handle_contract_violation (contract_violation &);
void handle_contract_violation (const int &);
int handle_contract_violation (const contract_violation *);
extern "C" void handle_contract_violation (const volatile contract_violation &);
int handle_contract_violation (int);
void handle_contract_violation (double, int);
