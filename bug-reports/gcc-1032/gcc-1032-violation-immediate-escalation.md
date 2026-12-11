# GCC-1032: a contract violation in an immediate invocation escalates the enclosing function

**Status:** Open upstream; fixed here (`1420-p2900-constexpr-violation-rules`)
**Component:** c++ (contracts, consteval)
**Keywords (ours -- upstream sets its own):** `rejects-valid`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** stock trunk `17.0.0 20261123` and this branch, identically.
Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1032` (syntax).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/contract-violation-immediate-escalation.C`.

## Reproducer

[`gcc-1032-violation-immediate-escalation.cpp`](gcc-1032-violation-immediate-escalation.cpp),
`-std=c++26 -fcontracts` (enforce, the default):

```cpp
consteval int ce (int x) pre (x > 0) { return x; }
template <class T> constexpr int h (T t) { return ce (0) + t; }
int rt (int v) { return h (v); }
// error: contract predicate is false in constant expression   (right)
// error: call to consteval function 'h<int>(v)' is not a constant expression
// note: 'constexpr int h(T) [with T = int]' was promoted to an immediate
//       function because its body contains an immediate-escalating expression
```

## Expected

The violation of `ce`'s precondition is diagnosed, and that is all.  A
contract violation during constant evaluation is reported as a violation
under the semantic in effect; it never makes the immediate invocation an
immediate-escalating expression, and so never makes `h<int>` an immediate
function (notadragon_wg21 DECISIONS.md E243 (2a), consistent with E225).
Under observe GCC already gets this right: a warning and no escalation.

## Where it goes wrong

Not investigated.  Under enforce the failed constant evaluation of
`ce (0)` is taken as "not a constant expression", which is what makes an
immediate invocation immediate-escalating; the contract violation needs to
be told apart from the other reasons the evaluation fails.

## How it was found

The P2900 upstream-stack test-gap sweep (M1) found the case in another
implementation's tests; recording the user's answer to DECISIONS.md E243.
