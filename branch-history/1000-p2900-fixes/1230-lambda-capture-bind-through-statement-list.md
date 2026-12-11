---
id: 1230-lambda-capture-bind-through-statement-list
subject: "c++: contracts: P2900: test a precondition naming a lambda's capture"
depends: []
regenerates: []
fixes: []
---

## Rationale

A regression test for a precondition on a lambda that names one of the
lambda's own captures, which ICEd in `gimplify_var_or_parm_decl` (PR
c++/126038, the shape of GCC-16 that needs no template).  The capture
proxies are declared in the `BIND_EXPR` of the lambda's body, which can
arrive wrapped in a `STATEMENT_LIST` holding nothing else;
`maybe_apply_function_contracts` hoists that bind around the contracts only
when it finds it, and once matched only a bare `BIND_EXPR`, emitting the
precondition ahead of the bind that declares the proxies.  Upstream's
`maybe_apply_function_contracts` now pops the body's statement list, which
unwraps it.  `pr126038.C` runs a precondition naming a by-reference, a
by-copy and an init-capture.

The template shape of GCC-16 is `4640-contract-substitution-plumbing`'s.

## Compile gap

None.  The test uses only P2900 contracts.

## Contents

- gcc/testsuite/g++.dg/contracts/cpp26/pr126038.C : *
