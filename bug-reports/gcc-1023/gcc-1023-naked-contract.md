# GCC-1023: a contract on a naked function is accepted and checked inside the function

**Status:** Open upstream; fixed here (`1410-p2900-language-rules`)
**Component:** c++ (contracts), target (naked attribute)
**Keywords (ours -- upstream sets its own):** `accepts-invalid`,
`wrong-code`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** stock 16.2.0 and trunk `17.0.0 20261123`, and this branch
(x86_64).  Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1023` (compile).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/naked-contract.C` (x86 only).

## Reproducer

[`gcc-1023-naked-contract.cpp`](gcc-1023-naked-contract.cpp),
`-std=c++26 -fcontracts -S`:

```cpp
__attribute__((naked)) void f (int x) pre (x > 0) { __asm__ ("ret"); }
__attribute__((naked)) void g (int x) { contract_assert (x > 0); __asm__ ("ret"); }
```

No diagnostic.  On this branch `f` begins `movl %edi, %eax; testl %eax,
%eax; jg .L2; ... call __cxa_contract_violation_pre_enforce_pf` ahead of
the asm; stock emits its own violation path (`handle_contract_violation`,
`std::terminate`) in the same place.

## Expected

An error on each function.  A naked function has no prologue or
epilogue, and GCC documents that only basic asm statements can safely be
included in one; the check of a precondition, postcondition or assertion
is ordinary code that needs the frame and the parameters' homes the
attribute removes.  (Whether a precondition evaluated on the caller's side
could be allowed is a separate question; nothing does that by default.)

## How it was found

Mirroring a Clang edge case (the P2900 upstream-stack test-gap sweep, M1):
our Clang accepts it and crashes in code generation.
