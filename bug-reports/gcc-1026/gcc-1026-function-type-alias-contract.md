# GCC-1026: a function declared through a function type alias cannot carry contracts

**Status:** Open upstream; fixed here (`1410-p2900-language-rules`)
**Component:** c++ (contracts, parser)
**Keywords (ours -- upstream sets its own):** `rejects-valid`
**Upstream Link:** None found (searched 2026-12-01: open GCC bugs whose
summary mentions "contract").  Related: PR127572 (ours, the
declarator-binding bug, GCC-45).
**Affects:** stock 16.2.0 and trunk `17.0.0 20261123` ("expected
initializer before 'pre'", seven errors for the reproducer); this branch
("a function-contract-specifier cannot appear on a declaration of
non-function type", one per declaration).  Measured 2026-12-01 with the branch install (`17.0.0 20261123`, built from `contracts-p3850-working` `2e4dd5e925b`).
**Decision:** DECISIONS.md E228.1 (2026-12-01): such a declaration may
carry contracts; only the alias itself may not.
**Verify cases:** `GCC-1026` (syntax).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/contract-declarator-positions.C` (formerly the
test pinning the rejection).

## Reproducer

[`gcc-1026-function-type-alias-contract.cpp`](gcc-1026-function-type-alias-contract.cpp),
`-std=c++26 -fcontracts`:

```cpp
using ft = int (int);
ft f pre (true);
ft g post (r: r != 0);
typedef int tt (int);
tt h pre (true);
struct S { ft m pre (true); };
```

## Expected

Clean.  The function-contract-specifier-seq follows a declarator that
declares a function ([dcl.decl.general], and [class.mem.general] for the
member), which these do, and P2900R14's "Function Type Aliases"
subsection says so explicitly.  Such a declaration names no parameters, so
its predicates can use only the result name and names from enclosing
scopes.  What is ill-formed is a contract on the alias or typedef itself
(`using ft = int (int) pre (true);`, the [dcl.contract.func] note), which
this branch rejects correctly ("cannot appear on a type-id", "on a
typedef"; `contract-on-non-function-declarator.C`).

## Where it goes wrong

The branch rejects a contract on any declarator that writes no parameter
list, classifying it as a declaration of non-function type
(`nfd_non_function_type` in `decl.cc`).  The fix is to accept it when the
declared entity has function type, while keeping the type-id and typedef
rejections.  Stock never parses the specifiers in that position.

## How it was found

The P2900 upstream-stack feedback ledger (a review comment on Clang PR
#221139); the user decided it as E228.1, which applies to all three
compilers.
