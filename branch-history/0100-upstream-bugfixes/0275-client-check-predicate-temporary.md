---
id: 0275-client-check-predicate-temporary
subject: 'c++: contracts: a temporary in a predicate checked on both sides of a call'
depends: [0270-stmt-expr-local-lambda-contract]
regenerates: []
fixes: [gcc-1041]
---

## Rationale

GCC-1041.  With `-fcontracts-client-check`, a temporary of class type in
the precondition or postcondition of a function defined and called in the
translation unit ICEd in `gimple_add_tmp_var`: `T{x}.ok ()`, or the
closure object of any lambda called in the predicate.

Such a function checks its own contracts, and each call goes through a
caller-side wrapper that checks them again.  Both checks are emitted from
copies of the one predicate made by `copy_contracts_list`, and
`copy_tree_body_r` copies a `TARGET_EXPR` but keeps its slot, which is not
one of the function's automatic variables.  The two functions then held
`TARGET_EXPR`s for the same slot, and gimplifying the second met a
variable already declared.  A function only declared in the translation
unit has no body, so the wrapper's copy was the only one.  A lambda with a
precondition of its own, called in another precondition, is such a
function too: its operator() and that operator's wrapper are both
emitted.

`remap_predicate_temporaries` gives each `TARGET_EXPR` slot in a copy a
variable of its own, and replaces the slot's uses in that copy.  It runs
on the copies `copy_contracts_list` makes and on those `remap_contract`
makes for an outlined check function (`-fcontract-checks-outlined`), where
the function's and its wrapper's check functions shared the slot the same
way.  `remap_contract` now copies the predicate for an outlined check
function even when no parameter needs remapping, as for a function with
none.

## Compile gap

None.  Everything named is upstream's, including
`-fcontracts-client-check` and `-fcontract-checks-outlined`.

## Contents

- gcc/cp/contracts.cc : @remap_predicate_temporaries, #76:1, /^      remap_predicate_temporaries \(&CONTRACT_CONDITION \(c\)\);$/, /An outlined check function gets a copy of the predicate even/, #107:1
- gcc/testsuite/g++.dg/contracts/cpp26/client-check-predicate-temporary.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/client-check-predicate-temporary-quick.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/client-check-predicate-temporary-pre.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/client-check-predicate-temporary-run.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/client-check-predicate-temporary-outlined.C : *
