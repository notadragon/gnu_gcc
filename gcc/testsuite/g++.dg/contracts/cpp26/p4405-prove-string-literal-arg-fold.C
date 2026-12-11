// p4405-prove-string-literal-arg.C at proof level 0: only folding proves,
// so the precondition is still proven for the literal itself, but not
// through the local pointer, which only the proof shadow sees through.  The
// errors are found by folding, before the code is optimized, so unlike
// p4405-prove-string-literal-arg.C this does not reach PR127693's inlining.
//
// Mirror: clang/test/Contracts/p4405-prove-string-literal-arg.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3400 -fcontracts-p4405 -O2 -g -fcontracts-prove-optimize=0" }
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

void f_pre (const char *str) pre<always_prove> (str != nullptr);	// { dg-message "the predicate of the contract assertion" }

void
g (int)
{
  const char *ptr = "message";
  f_str2 (ptr);
  s_str (ptr);
  d_str (ptr);
  f_pre (ptr);		// { dg-error "contract assertion cannot be proven" }
  f_pre ("literal");	// OK, proven
}
