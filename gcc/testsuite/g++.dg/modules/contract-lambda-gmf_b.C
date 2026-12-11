// The second module unit of contract-lambda-gmf_a.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts" }
// { dg-module-cmi olg_b }

module;
#include "contract-lambda-gmf.h"
export module olg_b;
export using ::olg_f;
