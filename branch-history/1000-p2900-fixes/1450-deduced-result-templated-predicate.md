---
id: 1450-deduced-result-templated-predicate
subject: 'c++: contracts: P2900: parse a deduced-return postcondition as a template'
depends: []
regenerates: []
fixes: []
---

## Rationale

The predicate of a postcondition whose result name has a placeholder type
-- the function's return type is deduced -- is parsed with
`processing_template_decl` raised and substituted by
`rebuild_postconditions` once the return type is known.  Outside any other
template there was no template parameter list for that dependence to
belong to, so `cp_parser_lambda_expression` parsed a lambda in the
predicate as an ordinary, complete lambda, against a result type nobody
knew yet: a capture of the result name was rejected ("'r' has incomplete
type", "capture by copy of incomplete type 'auto'"), and a generic
lambda's own template parameter, at the placeholder's level, crashed the
substitution.

Such a predicate now gets a template parameter list of its own whose only
parameter is the placeholder (`cp_parser_begin_deduced_result_predicate`,
`cp_parser_end_deduced_result_predicate`, marked on the result with
`POSTCONDITION_RESULT_TEMPLATED_P`), as an expansion statement outside a
template gets an empty one.  A lambda in it is a templated entity, as in a
function template, and `rebuild_postconditions` instantiates it by
substituting the placeholder's deduced type
(`deduced_result_template_args`) through `tsubst_lambda_expr`.  The
instantiated closure keeps the mangling scope and discriminators the
pattern was given when it was parsed (`deduced_result_rebuild_args`), so
no closure's mangled name changes.  A local of a statement expression in
such a predicate stays dependent while it is parsed
(`deduced_result_template_parms_p` in `decl_dependent_p`).

The tests cover reference, copy and init-captures of the result name, a
placeholder under declarators and `decltype(auto)`, members, lambdas with a
deduced return type, nested and generic lambdas, and the values seen at
run time.

## Compile gap

None.

## Contents

- gcc/cp/contracts.cc : #146, #149:0, #151:2
- gcc/cp/contracts.h : #7:0
- gcc/cp/decl2.cc : #4
- gcc/cp/parser.cc : #68, #74, #80, #111, #115
- gcc/cp/pt.cc : #40:1, #42, #44:0, #45
- gcc/testsuite/g++.dg/contracts/cpp26/post-deduced-result-lambda-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/post-deduced-result-generic-lambda.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/post-deduced-result-lambda-run.C : *
