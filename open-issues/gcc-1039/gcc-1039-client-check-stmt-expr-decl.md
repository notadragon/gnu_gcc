# GCC-1039: caller-side checking of a variable declared in a statement expression in a lambda's own precondition ICEs

**Status:** Open, this branch (stock GCC not measured).
**Kind:** deferred (2026-12-08, M2-GCC-f), under the user's standing rule
of 2026-10-06: statement expressions are a GNU extension, fixed only if
the fix is trivial.  See "Why" for why this one is not.
**Affects:** measured 2026-12-07 at `527aa4c2a76` (M2-GCC-e).
**Watch test:** `g++.dg/contracts/cpp26/open-bug-stmt-expr-local-lambda-pre-client.C`.
**Narrowed:** 2026-12-08 (M2-GCC-g).  The static case below (the second
reproducer) compiles since GCC-1041's fix: the lambda's operator() and its
caller-side wrapper shared a temporary of the predicate, not the static.
It is tested by `contract-local-static-linkage-client.C`.

## Reproducers

    inline int g (int x)
    {
      auto l = [] (int y) pre (({ int n = y; n > 0; })) { return y; };
      return l (x);
    }
    int use (int a) { return g (a); }

    $ g++ -std=c++26 -fcontracts -fcontract-evaluation-semantic=observe \
        -fcontracts-client-check=all -c t.cpp
    internal compiler error: in expand_expr_real_1, at expr.cc:11839

    extern int flag;
    int nf (int x)
      pre ([] (int y)
             pre (({ static int n = flag; ++n > 0; }))
           { return y > 0; } (x));
    int use () { return nf (1); }

    $ g++ ... -fcontracts-client-check=all -c t.cpp
    internal compiler error: in gimple_add_tmp_var, at gimplify.cc:845
    (until GCC-1041's fix, 2026-12-08; compiles since)

Without `-fcontracts-client-check` both compile.  A static in the same
place in a lambda that is not called in another function's precondition
compiles with caller-side checking, as does a static in a statement
expression in the body of a lambda in a precondition.

## Why (as far as measured)

The local case, as read (not traced): the caller-side wrapper's
contracts are copied by `copy_and_remap_contracts`, which calls
`remap_contract` with `duplicate_p` true, so `retain_decl` keeps every
variable the predicate declares rather than copying it; and a variable
declared in a lambda's own specifier is declared while the enclosing
function is current, so `copy_tree_body_r` would not take it for one of
the lambda's locals to remap in any case.  The same declaration then
appears in the lambda's operator() and in the wrapper.  A fix gives the
predicate's automatic variables declarations of the wrapper's own when
copying into a wrapper -- a change to that copy, not a one-line one.
Statement expressions are a GNU extension (compare GCC-660, deferred).

The static case was GCC-1041: the lambda's operator() checks its own
precondition and its caller-side wrapper checks a copy, and the two
copies shared a temporary of the predicate.  Since that fix, that a
static in a contract specifier is one object in every translation unit
that checks it (DECISIONS.md E295 (a)) is measured through its vague
linkage under caller-side checking too
(`contract-local-static-linkage-client.C`), though not by a
multi-translation-unit run.
