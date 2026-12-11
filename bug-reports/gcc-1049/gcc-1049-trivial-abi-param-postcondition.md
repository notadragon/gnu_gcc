# GCC-1049: a `trivial_abi` parameter is destroyed before a postcondition reads it, and a lambda with one ICEs

**Status:** Open (upstream); open here (open-issues GCC-1049)
**Component:** c++ (contracts)
**Keywords (upstream's):** `c++-contracts`, `c++-lambda`,
`ice-on-valid-code`, `wrong-code`
**Upstream Link:** [PR129386](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=129386)
(filed 2026-12-08 by someone else, "when use_eh_spec_block is false";
correlated by the 2026-12-10 sweep)
**Affects:** measured 2026-12-10: stock trunk `17.0.0 20261210` (checking
build) and this branch (rebase of 2026-12-10) behave identically on both
reproducers.  The 2026-12-10 rebase took upstream's form of
`maybe_apply_function_contracts` (from `1f6089d6067`, PR127173), which is
the code path the PR names; whether the branch reproduced it before that
rebase was not measured.
**Verify cases:** `GCC-1049a` (compile), `GCC-1049b` (run, observe).
**Tests (this branch):** watch tests
`g++.dg/contracts/cpp26/open-bug-trivial-abi-param-postcondition.C` (run,
`dg-xfail-run-if`) and `open-bug-trivial-abi-param-lambda-pre.C`
(`dg-ice`).

## Reproducers

[`pr129386-run.C`](pr129386-run.C) -- a parameter of a `trivial_abi` class
is destroyed by the callee; the postcondition must read it first
([expr.call]: a postcondition is evaluated before the parameters are
destroyed).  It prints `violation` on both compilers: the destructor has
already run when `s.alive` is read.

[`pr129386-lambda.C`](pr129386-lambda.C) -- a lambda taking one by value
with a precondition naming it:

```
pr129386-lambda.C:10:39: internal compiler error: in gimplify_var_or_parm_decl, at gimplify.cc:3313
```

The non-trivial-ABI form of the first reproducer is correct on both
(`postcondition-byvalue-param-before-destruction.C` pins it here): the
caller destroys such a parameter, after the call.
