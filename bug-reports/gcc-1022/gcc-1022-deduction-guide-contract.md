# GCC-1022: a deduction guide with a contract specifier is accepted

**Status:** Open upstream; fixed here (`1410-p2900-language-rules`)
**Component:** c++ (contracts, parser)
**Keywords (ours -- upstream sets its own):** `accepts-invalid`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** stock 16.2.0 and trunk `17.0.0 20261123`, and this branch.
Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1022` (syntax).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/deduction-guide-contract.C`.

## Reproducer

[`gcc-1022-deduction-guide-contract.cpp`](gcc-1022-deduction-guide-contract.cpp),
`-std=c++26 -fcontracts`:

```cpp
template <class T> struct A { A (T); };
template <class T> A (T) -> A<T> pre (true);   // accepted
A (int) -> A<int> post (true);                 // accepted
```

## Expected

An error on each guide.  The grammar of a deduction guide
([temp.deduct.guide]) ends with the simple-template-id and an optional
requires-clause; it has no function-contract-specifier-seq, and a guide is
not a function whose contracts could ever be evaluated.

## How it was found

Mirroring a Clang edge case (the P2900 upstream-stack test-gap sweep, M1):
our Clang accepts the same guides.
