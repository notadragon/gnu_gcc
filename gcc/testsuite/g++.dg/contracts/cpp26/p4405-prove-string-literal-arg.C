// D4405: proving a pointer not null where the pointer is a string literal
// passed by the caller.  A contract_assert is evaluated in the function that
// contains it, so its analysis evaluation proves the predicate there alone:
// for a parameter, whatever the callers pass -- a string literal through a
// local pointer, at -O2 with debug information -- it cannot be proven, even
// for an internal function whose only caller passes one.  A precondition's
// analysis evaluation is made at each call, in the caller, where the
// literal's address is known not to be null, so it is proven: by folding for
// the literal itself, and through the local pointer by the proof shadow
// (p4405-prove-string-literal-arg-fold.C: not at proof level 0).
//
// The always_prove assertions are lowered to outlined assumptions taking
// the parameter; inlined into g, their argument is the literal's address,
// whose base is a STRING_CST, not a decl, which ICEd a checking compiler in
// execute_update_addresses_taken (PR tree-optimization/127693; upstream's
// gcc.dg/pr127693.c has a form without contracts).
//
// Mirror: clang/test/Contracts/p4405-prove-string-literal-arg.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3400 -fcontracts-p4405 -O2 -g" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

using namespace std::contracts::controls;

void
f_str2 (const char *str)
{
  contract_assert<always_prove> (str != nullptr);	// { dg-error "contract assertion cannot be proven" }
  // { dg-message "the predicate of the contract assertion" "" { target *-*-* } .-1 }
  __builtin_printf ("%s\n", str);
}

void
f_str1 (const char *str)
{
  f_str2 (str);
}

static void
s_str (const char *str)
{
  contract_assert<always_prove> (str != nullptr);	// { dg-error "contract assertion cannot be proven" }
  // { dg-message "the predicate of the contract assertion" "" { target *-*-* } .-1 }
  __builtin_printf ("%s\n", str);
}

void
d_str (const char *str)
{
  contract_assert<always_diagnose> (str != nullptr);	// { dg-warning "contract assertion cannot be proven" }
  // { dg-message "the predicate of the contract assertion" "" { target *-*-* } .-1 }
  __builtin_printf ("%s\n", str);
}

void f_pre (const char *str) pre<always_prove> (str != nullptr);

void
g (int)
{
  const char *ptr = "message";
  f_str2 (ptr);
  s_str (ptr);
  d_str (ptr);
  f_pre (ptr);		// OK, proven
  f_pre ("literal");	// OK, proven
}
