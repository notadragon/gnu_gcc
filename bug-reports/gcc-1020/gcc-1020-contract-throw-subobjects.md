# GCC-1020: an exception from a constructor's postcondition or a destructor's precondition leaks the members

**Status:** Open upstream; fixed here (`1430-cdtor-check-subobject-cleanups`)
**Component:** c++ (contracts, exception handling)
**Keywords (ours -- upstream sets its own):** `wrong-code`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").
**Affects:** trunk `17.0.0 20261123` (also `17.0.0 20260922`) and this
branch, at -O0 and -O2.  Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Verify cases:** `GCC-1020` (run, observe).
**Tests (this branch):** XFAIL watch (`dg-xfail-run-if`)
`g++.dg/contracts/cpp26/contract-throw-subobjects.C`.

## Reproducer

[`gcc-1020-contract-throw-subobjects.cpp`](gcc-1020-contract-throw-subobjects.cpp),
`-std=c++26 -fcontracts -fcontract-evaluation-semantic=observe`, with a
violation handler that throws:

```cpp
struct M { ~M () { ++mdtor; } };
struct C { M m; C () post (false) {} };
struct D { M m; ~D () noexcept (false) pre (false) {} };
struct B { M m; B () { throw 1; } };   // control
```

Constructing and destroying one of each inside `try` blocks runs `~M`
once (for `B`); it should run three times.

## Expected

A constructor's postcondition is evaluated after its body, when every
member is constructed, and a destructor's precondition before its body,
when every member is still alive.  An exception leaving either function
destroys the members ([except.ctor]): for `C` because the constructor
exits by an exception, for `D` because a destructor exiting by an
exception still destroys its subobjects.

## Where it goes wrong

Not investigated.  The checks appear to sit outside the cleanup region
that destroys the members (for the constructor, after it; for the
destructor, before it).

## How it was found

Mirroring a Clang edge case (the P2900 upstream-stack test-gap sweep, M1):
our Clang leaks the same members.
