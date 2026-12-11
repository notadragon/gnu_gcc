---
id: 1270-contract-only-capture-detection
subject: "c++: contracts: P2900: detect captures made only by contract assertions"
depends: []
regenerates: []
fixes: [gcc-495, gcc-503, gcc-670, gcc-910, gcc-1043]
---

## Rationale

[expr.prim.lambda.closure]/10: a local entity implicitly captured by a lambda
only because contract assertions name it makes the program ill-formed.  Three
shapes escaped the check or crashed it.

GCC-495.  A VLA's capture proxy rebuilds the array from the {pointer, bound}
capture struct, so its DECL_VALUE_EXPR is not the COMPONENT_REF of the capture
field that set_contract_capture_flag asserted it was; it crashed.  The
function now looks through that shape (and a *this capture's ADDR_EXPR) for
the member of the closure.  The same assertion was reached from valid code
with no contract at all, at C++26 where contracts are on by default: a VLA
captured by reference in a lambda in a function template, whose instantiation
clears the mark on the existing proxy (GCC-910, PR127911).

GCC-670.  Name lookup finds a VLA's capture proxy itself rather than the VLA,
so a use outside a contract assertion that follows the one inside it never
reached process_outer_var_ref, which is where such a use clears the mark, and
the capture was diagnosed although the lambda uses the VLA outside contract
assertions too; likewise from a lambda nested in that one.
finish_id_expression clears the mark on a use of a VLA's capture proxy
outside a predicate, unless a lambda in a contract predicate lies in between.

GCC-503.  An implicit capture of `this' in a contract was never flagged:
lambda_expr_this_capture now marks it as process_outer_var_ref marks a
variable, and clears the mark on a use outside a contract, which
set_contract_capture_flag (now exported, and accepting the capture field) makes
possible.  And a generic lambda whose contract-only capture was diagnosed
crashed when instantiated: the instantiation has no such capture, and a copy
of the pattern's proxy has no context to be a proxy in, so after an error the
substitution gives up on it instead.

A capture an enclosing lambda makes only so that a lambda in one of its
contract assertions can capture the entity in turn is a capture by that
assertion too (the standard's example f7).  add_default_capture marks it when
the next lambda inward has its introducer directly in a contract assertion's
scope (`LAMBDA_EXPR_IN_CONTRACT_ASSERTION_P`): that lambda is nested directly
in this one, so the assertion is this lambda's -- its precondition or
postcondition, or a contract_assert in its body -- also when this lambda is
itself in a predicate, as a lambda in a function contract specifier is
(GCC-1043), where every lambda nested in it is in a predicate.

## Compile gap

None.

## Contents

- gcc/cp/semantics.cc : #2, #3, #4, #5, #6, #10
- gcc/cp/cp-tree.h : /^extern void set_contract_capture_flag/
- gcc/cp/lambda.cc : #7, #8, #9
- gcc/testsuite/g++.dg/contracts/cpp26/contract-assert-vla-implicit-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/pr127911.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-contract-only-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-contract-only-capture-generic.C : *
