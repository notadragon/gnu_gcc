---
id: 0290-lambda-conv-op-function-context
subject: 'c++: keep the function context across a lambda''s conversion function in a contract'
depends: []
regenerates: []
fixes: [gcc-1045]
---

## Rationale

GCC-1045.  The contract specifiers of a member function declared in its
class are parsed once the class is complete, with `current_function_decl`
naming the member but no `cfun`; so is a declaration's specifier.  A
captureless lambda in a predicate gets a conversion to function pointer,
which `maybe_add_lambda_conv_op` builds as two functions.  With no `cfun`
it does not push a function context around them, and the
`finish_function` of each then clears `current_function_decl`, so the
rest of the specifier was parsed outside the function.

`pushdecl` then gave a postcondition's result binding no context.  With
`-fcontract-checks-outlined` the outlined postcondition function maps the
binding to its own `__r` parameter in `remap_contract`, but
`copy_tree_body_r` only replaces a declaration local to the function it
copies from, so the binding was left in place: the check read an
uninitialized value instead of the returned one.  A wrapper that copies
the contracts, as P3097's interface wrapper does, then gave that shared
binding its own context, and expanding the function's outlined check
ICEd.

`maybe_add_lambda_conv_op` now restores `current_function_decl` on the way
out.

## Compile gap

None.  Everything named is upstream's, including
`-fcontract-checks-outlined`; the tests that need `-fcontracts-p3097` are
claimed by 3000-p3097.

## Contents

- gcc/cp/lambda.cc : /^  auto cfd = make_temp_override \(current_function_decl\);$/
- gcc/testsuite/g++.dg/contracts/cpp26/outlined-lambda-post-result.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/outlined-lambda-post-result-run.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/outlined-lambda-post-result-run-inline.C : *
