---
id: 1900-p2900-expanded-test-coverage
subject: 'c++: contracts: P2900: expand the base-facility test coverage'
depends: []
regenerates: []
fixes: []
---

## Rationale

Twenty-two tests that demonstrate the base facility works, rather than
pinning any one bug fix.  They are the last commit of the band for a reason:
the band's milestone is "C++26 Contracts works with no known bugs that do not
require a new feature", and this is the commit that shows it.

Three kinds.

**Standard-wording citations.**  `basic.contract.eval.p14.C`,
`basic.contract.eval.p17-3.C`, `basic.contract.eval.p6.observe.C`,
`dcl.contract.res-auto-return-parm.C` and
`expr.prim.lambda.closure.p10.C` are named for the paragraph each one
exercises, so a reviewer can check the implementation against the wording
without reading the test first.

**Cross-product matrices.**  The seven `matrix-*` tests are generated from a
cross-product of the axes that interact: exception specifications, reader
contexts, and SFINAE, each in a compile, a codegen and an error variant.
They compile with plain `-fcontracts` and no paper flag, which is what makes
them base-facility tests and puts them in this band -- the paper-specific
variants of the same matrices (`matrix-sfinae-p4283*`,
`matrix-readers-p3097-codegen` and the rest) live with their papers.

**Declarator positions**, added 2026-09-16.
`contract-declarator-positions.C` covers a function declared through a
typedef or alias of a function type, which may carry contracts although
the declarator writes no parameter list; it is a watch test, xfailed until
such declarations are accepted (GCC-1026).
`this-in-out-of-line-member-contract.C` covers `this` named in the
predicate of an out-of-line member definition.  The second is here rather than beside a fix because GCC is
correct on it and the companion Clang fork is not; it exists so that
fixing Clang cannot be mirrored into a regression here.
`contract-assert-cxx98.C` pins `contract_assert` as a keyword under
`-fcontracts` in C++98, xfailed until it is one (GCC-1025).

**Mirrors of Clang edge cases** where GCC is already right, so that it
stays right: no `this` in a static member's contracts; a destructor's
postcondition after its virtual bases are destroyed; `[[gnu::musttail]]`
refused under a checked postcondition; an immediate invocation in a
template's precondition escalating the specialization; the contracts of a
union's out-of-line defaulted copy operations checked; a virtual call in a
base destructor's precondition or constructor's postcondition resolving to
the base; a lambda argument in a precondition the definition omits; a
coroutine ramp exiting by an exception; a lambda capturing a statement
expression's local in an assertion; attributes on `contract_assert` ignored
without reaching their statement handling; `this` named only in `sizeof`
not capturing it for an assertion; recovery from malformed predicates; a
lambda's own local in a deduced-return postcondition; `decltype ((r))` of
a captured result name; a by-value parameter read by a postcondition
before it is destroyed; the const-ness check on every redeclaration; and a
predicate's text carried through a CMI to an importer.  Further: a result
name in a template instantiated with a void return type is a hard error,
never a substitution failure; a by-copy capture in a contract assertion is
initialized from the const-ified name; a CMI built with contracts on is
refused by an importer with them off, and the reverse.
`consteval-in-template-precondition.C` is a watch test: an immediate
invocation in a precondition or postcondition must not escalate the
function, which it does (GCC-1031).

**Behaviour coverage** for corners the wording citations do not reach:
reentrancy of a violation handler, contracts under SFINAE, the timing of
predicate instantiation, a firing postcondition on a `void` function, an
assertion inside a `noexcept` function with outlined checks, a dependent
predicate that materializes a temporary, and a predicate that throws only
through the destructor a delete-expression invokes or through an initializer
list's array filler, and a fold over a class template's pack in the
precondition or postcondition of a member declared in the class and defined
outside it, and the contract assertions of a destructor evaluated in a
variable's constant destruction (a `constexpr` variable or a class-type
template argument is ill-formed under `enforce` and warned under `observe`;
any other object is destroyed at exit instead), and a postcondition on a
function whose body never returns -- an infinite loop or a throw, returning
`int` or `void`, a `[[noreturn]]` call returning a class in a register or
through a hidden return pointer, and a body flowing off the end -- at -O0
and -O2 (`post-noreturn-body*.C`).

Upstream's `contracts-friend1.C` becomes a run test: it carried `dg-output`
lines for the four violations it provokes but was compile-only, so they were
never checked.

Most of these have a counterpart in the companion Clang fork's test suite.
Holding the two implementations to the same behaviour is what makes each
side's gaps visible as tests the other side lacks.

## Compile gap

None.  It adds only tests, and every behaviour they exercise is established
by the base facility plus the fixes in `1010` through `1240`, all of which
precede it.

The matrix tests are the reason this commit is last in the band rather than
first: they exercise the facility as a whole, so running them before the
per-bug fixes would report those bugs as failures rather than as fixed.

## Contents

- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p14.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/post-noreturn-body.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/post-noreturn-body-O2.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p17-3.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p6.observe.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-declarator-positions.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-evaluation-order.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-dependent-predicate-temporary.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-reentrancy-basic.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dcl.contract.res-auto-return-parm.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/expr.prim.lambda.closure.p10.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-exceptspec-errors.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-exceptspec.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-readers-codegen.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-readers.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-sfinae-codegen-errors.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-sfinae-errors.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/matrix-sfinae.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/outline-checks/func-noexcept-assert.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/predicate-instantiation-timing.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/sfinae-contracts.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/this-in-out-of-line-member-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/void-postcondition-firing.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/predicate-throw-delete.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/predicate-throw-array-filler.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-cdtor-contracts.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-dtor-contracts-constant-destruction.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-dtor-contracts-constant-destruction-observe.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-observe-fold-drops-runtime-check.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-observe-nonconstant-predicate.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-post-reference-result.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-result-name-subobject.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constify-binding-ref-nttp.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constify-requires-expr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-assert-cxx98.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-ref-capture-constify.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/ctor-pre-member-in-lambda.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/ctor-pre-static-overload.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/default-outofline-adds-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/default-outofline-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dtor-redecl-contracts-not-compared.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/extension-spelling-without-contracts.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contracts-friend1.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-attributes-ignored-known.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/basic-contract-eval-example-enforce.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/basic-contract-eval-example-ignore.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-contract-only-capture-nested.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/local-class-in-predicate-lambda.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/nested-assert-in-stmt-expr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/observe-warning-unused-var-eval.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/pch-checked-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/post-odr-use-template-shapes.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/postcondition-outer-local.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/predicate-throw-not-detected.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/redecl-condition-folded.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/redecl-post-param-const.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/redecl-result-name-presence.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-binding-lambda-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-binding-lambda-ref-constify.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/generic-lambda-free-function-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-in-lambda.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-shadows-parameter.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/p3400-rethrow-bypass-weak-callee-2.cc : *
- gcc/testsuite/g++.dg/contracts/cpp26/self-name-in-own-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/stmt-expr-local-constified.C : *
- gcc/testsuite/g++.dg/modules/contract-inline-checked_a.C : *
- gcc/testsuite/g++.dg/modules/contract-inline-checked_b.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-copy-capture-constify.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/redecl-omit-contract-lambda.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-object-lifetime.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-postcondition-param-address.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-contract-only-capture-edges.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-declaration-entities-constexpr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-declaration-entities-errors.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-declaration-entities.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/postcondition-param-cv-member-definition.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/postcondition-typeid-polymorphic-param.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/postcondition-unnamed-param-redecl.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/postcondition-unnamed-param-definition.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/pre-without-parenthesis.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/predicate-exception-quick-enforce.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/qualified-friend-member-contract-mismatch.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-deduced-run.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-deduced.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-init-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-lambda-enclosing-scope.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/this-param-out-of-class-quick.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/this-param-out-of-class-run.C : *
- gcc/testsuite/g++.dg/pch/contract-constexpr.C : *
- gcc/testsuite/g++.dg/pch/contract-constexpr.Hs : *
- gcc/testsuite/g++.dg/pch/contract-runtime.C : *
- gcc/testsuite/g++.dg/pch/contract-runtime.Hs : *
- gcc/testsuite/g++.dg/contracts/cpp26/codegen-debug-info.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-classtemplate-pack-member-fold.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-classtemplate-pack-member-fold-constexpr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-repeated-location.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-repeated-location-constexpr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/static-member-no-this-in-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dtor-post-after-virtual-base.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/musttail-postcondition.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/consteval-in-template-precondition.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/defaulted-later-union-copy-contracts.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dtor-pre-virtual-call-own-overrider.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/redecl-omit-contract-lambda-argument.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/coroutine-ramp-exception-contracts.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/stmt-expr-local-lambda-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-assert-statement-attributes.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/lambda-sizeof-this-contract-only-capture.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-parse-recovery.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-deduced-lambda-local.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-lambda-capture-decltype.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/postcondition-byvalue-param-before-destruction.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/open-bug-trivial-abi-param-lambda-pre.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/open-bug-trivial-abi-param-postcondition.C : *
- gcc/testsuite/g++.dg/modules/contract-comment-cmi_a.C : *
- gcc/testsuite/g++.dg/modules/contract-comment-cmi_b.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-void-not-sfinae.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-capture-copy-from-const-name.C : *
- gcc/testsuite/g++.dg/modules/contract-flag-mismatch-1_a.C : *
- gcc/testsuite/g++.dg/modules/contract-flag-mismatch-1_b.C : *
- gcc/testsuite/g++.dg/modules/contract-flag-mismatch-2_a.C : *
- gcc/testsuite/g++.dg/modules/contract-flag-mismatch-2_b.C : *
