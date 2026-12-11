---
id: 1360-contract-only-capture-after-pruning
subject: "c++: contracts: P2900: check contract-only captures once a lambda is complete"
depends: []
regenerates: []
fixes: [gcc-14, gcc-648]
---

## Rationale

[expr.prim.lambda.closure]/10 makes it ill-formed for a lambda to capture an
entity implicitly only because contract assertions of the lambda odr-use it.
The check ran at the end of `cp_parser_lambda_body', which missed a
parameter pack: a pack is captured only when its elements are known, at
instantiation, which the parser's check never sees, so a pack named only in
a contract assertion was captured silently (GCC-648).

The check is now `check_contract_only_captures', called from
`finish_lambda_function', which the instantiation of a lambda in a template
reaches too.  A capture diagnosed in the template has its flag cleared, so
the instantiation's copy is not reported again.  It runs before
`prune_lambda_captures': a constant variable named without odr-use is still
captured by a lambda with a capture-default ([expr.prim.lambda.capture]
captures an entity potentially referenced in a potentially-evaluated
expression, odr-use or not), so `[=] { contract_assert (n > 0); }' for a
`const int n' is diagnosed, and must be seen before the pruning folds that
capture away.  Without a capture-default nothing is captured implicitly.

The diagnostic itself moves with the check, unchanged.  It takes the note's
location from the variable actually captured, never from the capture's
initializer unless that is a declaration: the initializer reads through the
enclosing closure for a capture made two lambdas out, and is a
{pointer, bound} constructor for a VLA (GCC-14, PR c++/126041).

## Compile gap

None.

## Contents

- gcc/cp/lambda.cc : /Diagnose the captures of the current lambda that were made only by/, @check_contract_only_captures, /^    check_contract_only_captures \(current_lambda_expr \(\)\);$/
- gcc/cp/parser.cc : /Captures made only by contract assertions/
- gcc/testsuite/g++.dg/contracts/cpp26/contract-capture-note-location.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-contract-only-capture-pack.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-contract-only-capture-constant.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-contract-only-capture-constant-template.C : *
