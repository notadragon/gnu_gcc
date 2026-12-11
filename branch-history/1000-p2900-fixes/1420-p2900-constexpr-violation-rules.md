---
id: 1420-p2900-constexpr-violation-rules
subject: 'c++: contracts: P2900: what counts as a contract violation in constant evaluation'
depends: []
regenerates: []
fixes: [gcc-1018, gcc-1019, gcc-1031, gcc-1032]
---

## Rationale

Four places where a contract assertion's constant evaluation was judged
by the wrong rule.

* A predicate that leaves storage it allocated undeallocated is not a core
  constant expression, so its evaluation is a contract violation ("contract
  condition is not constant"), reported as its semantic says; the storage
  is freed with the predicate's other effects, so the enclosing evaluation
  does not report it as never deallocated and, under a non-terminating
  semantic, stays constant.  A terminating semantic's diagnostic notes
  where the storage was allocated.
* `__builtin_constant_p` evaluates its operand speculatively: a contract
  violation found there is not reported and makes the operand not a
  constant, as anything else that is not a constant expression does.
* A function's preconditions and postconditions are not its
  function-body, so an immediate invocation in them does not make a
  constexpr function template specialization immediate-escalating; the
  invocation is ill-formed there, as in any other function.
* A contract violation in an immediate invocation never makes it
  immediate-escalating: the violation is diagnosed, and the invocation
  keeps its value (a contract never makes an expression non-constant).

## Compile gap

None.

## Contents

- gcc/cp/constexpr.cc : /^\/\* Free every heap object a contract predicate allocated during constant$/, @discard_contract_predicate_allocations, /__builtin_constant_p evaluates its operand speculatively: a$/
- gcc/cp/cp-gimplify.cc : /^  bool in_function_contract = false;$/, /^    case PRECONDITION_STMT:$/, /A contract violation in the invocation does not make it$/, /^\t  if \(!data->in_function_contract$/
- gcc/testsuite/g++.dg/contracts/cpp26/builtin-constant-p-contract-ignore.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/builtin-constant-p-contract-observe.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/builtin-constant-p-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-predicate-allocation-enforce.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-predicate-allocation.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-violation-immediate-escalation.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p7.3.C : #1
