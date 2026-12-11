# GCC-1007: a qualified name of a static data member in a template is not const in a contract predicate

**Status:** Open (upstream); fixed here
**Resolved by:** [40e4dfd5d784](https://github.com/notadragon/gnu_gcc/commit/40e4dfd5d784a92738b2ebc183e4088d1a15b7c3)
(`constify_contract_access`, `tsubst_qualified_id`)
**Component:** c++ (contracts.cc, pt.cc)
**Keywords (ours -- upstream sets its own):** `accepts-invalid`
**Upstream Link:** None found (searched 2026-11-14)
**Affects:** measured 2026-11-14 -- stock trunk `17.0.0 20260922`, 16.1.0
and 16.2.0 accept the reproducer.  This branch accepted it too until the
fix (2026-11-14).
**Verify cases:** `GCC-1007` (syntax, `-std=c++26 -fcontracts`).
**Tests (this branch):**
`g++.dg/contracts/cpp26/constify-qualified-static-member-template.C`.

## Reproducer

[`gcc-1007-qualified-static-member-not-constified.cpp`](gcc-1007-qualified-static-member-not-constified.cpp):

```cpp
struct A { static int v; };

template <class T> void t1 () pre (++A::v > 0) {}
template <class T> void t2 () pre (++T::v > 0) {}

void use () { t1<int> (); t2<A> (); }
```

Both preconditions modify a variable declared outside the contract
assertion, which [expr.prim.id.qual] makes a const lvalue in the predicate,
as it does for `++A::v` in a precondition of a non-template function
(rejected: "increment of read-only location").  Stock accepts both, in the
templates and in their instantiations.

## Where it breaks

In a template, `finish_qualified_id_expr` keeps a qualified name of a
static data member of a class that is not the current instantiation as a
`SCOPE_REF`.  `finish_id_expression_1` then hands that `SCOPE_REF` to
`constify_contract_access`, which only const-ifies a `VAR_DECL`, a
`PARM_DECL` or a dereference of one, so the template sees a non-const
lvalue.  On instantiation, `tsubst_qualified_id` resolves the name to the
`VAR_DECL` and returns it without const-ifying it; nothing else on that
path does.  A dependent `T::v` takes only the second path.

## Fix here

`constify_contract_access` also const-ifies a `SCOPE_REF` of known type
naming a static data member (and a dereference of one, for a reference
member), and `tsubst_qualified_id` const-ifies its result when it is in a
contract predicate, as `finish_id_expression_1` does outside a template.
