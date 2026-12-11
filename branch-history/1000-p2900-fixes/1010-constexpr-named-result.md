---
id: 1010-constexpr-named-result
subject: 'c++: contracts: P2900: bind a postcondition result name during constant evaluation'
depends: []
regenerates: []
fixes: []
---

## Rationale

A postcondition with a result-name-introducer, `post (r : p (r))`, does not
name a function parameter: `r` is a synthetic variable the front end builds
for the predicate.  Upstream's fix for PR c++/129232 (`94416a2b6eb`) makes
such a postcondition constant-evaluable by substituting at emission time:
`apply_postconditions` replaces `r` with `DECL_RESULT` in each copied
postcondition as it emits it, and clears `POSTCONDITION_IDENTIFIER`.  This
commit replaces that substitution with binding in the constant evaluator,
and drops the `remap_retval` call from `apply_postconditions`; a check still
has the result name replaced where it is built (`build_contract_check`), as
upstream already did there.

Why bind instead of substitute: what the result name denotes is decided
where the check is built, not where the postcondition is emitted.
`1130-result-binding-one-object` points it at an addressable stand-in for
the returned object when `DECL_RESULT` cannot be one, and does so in
`remap_retval` at check-build time, so the emitted postcondition must still
carry the result name.  The constant evaluator, meanwhile, binds parameters
by walking the call's argument list, so without the substitution nothing
would bind `r`, and every result-referencing postcondition would be "not a
constant expression" -- including in upstream's own test,
`constexpr-post-result.C`, which keeps passing across this commit.

The fix is three pieces of one mechanism.  `constexpr_call` gains a
`result_decl` field holding the remapped `RESULT_DECL` of the body copy this
call is evaluating; `cxx_eval_call_expression` sets it where it already has
that decl to hand; and `cxx_eval_constant_expression`, on reaching a
`POSTCONDITION_STMT`, binds the postcondition's own result variable to that
`RESULT_DECL` before evaluating the predicate.

What the binding holds depends on the type, following the rule
`cxx_bind_parameters_in_call` already uses for a real parameter: for a type
that must live in memory the map holds the object, and for any other type it
holds the value.  The `PARM_DECL` case of `cxx_eval_constant_expression`
depends on that distinction -- a glvalue use of an addressable-typed parm
returns the mapped entry unchanged, a prvalue use evaluates it -- so binding
the value for an addressable type would leave the result name denoting a
`CONSTRUCTOR` with no storage.  Reading a member through such a binding works,
but every member function call passes `this`, so any call in the predicate
would reach the `ADDR_EXPR` case with a `CONSTRUCTOR` operand and trip its
`gcc_checking_assert`.

A reviewer should check that the binding happens on the postcondition
statement and not earlier -- the return value does not exist until the body
has run -- and that `POSTCONDITION_IDENTIFIER` is tested for being a `DECL`
before it is used as a key, since a postcondition without an introducer
carries no identifier at all.

## Compile gap

Every field this commit adds it also initialises and reads.  The one
scaffold is the removal itself: the inline emission in `apply_postconditions`
is still `1000-p2900-fixes`' scaffold of upstream's loop at this point, so
this commit's change to it, dropping the `remap_retval` call, is the scaffold
`no-emission-time-result-remap` on top of that one.  Its owner is
`1130-result-binding-one-object`, whose rewritten inline emission replaces
the loop and drops both.

## Scaffolds
- no-emission-time-result-remap : owner 1130-result-binding-one-object

## Contents

- gcc/cp/constexpr.cc : /The \(remapped\) RESULT_DECL of this call's body copy/, /Make the call's result decl reachable/, /A named-result postcondition refers to a synthetic result variable/
- gcc/testsuite/g++.dg/contracts/cpp26/contract-postcondition-constexpr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-constexpr-named-result-address.C : *
