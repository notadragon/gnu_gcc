---
id: 1460-contract-lambda-mangling
subject: 'c++, contracts: P2900: mangle a contract''s lambdas in its specifier''s scope'
depends: []
regenerates: []
fixes: []
---

## Rationale

A lambda in the predicate of a function contract specifier was parsed
outside any lambda scope of its function, so its closure had no mangling
scope and was numbered in the counter shared by the whole translation
unit: the same inline function's closure was named after however many
contract lambdas came before it, and since the body's counter starts again
at 0, a precondition's closure and the first body lambda of the same
signature got the same symbol, which the assembler rejects.

Each function contract specifier is now a numbering context of its own,
apart from the function-body and from the other specifiers, and its
closures are mangled in that specifier's scope with a new `<local-name>`
production beside the default-argument one,
`Z <function encoding> Ec [<number>] _ <entity name>`, where the number is
omitted for the first specifier and is N-2 for the Nth, counting every
specifier.  The late parse of each predicate pushes the function as the
lambda scope with fresh counters and the specifier's position
(`start_contract_lambda_scope`, `contract_lambda_scope_sentinel`); the
closure records the position (`LAMBDA_EXPR_CONTRACT_SPECIFIER`, streamed
in modules), which `write_local_name` emits.  A deduced-return
postcondition's closure keeps its parse-time number and scope when it is
rebuilt.  `contract_assert` stays in the body's sequence.  A block-scope
declaration's closures are mangled in the scope of the namespace-scope
function it declares.

The same holds for every other local entity whose declaration appears in
a specifier, outside the body of a lambda or of a local class's member
function there: a static local variable, local class or enumeration in a
GNU statement expression in a predicate is numbered among that
specifier's local entities and mangled in its scope.
`determine_local_discriminator` takes the specifier from the lambda scope
pushed for it (`local_contract_specifier`) and records it with the
discriminator (`DECL_DISCRIMINATOR` becomes a `TREE_LIST` of position and
discriminator, so modules stream it unchanged); a copy made by
substitution keeps it, and a deduced-return postcondition is substituted
again in its specifier's lambda scope.  Such a static has vague linkage
whenever the function has external or module linkage: a statement
expression is accepted only in a function body, so the function is a
lambda's operator(), which has vague linkage exactly when its closure has
linkage, as a closure in the contract of a function with linkage does.

The closure of a contract lambda of a function with external or module
linkage has linkage, inline function or not, and its members vague
linkage, since every translation unit that checks the contracts emits
them -- at a call site or in an outlined check.  That also makes it no
longer TU-local, so a module interface exposing such a function is
accepted.

The function encoding in the new scope is the one GCC gives every entity
local to a constructor or destructor: the unified `C4` / `D4`, where the
Itanium ABI (5.1.7) and other compilers use the complete-object `C1` /
`D1` (GCC-1040, a stock difference not specific to contracts); a watch
test records the ABI's names for a constructor's contract closure, body
lambda and static, xfailed.

libiberty's demangler prints the new scope as `{contract#N}::`
(`DEMANGLE_COMPONENT_CONTRACT_SCOPE`, appended to the enumeration so that
existing users of `demangle.h` are unaffected), reads a discriminator
after an entity in it, and rejects the scope with no entity name.

## Compile gap

None.  The numbering of lambdas in a substituted specifier is part of the
substitution's own function, `subst_contract_specifiers`, introduced later
with the rest of the substitution plumbing.

## Contents

- gcc/cp/cp-tree.h : /LAMBDA_EXPR_CONTRACT_SPECIFIER/, /start_contract_lambda_scope/, /local_entity_discriminator|local_entity_contract_specifier/
- gcc/cp/lambda.cc : /start_contract_lambda_scope|contract_specifier_position|contract_lambda_scope|contract_closure_with_linkage_p|maybe_give_contract_closure_linkage|contract_specifier = 0;|unsigned contract_specifier;|local_contract_specifier/
- gcc/cp/mangle.cc : /local_entity_contract_scope|local_entity_discriminator|contract-specifier number|contract_specifier = 0;/
- gcc/cp/module.cc : /lambda_expression\.contract_specifier/
- gcc/cp/tree.cc : /contract_closure_with_linkage_p/
- gcc/cp/decl.cc : /contract_closure_with_linkage_p/, /local_entity_discriminator|local_entity_contract_specifier|local_contract_specifier|^	  first = false;$|^  if \(first\)$|TREE_INT_CST_LOW \(prev\) \+ 1\);$|^   generally very few of these in any particular function\./
- gcc/cp/contracts.cc : #151:1
- gcc/cp/parser.cc : #82:1
- gcc/cp/pt.cc : #44:1
- include/demangle.h : *
- libiberty/cp-demangle.c : *
- libiberty/testsuite/demangle-expected : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-body-collision.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-discriminator.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-linkage.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-linkage-client.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-linkage-outlined.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-mangling.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-mangling-deduced.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-mangling-member.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-mangling-redecl.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-lambda-mangling-template.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-local-class-lambda-pre.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-local-entity-mangling.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-local-static-linkage.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-local-static-linkage-outlined.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-local-static-linkage-client.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/open-bug-ctor-local-complete-object.C : *
- gcc/testsuite/g++.dg/modules/contract-lambda-exposure.C : *
- gcc/testsuite/g++.dg/modules/contract-lambda-gmf.h : *
- gcc/testsuite/g++.dg/modules/contract-lambda-gmf_a.C : *
- gcc/testsuite/g++.dg/modules/contract-lambda-gmf_b.C : *
- gcc/testsuite/g++.dg/modules/contract-lambda-gmf_c.C : *
- gcc/testsuite/g++.dg/modules/contract-lambda-mangling_a.C : *
- gcc/testsuite/g++.dg/modules/contract-lambda-mangling_b.C : *
