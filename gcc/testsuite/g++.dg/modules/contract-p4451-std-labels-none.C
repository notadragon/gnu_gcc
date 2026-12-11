// "import std;" exports P3400's std::contracts::controls only when the std
// module is built with -fcontracts-p3400 (std-module-contract-labels.C),
// and nothing of it with contracts alone and P4451 turned off (C++26
// enables it): no controls namespace.  As <contracts> does
// (p4451-diag-no-flag.C).
//
// Mirror: clang/test/Contracts/libcxx-labels-gating.cpp in the
// llvm_llvm-project fork.

// { dg-additional-options "-fmodules --compile-std-module -fcontracts -fno-contracts-p4451" }
// { dg-do compile { target c++26 } }
// { dg-module-cmi std }
// { dg-module-cmi std.compat }
// { dg-module-cmi <bits/stdc++.h> }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }

import std;

auto e = std::contracts::controls::empty_label;	// { dg-error "controls" }
void f (int x) pre<enforced> (x > 0);	// { dg-error "requires .-fcontracts-p4451." }
