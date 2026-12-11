# GCC-1037: a local class in a deduced lambda's postcondition ICEs

**Status:** Open, this branch (stock GCC not measured).
**Kind:** deferred (2026-12-08, M2-GCC-f), under the user's standing rule
of 2026-10-06: statement expressions are a GNU extension, fixed only if
the fix is trivial.  See "Why" for why this one is not.
**Affects:** measured 2026-12-07 at `59cbdf3ea2b` (M2-GCC-e baseline probe).
**Watch test:** `g++.dg/contracts/cpp26/open-bug-stmt-expr-local-class-deduced-post.C`.

## Reproducer

    inline int f (int x)
    {
      auto l = [] (int y)
        post (r: __extension__ ({ struct S { int v; }; S{1}.v > r; }))
      { return y; };
      return l (x);
    }
    int use (int a) { return f (a); }

    $ g++ -std=c++26 -fcontracts -c t.cpp
    internal compiler error: in tsubst_function_decl, at cp/pt.cc:15775

A local class with a member function fails the same way, and a local
enumeration (`({ enum E { a, b }; b > r; })`) dies with a segmentation
fault.  With `-> int` on the lambda all of them compile, and a static local
variable in the same place compiles with a deduced return type too.

## Why (as far as measured)

While the return type is undeduced the postcondition is parsed as if in a
template, and `rebuild_postconditions` substitutes it again once the body's
return statement deduces the type.  The substitution reaches the local
class's implicit member functions, which have no `DECL_TEMPLATE_INFO`, and
`tsubst_function_decl` asserts.  No small fix: the rebuild would have to
substitute the local class as instantiating a function template does,
implicit member functions included, and statement expressions are a GNU
extension (compare GCC-660, deferred).
