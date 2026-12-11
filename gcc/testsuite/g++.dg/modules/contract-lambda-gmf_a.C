// One header, whose inline function has a lambda in its precondition, in
// the global module fragments of two module units that export the function
// (_a, _b), and an importer of both (_c).  The closure is not TU-local --
// the contents of a function contract specifier are treated as inline -- so
// both units write their CMIs and the importer sees one olg_f (GCC-1034,
// fixed; notadragon_wg21 DECISIONS.md E255, E253, E285).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts" }
// { dg-module-cmi olg_a }

module;
#include "contract-lambda-gmf.h"
export module olg_a;
export using ::olg_f;
