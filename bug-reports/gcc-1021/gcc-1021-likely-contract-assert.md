# GCC-1021: `[[likely]]` on an assertion statement is ignored with a warning

**Status:** Open upstream; fixed here (`1410-p2900-language-rules`)
**Component:** c++ (contracts, attributes)
**Keywords (ours -- upstream sets its own):** `diagnostic`,
`missed-optimization`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** stock 16.2.0 and trunk `17.0.0 20261123`, and this branch.
Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1021` (syntax; measured `clean` with two warnings).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/likely-contract-assert.C`.

## Reproducer

[`gcc-1021-likely-contract-assert.cpp`](gcc-1021-likely-contract-assert.cpp),
`-std=c++26 -fcontracts`:

```cpp
void f (int x)
{
  [[likely]] contract_assert (x > 0);            // warning: attributes at
  if (x) [[unlikely]] contract_assert (x > 1);   // the beginning of
                                                 // statement are ignored
  [[likely]] g ();                               // fine
  if (x) [[unlikely]] g ();                      // fine
}
```

## Expected

An assertion statement is a statement ([stmt.pre]), and the likelihood
attributes may appertain to any statement ([dcl.attr.likelihood]), so both
forms are valid and should behave as on the expression statements: no
warning, and the branch predicted accordingly.  The hint is really lost:
`-fdump-tree-gimple` at -O2 shows `predicted unlikely by cold label
predictor` on the `g ()` branch and none on the assertion's branch (only
the violation call inside the assertion carries one).

## Where it goes wrong

Not investigated.  The statement parser reaches `contract_assert` with the
statement's attributes in hand and discards them with the generic
"attributes at the beginning of statement are ignored", rather than
treating them as the likelihood attributes of the statement it builds.

## How it was found

Mirroring a Clang edge case (the P2900 upstream-stack test-gap sweep, M1):
our Clang rejects `[[likely]] contract_assert (x > 0);` ("attribute list
cannot appear here").
