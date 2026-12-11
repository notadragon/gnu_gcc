# GCC-1031: an immediate invocation in a contract assertion escalates the function

**Status:** Open upstream; fixed here (`1420-p2900-constexpr-violation-rules`)
**Component:** c++ (contracts, consteval)
**Keywords (ours -- upstream sets its own):** `accepts-invalid`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** stock trunk `17.0.0 20261123` and this branch, identically.
Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1031` (syntax).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/consteval-in-template-precondition.C`.

## Reproducer

[`gcc-1031-contract-immediate-escalation.cpp`](gcc-1031-contract-immediate-escalation.cpp),
`-std=c++26 -fcontracts`:

```cpp
consteval int ce (int x) { return x; }
template <class T> constexpr int in_pre (T x) pre (ce (x) > 0) { return x; }
template <class T> constexpr int in_post (T x) post (r: ce (r) > 0) { return x; }
int rt (int v) { return in_pre (v) + in_post (v); }
// error: call to consteval function 'in_pre<int>(v)' is not a constant expression
// note: 'constexpr int in_pre(T) [with T = int]' was promoted to an immediate
//       function because its body contains an immediate-escalating expression 'ce(x)'
// (and the same for in_post)
```

## Expected

[expr.const] makes a function immediate-escalating only through an
immediate-escalating expression in its function-body, and a function's
contract assertions are not part of its function-body
([dcl.contract.func]).  So `ce (x)` in the precondition is an immediate
invocation outside an immediate function context, and since `x` is not a
constant it is ill-formed in the specialization however the function is
called -- `in_pre (1)` included (notadragon_wg21 DECISIONS.md E243 (1a)).
The note GCC prints even calls the precondition "its body".

## Where it goes wrong

Not investigated in detail.  The escalation walk over a function
specialization (`cp_fold_immediate` / the `immediate-escalating` checks in
`cp-gimplify.cc`) sees the contract assertions folded into the body (as
the precondition and postcondition checks are, before
genericization), so it cannot tell them from the function-body.

## How it was found

Mirroring a Clang edge case (the P2900 upstream-stack test-gap sweep, M1),
then recording the user's answer to DECISIONS.md E243.
