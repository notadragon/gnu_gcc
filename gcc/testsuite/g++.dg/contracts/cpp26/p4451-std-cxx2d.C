// P4451 is part of C++26: a later standard, -std=c++2d, enables -fcontracts-p4451 with no
// contracts option at all, so the feature-test macros take P4451R2's
// values and std::contracts::controls::enforced makes an assertion
// terminating.
// { dg-do compile }
// { dg-options "-std=c++2d -fcontract-evaluation-semantic=ignore" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

/* P3097, which C++29 enables, raises __cpp_contracts further.  */
#if __cpp_contracts < 202611L || __cpp_lib_contracts != 202611L
#error "P4451's values"
#endif
#if __gcc_contracts_p4451 != 202611L
#error "__gcc_contracts_p4451"
#endif

/* The label is usable, and makes the assertion terminating: the
   precondition is checked in constant evaluation though the configured
   semantic is ignore.  */
constexpr int f (int x) pre<std::contracts::controls::enforced> (x > 0) { return x; }	// { dg-error "contract predicate is false in constant expression" }
constexpr int g (int x) pre (x > 0) { return x; }

constexpr int a = f (1);
constexpr int b = f (-1);
constexpr int c = g (-1);
