---
id: 0510-trivial-abi-arg-destroyed-twice-watch
subject: 'testsuite: record a trivial_abi argument destroyed twice'
depends: []
regenerates: []
fixes: []
---

## Rationale

GCC-1055, PR126746.  Not a contracts bug, and not fixed here; this commit
only records it.  An object of a `[[clang::trivial_abi]]` class passed by
value is destroyed by the callee, as that attribute requires, and then
destroyed a second time at the end of the caller's full-expression, so a
program that makes one object runs its destructor twice.  GCC releases
before `trivial_abi` support (r17-43) destroy the temporary once, in the
caller.

The watch test counts constructions, copies and destructions around one
call: the object must be destroyed exactly once, by the callee, before the
full-expression ends.  It is a run test under `dg-xfail-run-if`, so the day
it is fixed it XPASSes.

## Compile gap

None.  A test of stock behaviour, with no dependency on anything this
branch adds; it uses no contracts.  It sits under
`g++.dg/contracts/cpp26/` with the other watch tests.

## Contents

- gcc/testsuite/g++.dg/contracts/cpp26/open-bug-trivial-abi-arg-destroyed-twice.C : *
