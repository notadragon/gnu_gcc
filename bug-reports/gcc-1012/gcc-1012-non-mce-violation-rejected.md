# GCC-1012: a contract violation in a constexpr call folded outside manifestly constant evaluation is diagnosed (rejects valid under enforce)

**Status:** Fixed here (upstream only)
**Resolved by:** [46f66456e48f](https://github.com/notadragon/gnu_gcc/commit/46f66456e48f63ea1842f5b9eb94cbccbf42c84b)
**Component:** c++ (constant evaluation of contract assertions)
**Keywords (ours -- upstream sets its own):** `rejects-valid`
**Upstream Link:** None found (searched 2026-11-25: Bugzilla summaries
containing `contract`, and the `c++-contracts` keyword, filed since
2026-11-12) -- filing owed.  Upstream's own `callerside-checks/ctor.C` and
`basic.contract.eval.p17-SMF{2,-pre,-post}.C` expect this diagnostic under
`-fimplicit-constexpr` (`target implicit_constexpr`).
**Affects:** a regression from r17-6180-g5d4c555d8b7 (`5d4c555d8b7`,
2026-11-11, "c++/contracts: rework constexpr handling", PR119497).
Measured 2026-11-25 with the stock compilers in `~/repos/compilers`:
`16.2.0` and the local trunk `17.0.0 20260922` accept both reproducers;
the trunk nightly `17.0.0 20261123` (`4cb25d3a3d6`) rejects both under
enforce (the default) and quick_enforce ("contract predicate is false in
constant expression", one error for the never-called form, three for
the other, `g2`'s call reported twice), warns the same under observe,
and is silent under ignore.  All four reject `constexpr int k = c (1);`
(a manifestly constant-evaluated violation), so the older compilers do
check contracts in constant evaluation.  This branch accepts both, and
under enforce `int x = f (0);` terminates at run time, as 16.2.0's
build of the same program does.
**Verify cases:** `GCC-1012a` (the local variable and the return value)
and `GCC-1012b` (the never-called function), both syntax,
`-std=c++26 -fcontracts`.
**Positive tests:** the `auto_nonconst` cells of
`g++.dg/contracts/cpp26/matrix-notional-*.C` (a non-const automatic
local, not manifestly constant-evaluated: no diagnostic); upstream's
`basic.contract.eval.p17-SMF{2,-pre,-post}.C` and
`callerside-checks/ctor.C`, whose `target implicit_constexpr` expectation
of this diagnostic is a `dg-bogus` here, and their `-implicit-constexpr.C`
variants, which run them with `-fimplicit-constexpr` (each fails on the
stock nightly with this diagnostic as an excess warning or error).

## Reproducers

[`gcc-1012-never-called.cpp`](gcc-1012-never-called.cpp), the strongest
form -- `h` is never called, so `c (1)` is never evaluated at all:

```cpp
constexpr int c (int x) pre (x > 5) { return x; }
constexpr int h () { return c (1); }   // never called

int main () { return 0; }
```

    $ LC_ALL=C g++ -std=c++26 -fcontracts -fsyntax-only gcc-1012-never-called.cpp
    gcc-1012-never-called.cpp: In function 'constexpr int h()':
    gcc-1012-never-called.cpp:11:31:   in 'constexpr' expansion of 'c(1)'
    gcc-1012-never-called.cpp:10:32: error: contract predicate is false in constant expression
      * the comparison reduces to '(1 > 5)'

[`gcc-1012-non-mce-violation-rejected.cpp`](gcc-1012-non-mce-violation-rejected.cpp),
the call reached at run time:

```cpp
constexpr int f (int x) pre (x > 0) { return x; }

int g1 () { int x = f (0); return x; }
int g2 () { return f (0) + 1; }
```

    $ LC_ALL=C g++ -std=c++26 -fcontracts -fsyntax-only gcc-1012-non-mce-violation-rejected.cpp
    gcc-1012-non-mce-violation-rejected.cpp: In function 'int g1()':
    gcc-1012-non-mce-violation-rejected.cpp:14:23:   in 'constexpr' expansion of 'f(0)'
    gcc-1012-non-mce-violation-rejected.cpp:12:32: error: contract predicate is false in constant expression
    gcc-1012-non-mce-violation-rejected.cpp: In function 'int g2()':
    gcc-1012-non-mce-violation-rejected.cpp:15:22:   in 'constexpr' expansion of 'f(0)'
    gcc-1012-non-mce-violation-rejected.cpp:12:32: error: contract predicate is false in constant expression
    gcc-1012-non-mce-violation-rejected.cpp:15:22:   in 'constexpr' expansion of 'f(0)'
    gcc-1012-non-mce-violation-rejected.cpp:12:32: error: contract predicate is false in constant expression

(source-line echoes and the `the comparison reduces to` notes of the
second omitted; the notes' bullet is printed as `*` with
`-fdiagnostics-text-art-charset=ascii`).

## Why it is nonconforming

Neither call is manifestly constant-evaluated ([expr.const.defns]): a
variable's initializer is only when the variable is usable in constant
expressions or has constant initialization, and constant initialization
is performed only for variables with static or thread storage duration
([basic.start.static]).  `x` in `g1` is a non-const automatic variable;
`g2`'s and `h`'s calls are ordinary expressions.  [basic.contract.eval]
makes a violation ill-formed only "in a context that is manifestly
constant-evaluated" under a terminating semantic; outside one, a
violation under enforce or quick_enforce terminates the program at run
time, if the call is reached.  Both programs are well-formed and a
conforming implementation must accept them.  Under observe the warning
is not itself nonconforming, but it reports a violation in code that
may never run -- for `h`, code that never does.

The same holds for upstream's four tests that expect the diagnostic:
`X x(-42);` in `main` initializes an automatic variable, so even with
`-fimplicit-constexpr` making `X`'s constructor constexpr, the
initialization is not manifestly constant-evaluated.  The rework's commit
message describes them as "an initialization that is otherwise constant
(p17-SMF*)"; they are otherwise constant, but that makes them neither
constant-initialized nor manifestly constant-evaluated.

## Analysis

Upstream's PR119497 rework (`5d4c555d8b7`) makes
`cxx_eval_outermost_constant_expr` repeat an otherwise constant
evaluation that recorded a contract violation, to diagnose it in its call
context.  The repeat passes `allow_non_constant` false, which makes the
repeated evaluation manifestly constant-evaluated (`mce_true`) whatever
the original was, so a speculative fold of a constexpr call
(`maybe_constant_value`, `mce_unknown` or `mce_false`) reports the
violation as if it were in a manifestly constant-evaluated context.  The
rework's own comment in `cxx_eval_outermost_constant_expr` records the
choice:

    * non-MCE: diagnose in repeated eval, set non-constant so run-time
      violation handler also sees the violation

For a terminating semantic that turns a program that is valid, and
terminates at run time, into an ill-formed one; for a call that is never
evaluated (`h`'s), into an ill-formed one outright.  Nothing before the
rework did this: 16.2.0 and the 20260922 trunk fold the same calls and say
nothing.

## Fix here

`cxx_eval_outermost_constant_expr` repeats the evaluation only when the
original was manifestly constant-evaluated; otherwise it treats the result
as not constant, with no diagnostic, and the predicate is evaluated at run
time (`3610-constexpr-contract-evaluation`).

## Draft upstream report

| Bugzilla field | Value |
|---|---|
| Product | `gcc` |
| Component | `c++` |
| Version | `17.0` |
| Severity | `normal` |
| Known to work | `16.2.0` |
| Known to fail | `17.0` |
| Summary | `[17 Regression] contract violation in a constexpr call that is not manifestly constant-evaluated rejected since r17-6180` |

````
A contract violation found while folding a constexpr call that is not
manifestly constant-evaluated is diagnosed, as an error under the
default (enforce) semantic, so a valid program is rejected -- even when
the call is never evaluated:

  $ cat t.C
  constexpr int c (int x) pre (x > 5) { return x; }
  constexpr int h () { return c (1); }   // never called
  int main () { return 0; }
  $ g++ -std=c++26 -fcontracts -fsyntax-only t.C
  t.C: In function 'constexpr int h()':
  t.C:2:31:   in 'constexpr' expansion of 'c(1)'
  t.C:1:32: error: contract predicate is false in constant expression
    * the comparison reduces to '(1 > 5)'

The same for a call that is reached at run time:

  constexpr int f (int x) pre (x > 0) { return x; }
  int g1 () { int x = f (0); return x; }   // error
  int g2 () { return f (0) + 1; }          // error, reported twice

Both are rejected the same way under quick_enforce and warned about
under observe.  GCC 16.2 accepts both, as does trunk from 2026-09-22;
trunk 20261123 rejects them.

Neither call is manifestly constant-evaluated: h's and g2's calls are
ordinary expressions, and x in g1 is a non-const automatic variable,
which has no constant initialization ([basic.start.static]) and so is
not covered by [expr.const.defns].  [basic.contract.eval] makes a
violation ill-formed only "in a context that is manifestly
constant-evaluated"; otherwise, under enforce, the program terminates at
run time if the call is reached.  So both programs are well-formed.

It started with r17-6180-g5d4c555d8b7 (PR119497, "c++/contracts: rework
constexpr handling").  cxx_eval_outermost_constant_expr now repeats an
otherwise constant evaluation that recorded a contract violation, to
diagnose it in its call context, and the repeat passes
allow_non_constant false, which makes it manifestly constant-evaluated
whatever the original evaluation was.  The comment there says so:

    * non-MCE: diagnose in repeated eval, set non-constant so run-time
      violation handler also sees the violation

Marking the result non-constant is enough for the run-time check to
happen; the diagnostic should not be emitted for a non-MCE evaluation.

The same commit added the diagnostic as an expectation, under
{ target implicit_constexpr }, to
  g++.dg/contracts/cpp26/basic.contract.eval.p17-SMF2.C
  g++.dg/contracts/cpp26/basic.contract.eval.p17-SMF-pre.C
  g++.dg/contracts/cpp26/basic.contract.eval.p17-SMF-post.C
  g++.dg/contracts/cpp26/callerside-checks/ctor.C
(a dg-warning in the first three, a dg-error in ctor.C).  Each has
X x(-42); in main, an automatic variable, so with -fimplicit-constexpr
its initialization is otherwise constant but still not manifestly
constant-evaluated, and those expectations are of this bug.  Nothing
runs them with -fimplicit-constexpr by default, so it went unnoticed.
````
