# GCC-1018: an allocation leaked by a precondition makes a constant initializer non-constant

**Status:** Open upstream; fixed here (`1420-p2900-constexpr-violation-rules`)
**Component:** c++ (contracts, constant evaluation)
**Keywords (ours -- upstream sets its own):** `rejects-valid`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** stock 16.2.0 and trunk `17.0.0 20261123`, and this branch,
identically.  Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1018` (syntax, observe).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/constexpr-predicate-allocation.C`
(observe) and `constexpr-predicate-allocation-enforce.C`.

## Reproducer

[`gcc-1018-predicate-allocation-constexpr.cpp`](gcc-1018-predicate-allocation-constexpr.cpp),
`-std=c++26 -fcontracts -fcontract-evaluation-semantic=observe`:

```cpp
constexpr int g (int x) pre (*new int (x) == x) { return x; }
constexpr int b = g (1);       // error: not a constant expression because
                               // allocated storage has not been deallocated
static_assert (b == 1);        // error: non-constant condition
```

## Expected

The leak belongs to the precondition's evaluation, not to `g (1)`'s.
The predicate is not a core constant expression, so evaluating the
assertion is a contract violation (notadragon_wg21 DECISIONS.md E232,
consistent with E225): under observe a warning ("contract condition is
not constant"), after which evaluation continues, the leaked allocation
is discarded with the predicate's other effects (E8), and `b` is 1; under
enforce or quick_enforce an error, which is a contract diagnostic rather
than the allocation one.  A predicate that calls a non-constexpr function
is handled this way already.

## Where it goes wrong

Not investigated.  The outstanding-allocation check runs on the whole
manifestly constant-evaluated initializer after the call returns, and the
predicate's allocation is still on the constexpr heap then; the predicate
evaluation does not check, or roll back, the allocations it made.

## How it was found

Mirroring a Clang edge case (the P2900 upstream-stack test-gap sweep, M1):
our Clang reports the same "allocation not deallocated".
