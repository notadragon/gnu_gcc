# GCC-1019: `__builtin_constant_p` reports a contract violation in its operand

**Status:** Open upstream; fixed here (`1420-p2900-constexpr-violation-rules`)
**Component:** c++ (contracts, constant evaluation)
**Keywords (ours -- upstream sets its own):** `rejects-valid`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** trunk `17.0.0 20261123` and this branch report the violation
(an error under enforce); 16.2.0 reports nothing but answers `true`.
Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1019` (syntax).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/builtin-constant-p-contract.C`.

## Reproducer

[`gcc-1019-builtin-constant-p-contract.cpp`](gcc-1019-builtin-constant-p-contract.cpp),
`-std=c++26 -fcontracts`:

```cpp
constexpr int f (int x) pre (x > 0) { return x; }
constexpr bool a = __builtin_constant_p (f (0));   // error: contract
                                                   // predicate is false
static_assert (!a);   // branch: non-constant condition; trunk: fails
```

## Expected

`__builtin_constant_p` evaluates its operand speculatively and answers
whether it is a constant; nothing in that evaluation is reported.  Under
enforce `f (0)` is not a constant expression, so `a` is `false`, silently
-- as it is when the operand calls a non-constexpr function or
dereferences a null pointer (the control in the reproducer).  Stock GCC
also reports a `throw` reached in the operand ("uncaught exception"), so
the contract case may share that path.

## How it was found

Mirroring a Clang edge case (the P2900 upstream-stack test-gap sweep, M1):
Clang's speculative evaluations (`diagnose_if`, `enable_if`) report
contract violations.  `__builtin_constant_p` is GCC's nearest analogue.
