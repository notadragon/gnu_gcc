# GCC-1048: a postcondition on a function whose return type is deduced as void gives broken diagnostics, and ICEs with outlined checks

**Status:** Open (upstream); fixed here
**Resolved by:** not identified (not bisected)
**Component:** c++ (contracts)
**Keywords (upstream's):** `c++-contracts`, `diagnostic`,
`error-recovery`, `ice-on-valid-code`
**Upstream Link:** [PR129435](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=129435)
(filed 2026-12-09 by someone else; correlated by the 2026-12-10 sweep)
**Affects:** measured 2026-12-10 against stock trunk `17.0.0 20261210`
(checking build) and this branch (rebase of 2026-12-10).
**Verify cases:** `GCC-1048a` (compile, `-std=c++26 -fcontracts`),
`GCC-1048b` (compile, adding `-fcontract-checks-outlined`).

## Reproducers

[`pr129435-1.C`](pr129435-1.C):

```cpp
auto g() post(r : r == 0) {}
```

The result name is ill-formed once the return type is deduced as `void`.
Stock reports it twice and adds two errors that print internal tree codes
(`'result_decl' not supported by dump_expr`, `'dependent_operator_type'
not supported by dump_type`, "in argument to unary !").  This branch reports
"function does not return a value to test" once.

[`pr129435-2.C`](pr129435-2.C), valid:

```cpp
auto g() post(true) {}
```

With `-fcontract-checks-outlined`, stock ICEs in `add_post_condition_fn_call`
(`cp/contracts.cc:1201`); this branch compiles it clean.
