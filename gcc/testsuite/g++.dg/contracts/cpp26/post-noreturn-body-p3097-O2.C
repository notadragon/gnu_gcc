// post-noreturn-body-p3097.C at -O2.
//
// Mirror: clang/test/Contracts/post-noreturn-body.cpp in the
// llvm_llvm-project fork, and codegen/post_noreturn_body in the
// edgcpp_compiler fork.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3097 -fcontract-evaluation-semantic=enforce -O2" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }
// The included flow_off has no return statement.
// { dg-prune-output "no return statement" }

#include "post-noreturn-body-p3097.C"
