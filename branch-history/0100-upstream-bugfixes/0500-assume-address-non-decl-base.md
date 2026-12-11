---
id: 0500-assume-address-non-decl-base
subject: 'testsuite: Test .ASSUME address arguments whose base is not a decl'
depends: []
regenerates: []
fixes: []
---

## Rationale

Regression tests for PR tree-optimization/127693.  Not a contracts bug.
The `IFN_ASSUME` branch of `execute_update_addresses_taken` keeps the base
of each address argument of an outlined assumption out of a register.  The
base of an invariant address can be a constant rather than a decl -- the
`STRING_CST` of `&"m"[0]`, reached when a literal's address is propagated
or inlined into the argument -- and taking its `DECL_UID` ICEs a checking
compiler.  Upstream's `630a05581a6` records the base only when it is a
decl; its own test, `gcc.dg/pr127693.c`, covers the propagated literal in
C.  `gcc.dg/attr-assume-7.c` and `g++.dg/cpp23/attr-assume13.C` add the
literal forms reached directly, through `"message" + 2` and by inlining,
in C and C++.

## Compile gap

None.  The tests use no contracts.

## Contents

- gcc/testsuite/gcc.dg/attr-assume-7.c : *
- gcc/testsuite/g++.dg/cpp23/attr-assume13.C : *
