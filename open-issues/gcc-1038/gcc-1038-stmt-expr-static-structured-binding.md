# GCC-1038: a static structured binding in a contract's statement expression ICEs

**Status:** Open, this branch (stock GCC not measured).
**Kind:** deferred (2026-12-08, M2-GCC-f), under the user's standing rule
of 2026-10-06: statement expressions are a GNU extension, fixed only if
the fix is trivial.  See "Why" for why this one is not.
**Affects:** measured 2026-12-07 at `59cbdf3ea2b` (M2-GCC-e probe).
**Watch test:** `g++.dg/contracts/cpp26/open-bug-stmt-expr-static-structured-binding.C`.

## Reproducer

    struct P { int a, b; };
    inline int sb (int x)
    {
      auto l = [] (int y) -> int
        pre (({ static auto [u, v] = P{1, 2}; u + v > y; }))
      { return y; };
      return l (x);
    }
    int use (int a) { return sb (a); }

    $ g++ -std=c++26 -fcontracts -fcontract-evaluation-semantic=observe -c t.cpp
    internal compiler error: in gimple_add_tmp_var, at gimplify.cc:845

The same declaration in a statement expression in the lambda's body
compiles (the binding is `_ZZZ2sbiENKUliE_clEiEDC1u1vE`).

## Why (as far as measured)

Not located.  A static structured binding's hidden variable is a static;
something in the processing of a contract predicate seems to hand it, or
the temporary initializing it, to the gimplifier as a local temporary of
the function emitting the check.  Locating it needs a trace on a
checking build; statement expressions are a GNU extension (compare
GCC-660, deferred).
