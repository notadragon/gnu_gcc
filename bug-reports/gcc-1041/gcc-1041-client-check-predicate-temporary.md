# GCC-1041: caller-side checking ICEs on a temporary in the precondition of a function defined in the translation unit

**Status:** Open (upstream); fixed here
**Resolved by:** [b8d548ce0953](https://github.com/notadragon/gnu_gcc/commit/b8d548ce0953ce3336dcd50fde914b51260430b3)
**Component:** c++ (contracts)
**Keywords (ours -- upstream sets its own):** `ice-on-valid-code`
**Upstream Link:** None found (searched 2026-12-08: Bugzilla quicksearch
for "fcontracts-client-check", "client-check gimple_add_tmp_var",
"contracts gimple_add_tmp_var", "contract wrapper ICE", "caller-side
contracts", "contracts temporary precondition ICE", "contracts lambda
precondition").  PR127281 (a contract emits the return-value cleanup
twice, also ending in `gimple_add_tmp_var`) is a different defect; PR128021
is about the wrappers' emission order.  Filing owed.
**Affects:** measured 2026-12-08 on Compiler Explorer: `gcc-trunk-20261208`
(`17.0.0`), `16.2.0` and `16.1.0` all ICE on the reproducer with
`-fcontracts-client-check=all`, and the trunk nightly with
`-fcontracts-client-check=pre`; `16.2.0` compiles it without
`-fcontracts-client-check`.  This branch behaved as stock (M2-interop,
2026-12-08, `632e7d9d971`; re-measured at `155963ae341`).  Not a
regression: caller-side checking arrived with contracts in GCC 16.
**Verify cases:** `GCC-1041` (compile, `-std=c++26 -fcontracts
-fcontracts-client-check=all`).
**Tests (this branch):** `g++.dg/contracts/cpp26/client-check-predicate-temporary.C`
(inline, non-inline, member, const member and template functions; lambdas
with and without a capture or a static local, class prvalues with and
without a destructor, a postcondition; enforce), and the same with
quick_enforce (`-quick`), `-fcontracts-client-check=pre` (`-pre`) and
`-fcontract-checks-outlined` (`-outlined`); `-run` checks that each check
constructs and destroys its own temporary and that both report a
violation.  `contract-local-static-linkage-client.C` covers a lambda with its
own precondition called in a precondition (open-issues GCC-1039's second
reproducer, which was this defect).

## Reproducer

[`gcc-1041-client-check-predicate-temporary.cpp`](gcc-1041-client-check-predicate-temporary.cpp):

```cpp
struct T { int v; bool ok () const { return v > 0; } };

inline int f (int x) pre (T{x}.ok ()) { return x; }
inline int g (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }

int use () { return f (1) + g (1); }
```

```
$ g++ -std=c++26 -fcontracts -fcontracts-client-check=all -c t.cpp
t.cpp:3:27: internal compiler error: in gimple_add_tmp_var, at gimplify.cc:845
```

Either function alone is enough.  Any temporary of class type in the
predicate does it -- `T{x}`, the closure object of a lambda called in the
predicate (with or without captures or a static local), one with a
destructor -- and so does a postcondition.  The function can be inline or
not, a member (const or not), or a function template specialization; the
evaluation semantic does not matter (`enforce` and `quick_enforce`
measured).  A function only declared in the translation unit
compiles.  So did the lambda shape with `-fcontract-checks-outlined`
(a lambda with a static local in a function template's precondition was
not measured there before the fix; with only the `copy_contracts_list`
half of it, that shape failed the same way in the wrapper's outlined
check function).

## Where it goes wrong

A function defined in the translation unit checks its own precondition,
and under caller-side checking each call to it goes through a wrapper that
checks the precondition again.  Each check is emitted from a copy of the
predicate made by `copy_contracts_list` (contracts.cc), and the wrapper's
contracts are themselves a copy (`copy_and_remap_contracts`, through
`remap_contract` with `retain_decl`).  Both copies use `copy_tree_body_r`,
which copies a `TARGET_EXPR` but leaves its slot alone: the slot is not
one of the function's automatic variables (`auto_var_in_fn_p`), and the
copy hooks retain whatever they are given.  So the function and its
wrapper end up with two `TARGET_EXPR`s for one slot variable, and
`gimplify_target_expr` of whichever is gimplified second hands
`gimple_add_tmp_var` a variable that is already in a function's bind
expression.  With only a declaration in the translation unit there is no
function body, so the wrapper's copy is the only one.

## The fix here

`remap_predicate_temporaries` (contracts.cc) gives each `TARGET_EXPR`
slot in a copied predicate a variable of its own (`copy_decl`, out of any
bind expression) and replaces the slot's uses in the copy.  It runs on
every copy `copy_contracts_list` makes and on the copy `remap_contract`
makes for an outlined check function (`-fcontract-checks-outlined`);
`remap_contract` now makes that copy even when no parameter needs
remapping.  Every emitted check then owns its temporaries.

## Draft upstream report

**Summary:** [contracts] ICE in gimple_add_tmp_var with
-fcontracts-client-check on a temporary in the precondition of a function
defined in the translation unit

```cpp
struct T { int v; bool ok () const { return v > 0; } };
inline int f (int x) pre (T{x}.ok ()) { return x; }
int use () { return f (1); }
```

`g++ -std=c++26 -fcontracts -fcontracts-client-check=all -c t.cpp` (also
`=pre`) gives `internal compiler error: in gimple_add_tmp_var, at
gimplify.cc:845` on trunk (`gcc-trunk-20261208`), and at `gimplify.cc:841`
on 16.1.0 and 16.2.0.  Without `-fcontracts-client-check` it compiles.  A
lambda called in the predicate (`pre ([] (int q) { return q > 0; } (x))`)
fails the same way, since its closure object is a temporary.

The callee's own check and the caller-side wrapper's check are both
emitted from copies of the predicate (`copy_contracts_list`), and those
copies keep the `TARGET_EXPR`'s slot, so the slot ends up in two
functions.

## How it was found

notadragon_wg21 M2-interop (2026-12-08), compiling the interop header with
`-fcontracts-client-check=all`: every lambda in a precondition of a
function defined and called in the translation unit failed.  Reduced
under M2-GCC-g, where the class temporary showed it is not about lambdas.
