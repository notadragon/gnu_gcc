---
id: 1440-module-keyed-contract-lambda
subject: 'c++, modules: a lambda in a declaration''s contract is not keyed'
depends: []
regenerates: []
fixes: []
---

## Rationale

A lambda in the precondition of a function declaration that is not a
definition, in a header unit, crashed the CMI writer.  Its closure has the
function as its context but no mangling scope, and `get_merge_kind` gave it
`MK_keyed` because the function has no definition to key a local type
into; the keyed-decl table has no entry for it, and the lookups used the
result unchecked.  Such a lambda is attached to no mangling scope, so,
like one at namespace scope, it is TU-local and merged as `MK_unique`.
The two lookups no longer assume an entry either.

## Compile gap

None.

## Contents

- gcc/cp/module.cc : /GCC-1024/, /Do not assume an entry: with none there is nothing to stream/, /None recorded for SCOPE: not found, as below/
- gcc/testsuite/g++.dg/modules/contract-lambda-hu_a.H : *
- gcc/testsuite/g++.dg/modules/contract-lambda-hu_b.C : *
- gcc/testsuite/g++.dg/modules/contract-lambda-hu_c.C : *

