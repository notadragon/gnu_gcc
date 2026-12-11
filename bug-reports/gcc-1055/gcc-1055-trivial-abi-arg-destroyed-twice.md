# GCC-1055: a by-value `trivial_abi` argument is destroyed by the callee and again by the caller

**Status:** Open (upstream); open here (open-issues GCC-1055)
**Component:** c++ (not contracts)
**Upstream Link:** [PR126746](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=126746)
("[17 Regression] trivial_abi attribute class with just declared
destructor erroneously destroyed twice", NEW, filed 2026-08-09 by someone
else; PR128661 is its duplicate).  A patch is proposed in the PR's
comments (2026-11-13): clear `TARGET_EXPR_CLEANUP` for a `trivial_abi`
argument in `call.cc` and for a returned object in `typeck.cc`.
**Affects:** measured 2026-12-11 with [`pr126746-run.C`](pr126746-run.C):
- stock trunk `17.0.0 20261210` (`c3b85684ac06`) and this branch's install
  (`0e6cbf46...`, X3-GCC): "at return 1, made 1, copied 0, destroyed 2",
  at -O0 and -O2;
- GCC 14.4, 15.3, 16.1, 16.2: "at return 0, made 1, copied 0, destroyed
  1" (no `trivial_abi` support before r17-43, `1e89650aff9`, so the caller
  destroys the temporary once; correct for those compilers);
- stock Clang trunk: "at return 1, made 1, copied 0, destroyed 1"
  (expected).
**Found by:** EDG-218 (X4-EDG, 2026-12-10), where edg-gxx passes the
attribute through to this g++; the probe of 2026-12-11 showed g++ alone
behaves the same, so the bug is GCC's.
**Tests (this branch):** watch test [`open-bug-trivial-abi-arg-destroyed-twice.C`](../../gcc/testsuite/g++.dg/contracts/cpp26/open-bug-trivial-abi-arg-destroyed-twice.C)
(a run test, `dg-xfail-run-if`; XFAIL at -std=c++26 and -std=c++29,
measured 2026-12-11).

## Reproducer

[`pr126746-run.C`](pr126746-run.C): an object of a `trivial_abi` class is
made once, passed by value, and must be destroyed once, by the callee.

## Expected

"at return 1, made 1, copied 0, destroyed 1".
