---
id: 3610-constexpr-contract-evaluation
subject: 'c++: contracts: P3099: report every constant-evaluation violation, not just the first'
depends:
  - 1020-constexpr-side-effect
  - 2400-p3595
  - 3600-p3099
regenerates: []
fixes: [gcc-1006, gcc-1011, gcc-1012, gcc-1014]
---

## Rationale

Upstream diagnoses a failed or not-constant contract while a non-quiet
constant evaluation reaches it, in its call's context, and stops at a
terminating one; a quiet evaluation records one representative failure
(`constexpr_global_ctx::contract_statement`), skips the contracts after a
terminating one, and, when it is otherwise constant, is repeated by
`cxx_eval_outermost_constant_expr` non-quietly -- and so as manifestly
constant-evaluated -- to produce those diagnostics.  Three things about that
are wrong for a program:

* A non-quiet evaluation that later turns out not to be constant has already
  reported its contracts.  When the rest of an initializer is not constant
  the variable is initialized at run time and its predicates are evaluated
  there, so nothing recorded may be reported (`constexpr int k = f (g);`
  reports a false precondition of `f` before `g` makes it non-constant).
* Only the first terminating violation is reported, and once an observed
  violation is recorded every later contract the evaluation reaches reports
  it again.
* The repeat turns a speculative fold of a constexpr call, which is not
  manifestly constant-evaluated, into a manifestly constant-evaluated
  evaluation: a violation there is diagnosed, as an error under a
  terminating semantic, and a valid program that terminates at run time is
  rejected (GCC-1012).

This commit keeps upstream's mechanism -- diagnose each violation where it is
evaluated, with its `cx_call_context`, in a repeated evaluation -- and
changes when it runs.  The first evaluation only records, quiet or not.
Only if it completes as a constant, and only if it is manifestly
constant-evaluated, is it repeated, quietly, with
`constexpr_global_ctx::contract_diagnose` set (handed to the repeated call
through `contract_diagnose_next`); a non-manifestly-constant evaluation with
a recorded violation is simply not constant, and the predicates are evaluated
at run time.  The repeat goes on past a terminating violation, so every
violation is reported, each with its own constexpr semantic's severity, and
the result is `error_mark_node` if any was terminating.  Because it is
quiet, nothing but the contract violations are diagnosed twice; the contract
diagnostics do not depend on quietness, since a predicate's own nested
contracts, a builtin's arguments and the like are evaluated quietly but for
real.  With every predicate evaluated under a `predicate_rollback`
(`1020-constexpr-side-effect`), the repeat computes exactly what the first
evaluation did.

`record_contract_violation` keeps the representative, preferring a
terminating one, so a later observed violation in the repeat cannot mask
it.  `check_for_failed_contracts` diagnoses one violation, at the
predicate's location: upstream's explanation follows (for a not-constant
predicate under a terminating semantic, the predicate evaluated again
non-quietly; for a false one, `diagnose_failing_condition`), with that
evaluation under a `predicate_rollback` too.  It reports an assertion once
per evaluation, and at most eight per evaluation with an "and N more"
summary; and since one construct can be constant-evaluated, and
diagnosed, more than once, a violation already reported for the same
assertion in the same construct is not reported again.  The message text is factored out as
`emit_contract_violation_diagnostic`.  A `constexpr_dtor` evaluation
restores `DECL_INITIALIZED_BY_CONSTANT_EXPRESSION_P` before it repeats, as
the repeated evaluation expects to find it.

Reporting only a completed evaluation matters for constant initialization:
whether a variable is constant-initialized is decided by a notional
evaluation of its initializer, and when the rest of that initializer is not
constant either the variable is initialized at run time and its predicates
are evaluated there (`precondition-const-local-init.C`,
`constexpr-contract-every-violation.C`).

Upstream's `basic.contract.eval.p17-SMF2.C`, `-SMF-pre.C`, `-SMF-post.C`
and `callerside-checks/ctor.C` expected the GCC-1012 diagnostic under
`target implicit_constexpr`: `X x(-42);` in `main` initializes an
automatic variable, which is not manifestly constant-evaluated even when
`-fimplicit-constexpr` makes the constructor constexpr.  They now expect
no diagnostic (`dg-bogus`), and an `-implicit-constexpr.C` variant of each
runs it with that option.

Two evaluations decide something about an expression without making it
manifestly constant-evaluated, though they evaluate it as if it were (so
`std::is_constant_evaluated ()' is true in them): `check_narrowing''s, of
a braced initializer's element, to find whether it is a constant, and
`set_up_extended_ref_temp''s, of a lifetime-extended temporary's
initializer, to find whether the temporary can be initialized statically.
A contract violation in either was diagnosed as if in a manifestly
constant-evaluated context -- `std::initializer_list<int> l{r.peek (0)};'
in a function, `r.peek''s precondition not constant, was rejected twice
(GCC-1011), and `long x{r.peek (0)};' once.  A `contract_trial_sentinel'
marks such an evaluation as a trial, for `cxx_eval_outermost_constant_expr'
alone, not the evaluations it begins.  The temporary's evaluation is a
`contract_trial::non_constant' trial unless, as in `store_init_value', the
extending declaration is potentially-constant or the temporary is static: a
violation makes it not constant, and the temporary is initialized at run
time, where its predicates are evaluated.  The narrowing check needs the
source's value only for a conversion that can narrow
(`narrowing_possible_p'); for any other its evaluation is a
`contract_trial::quiet' trial, which diagnoses nothing, since a construct
that is manifestly constant-evaluated is evaluated, and diagnosed, on its
own (`init-list-backing-array-contract*.C').  For a conversion that can
narrow, a contract never makes the source non-constant: the evaluation is a
`contract_trial::constant' trial, which diagnoses the violation as a manifestly
constant-evaluated evaluation does -- an error under a terminating semantic,
a warning under observe, as for an array bound -- and yields the value
reached, which decides whether the conversion narrows (`char x{r.peek (0)};'
in a function is a contract error; a value that does not fit is a narrowing
error as well).  Where the construct is manifestly constant-evaluated too
(`constexpr char x{c.peek (5)};', a template argument, a `const' or `static'
local), its own evaluation reaches the same call from a different outermost
expression, so the violations a constant trial reports are also keyed by the
location of the outermost call they were found in, and that evaluation does
not report them again (`braced-init-narrowing-contract*.C').
An array bound is a constant trial too: a contract never makes it
non-constant, so the array is not a VLA and the bound is the value reached.

In the immediate context of a substitution of template arguments -- a
narrowing check that does not complain, an array bound, a template argument,
a default template argument, an atomic constraint, a partial specialization
being matched -- a contract violation is reported like any other and the
substitution succeeds: an evaluation there with a terminating violation yields
its value, as a constant trial does, so the semantic never changes which
candidate overload resolution chooses, and a candidate that substitution
keeps but overload resolution does not choose is reported too
(`sfinae-contract-report*.C').  GCC substitutes one signature more than
once -- explicitly specified arguments, deduction, the final substitution,
the instantiation of the definition, each further call -- so a violation found
in a substitution or an instantiation is keyed by the template substituted
into and its full arguments in place of the function; partly deduced
arguments match the whole where they have an argument.  One substitution
can also convert a template argument twice (for the function type and for
a parameter's declaration), each time from a fresh copy whose outermost
conversion has no location of its own, so there, as for a constant trial,
the violation is keyed by the outermost call too.  Printing a
template's bindings in a diagnostic substitutes again, so nothing is
reported while another diagnostic is being emitted
(`sfinae-narrowing-contract-reentry*.C').

A predicate that exits via an exception is a contract violation too
([basic.contract.eval]).  The evaluation leaves no value and the exception
in its jump target; neither was looked at, so the null value reached
`integer_zerop' and the compiler crashed, and a throwing call left its
exception object allocated, to be reported as storage never deallocated.
The case now ends the exception while the rollback still holds its value --
`discard_contract_predicate_exception' frees every heap object the
predicate left live and drops the exception from the uncaught count -- and
records the violation, diagnosed with the exception's type and, for a class
derived from `std::exception', its `what ()' string, in the form an uncaught
exception's is.  A predicate that yields no value otherwise is not a
constant expression.

Three commits meet here, in hunks with no unchanged line between them:

* `1020-constexpr-side-effect' -- the evaluation of the predicate under a
  `predicate_rollback'; this commit adds the exception handling around it.

* `2400-p3595' -- the contract's constexpr semantic is a separate, lazily
  populated slot, so the skip test becomes
  `contract_constexpr_terminating_p' / `contract_constexpr_ignored_p' over
  that slot, and `ensure_evaluation_semantic (..., in_ce=true)' has to
  populate it first.  `contract_terminating_p', which reads the run-time
  semantic, is what the base code tested; with that test gone it and its
  siblings `contract_ignored_p' and `contract_evaluated_p' have no caller
  left, so this commit deletes them from `contracts.h'.

* `3600-p3099' -- the diagnostic prints the user-supplied message when the
  contract carries one.

Placed after P3099, the last of them.

## Compile gap

None: the constexpr semantic accessors and `CONTRACT_MESSAGE' are all
introduced by the dependencies.  Before this commit upstream's diagnosing
during evaluation is still in place and self-consistent.

## Contents

- gcc/cp/constexpr.cc : @check_for_failed_contracts, @mark_non_constant, @contract_report_key, /^static GTY\(\(\)\) vec<tree, va_gc> \*contract_report_substitutions;$/, /^contract_in_substitution_p \(\)$/, @copy_contract_substitution_args, @contract_substitution_args_match, @contract_report_substitution, /^static bool check_for_failed_contracts \(const constexpr_ctx \*ctx, tree stmt,$/, /At most this many contract violations are reported individually for one/, /representative violation: a terminating \(enforce\) one/, /True in the evaluation cxx_eval_outermost_constant_expr repeats to/, /void record_contract_violation \(tree t, bool non_const\)$/, /global_ctx\.contract_outer_loc = cp_expr_loc_or_input_loc \(t\);/, /Populate the constexpr semantic slot lazily/, /^\t\t&& \(contract_constexpr_terminating_p$/, /record_contract_violation \(t, /, /^discard_contract_predicate_exception \(const constexpr_ctx \*ctx, tree exc,$/, /^\ttree exc_report = NULL_TREE;$/, /^\t    unsigned heap_start = ctx->global->heap_vars\.length \(\);$/, /^\t    \/\* Exited via an exception: end it before the rollback, while the$/, /^\t\/\* Not a constant, exited via an exception, or check failed\.  \*\/$/, /^\t  \/\* And for a terminating semantic, stop evaluating\.  \*\/$/, /^  bool contract_diagnose = contract_diagnose_next;$/, /If allow_non_constant, we delay diagnosing contracts until we know/, /We delay diagnosing contracts until we know that the expression is/, /\* MCE, terminating: diagnose in repeated eval, return error_mark_node/, /The repeated evaluation goes on past a terminating violation, so that/, /error if needed\.  Outside a substitution we return error_mark_node,/, /^  if \(!non_constant_p && global_ctx\.contract_statement\)$/, /^      bool term$/, /^\t  contract_diagnose_next = true;$/
- gcc/testsuite/g++.dg/contracts/cpp26/precondition-const-local-init.C : *
- gcc/cp/contracts.h : /^contract_terminating_p \(const_tree contract\)$/
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-contract-every-violation.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-notional-*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-constexpr-throwing-predicate*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p17-SMF-post.C : /target implicit_constexpr/
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p17-SMF-pre.C : /target implicit_constexpr/
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p17-SMF2.C : /target implicit_constexpr/
- gcc/testsuite/g++.dg/contracts/cpp26/callerside-checks/ctor.C : /target implicit_constexpr/, /^    \/\/ x in main is an automatic variable, so its initialization is not$/
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p17-SMF*-implicit-constexpr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/callerside-checks/ctor-implicit-constexpr.C : *
- gcc/cp/call.cc : /contract_trial/
- gcc/cp/cp-tree.h : /contract_trial/
- gcc/cp/typeck2.cc : /contract_trial/, /narrowing_possible_p/
- gcc/cp/decl.cc : /contract_trial/
- gcc/testsuite/g++.dg/contracts/cpp26/init-list-backing-array-contract*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/braced-init-narrowing-contract*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/sfinae-narrowing-contract-reentry*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/sfinae-contract-report*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/non-mce-false-precondition*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-contract-manifest-codegen*.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-contract-aggregate-member-read-*.C : *
