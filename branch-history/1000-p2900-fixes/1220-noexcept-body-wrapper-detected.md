---
id: 1220-noexcept-body-wrapper-detected
subject: "c++: contracts: P2900: test contracts on noexcept functions with no EH spec block"
depends: []
regenerates: []
fixes: []
---

## Rationale

A regression test for contracts on a `noexcept` function whose body has no
EH spec block.  `use_eh_spec_block` declines to wrap a body in a
`MUST_NOT_THROW_EXPR` under `-fno-enforce-eh-specs` (and under
`-fno-exceptions`), and `maybe_apply_function_contracts` once assumed every
`noexcept` body was wrapped, segfaulting a release compiler on

    void f (int x) noexcept pre (x > 1) { }

(PR c++/127173).  Upstream's `maybe_apply_function_contracts` now finds the
body through `use_eh_spec_block` itself.  Its own tests cover
`-fno-exceptions`; `pr127173.C` covers `-fno-enforce-eh-specs`, with a
precondition, a postcondition and both, `noexcept (true)`, `noexcept
(false)` as the control, a member function and a function template.

## Compile gap

None.  The test uses only P2900 contracts.

## Contents

- gcc/testsuite/g++.dg/contracts/cpp26/pr127173.C : *
