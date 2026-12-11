# GCC-1011: a non-constant precondition rejects an initializer_list's backing-array initialization

**Status:** Open upstream; fixed here (`3610-constexpr-contract-evaluation`)
**Component:** c++ (constant evaluation of a lifetime-extended temporary's
initializer; contracts)
**Keywords (ours -- upstream sets its own):** `rejects-valid`
**Upstream Link:**
[PR125459](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=125459) comment 6
(2026-11-16, a third party, with `-fimplicit-constexpr`), on the PR whose
original defect was GCC-3 (fixed upstream by us, `21a88667c67`).  Found by
the 2026-11-23 Bugzilla sweep (rebase runbook Phase 5.5).
**Affects:** measured 2026-11-23 -- stock trunk `17.0.0 20261123`
(`4cb25d3a3d6`) and 16.2.0 reject it ("contract condition is not constant",
twice; trunk adds "`*(const R*)this` is not a constant expression"), and so
does this branch rebased onto `4cb25d3a3d6` (twice; since 2026-11-24,
when this branch took upstream's explanation of a not-constant predicate,
with the same added error as trunk; fixed here 2026-11-25); under
`-fcontract-evaluation-semantic=observe` all three warn twice instead.
Clang (this fork's companion) accepts it.
**Verify cases:** `GCC-1011a` (the reproducer) and `GCC-1011b` (the
narrowing check alone), both syntax, `-std=c++26 -fcontracts`.
**Tests:** `g++.dg/contracts/cpp26/init-list-backing-array-contract.C` (and
its `-observe` and `-run` siblings: no diagnostic; checked at run time),
`init-list-backing-array-contract-mce.C` (the manifestly constant-evaluated
counterparts, diagnosed once each); the narrowing check's contract
diagnostics, for conversions that can narrow, in
`braced-init-narrowing-contract.C` (and its `-quick-enforce`, `-observe` and
`-run` siblings).

## Reproducer

[`gcc-1011-init-list-backing-array-contract.cpp`](gcc-1011-init-list-backing-array-contract.cpp):

```cpp
#include <initializer_list>

struct R {
  int n;
  constexpr int peek (int o) const pre (o < n) { return o; }
};

unsigned g (const R &r)
{
  std::initializer_list<int> l{r.peek (0)};
  return l.size ();
}
```

    $ g++ -std=c++26 -fcontracts -c repro.cpp
    repro.cpp:5:37: error: contract condition is not constant
    repro.cpp:5:37: error: contract condition is not constant

A local object with two elements reports three times: the narrowing check
reports `loc.peek (0)` and `loc.peek (1)`, and the backing array's
evaluation reports `peek (0)` once more (the same assertion again in one
evaluation is one violation):

```cpp
unsigned h ()
{
  R loc{2};
  std::initializer_list<int> l{loc.peek (0), loc.peek (1)};
  return l.size ();
}
```

The narrowing check reports on its own, with no temporary
([`gcc-1011-narrowing-check.cpp`](gcc-1011-narrowing-check.cpp)):
`long x{r.peek (0)};`, `int{r.peek (0)}` and `char x{r.peek (0)}` in a
function are rejected (once), where `long x = r.peek (0);` is accepted.
Clang accepts all but `char x{...}`, which it rejects as narrowing a
non-constant expression.

## Analysis

Confirmed with gdb on a checking build (2026-11-25): the reproducer is
evaluated twice, each evaluation completing apart from the predicate and
then repeated to diagnose it.

1. `check_narrowing` (`gcc/cp/typeck2.cc`), for the conversion of the list
   element `r.peek (0)` to `int`, folds it with
   `fold_non_dependent_expr (init, complain, /*manifest*/true)` -- since
   `1595fe44e11` (2021, "This context is manifestly
   constant-evaluated").
2. `set_up_extended_ref_temp` (`gcc/cp/call.cc`), creating the backing
   array, evaluates its initializer with
   `maybe_constant_init (expr, var, /*manifestly_const_eval=*/true)`, to
   decide whether the array can be statically initialized.

Both are trials: their result decides only whether the source is a
constant (for narrowing) or whether the temporary is initialized
statically.  Neither makes `l`'s initialization manifestly
constant-evaluated: `l` is an automatic, non-`constexpr` variable, not
potentially-constant, so a failed trial should only leave the array to
run-time initialization, where the precondition is evaluated
([basic.contract.eval]: a contract violation is ill-formed only in a
manifestly constant-evaluated context).  The two report locations differ
(the call and the backing array's initializer), so nothing deduplicates
them.

`store_init_value` (`gcc/cp/typeck2.cc`) evaluates a variable's own
initializer as manifestly constant-evaluated only if the variable is
potentially-constant (`decl_maybe_constant_var_p`: `constexpr`, a
reference, or a `const` integer) or static.  The same rule decides when a
temporary's initialization is: `const int &x = r.peek (0);` (a reference)
and `static std::initializer_list<int> l{...}` are diagnosed, as
`const int x = r.peek (0);` is (M7), but an automatic `std::initializer_list`
and an automatic aggregate with a reference member (`S s{r.peek (0)};`) are
not.

## Fix here

Contracts-local, in `3610-constexpr-contract-evaluation`: a
`contract_trial_sentinel` marks an outermost constant evaluation as a
trial, and `cxx_eval_outermost_constant_expr` treats the contract violations
a trial records without diagnosing them.

* `set_up_extended_ref_temp`: unless `decl_maybe_constant_var_p (decl)`
  or the temporary is static, a contract violation makes the evaluation not
  constant, as in an evaluation that is not manifestly constant-evaluated
  (GCC-1012's rule): the temporary is initialized at run time.
* `check_narrowing`: for a conversion that cannot narrow whatever the
  source's value (the same type, widening, every element of an
  `std::initializer_list<int>`, an aggregate's `int` member), nothing is
  diagnosed (`contract_trial::quiet`): the check needs no value, and where
  the construct is manifestly constant-evaluated it is evaluated, and
  diagnosed, on its own.  That is what fixes the narrowing half of this bug:
  `long x{r.peek (0)};` and `int{r.peek (0)}` are accepted.  For a
  conversion that can narrow, a contract never makes the source non-constant
  (`contract_trial::constant`): a source whose only non-constant part is a
  contract predicate is a constant, its value decides whether the conversion
  narrows, and the contract violation is diagnosed as for an array bound -- an
  error under enforce or quick_enforce, a warning under observe, once.  So
  `char x{r.peek (0)};` in a function is a contract error (not a narrowing
  error), and a value that does not fit is a narrowing error as well.  Where
  the construct is manifestly constant-evaluated too (`constexpr char
  x{c.peek (5)};`, a template argument, a `const` or `static` local), its own
  evaluation reaches the same call, and a violation the narrowing check
  reported is not reported again; `constexpr char x{c.peek (5)};` and
  `X<long{c.peek (5)}>`, reported twice before, are reported once.

Neither evaluation's `manifestly_const_eval` changes, so
`std::is_constant_evaluated ()` is unaffected.  The alternative -- evaluate
the temporary's initializer as manifestly constant-evaluated only for a
potentially-constant or static extending declaration -- would change it:
in `std::initializer_list<int> l{std::is_constant_evaluated () ? 1 : 2};`
and `S s{std::is_constant_evaluated () ? 1 : 2};` in a function, GCC
(16.2.0 and trunk) yields 1, Clang 2.

For comparison, stock trunk (`17.0.0 20261123`) diagnoses the narrowing
check's evaluation of every braced source, including those whose conversion
cannot narrow, and under observe reports a manifestly constant-evaluated
construct two to four times; under enforce it reports none of the
manifestly constant-evaluated cases of `braced-init-narrowing-contract.C`
nor its `const` and `static` locals, and gives no narrowing error for a
value that does not fit (measured 2026-11-25).  Clang rejects `char x{r.peek
(0)};` as narrowing a non-constant expression.
