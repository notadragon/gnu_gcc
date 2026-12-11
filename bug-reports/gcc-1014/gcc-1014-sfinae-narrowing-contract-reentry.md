# GCC-1014: a contract violation in a SFINAE narrowing check ICEs ("error reporting routines re-entered")

**Status:** Fixed here (upstream only)
**Resolved by:** [46f66456e48f](https://github.com/notadragon/gnu_gcc/commit/46f66456e48f63ea1842f5b9eb94cbccbf42c84b)
**Component:** c++ (constant evaluation of contract assertions)
**Keywords (ours -- upstream sets its own):** `ice-on-valid-code`
**Upstream Link:** none found (searched 2026-11-25: Bugzilla REST
quicksearch for `contract re-entered`, `contracts check_narrowing`,
`check_for_failed_contracts`, `contract narrowing SFINAE`, `"error
reporting routines re-entered" contract`; every c++ summary containing
`contract` filed since 2026-05-01; every summary containing `re-entered`
filed since 2026-05-01; comments containing `check_for_failed_contracts`,
and containing both `dump_template_bindings` and `check_narrowing` since
2026-01-01).  The nearest, PR125678 (re-entry through
`tsubst_lambda_expr`), PR126097 (`-Wpacked`) and the resolved PR123451 and
PR124397, are other re-entry paths.  Filing is the user's.
**Affects:** a trunk regression since 16.2.  Measured 2026-11-25 with the
stock compilers in `~/repos/compilers` and the local trunk mirror:
`16.1.0` and `16.2.0` report the violation once and do not ICE; the local
trunk `17.0.0 20260922` and the nightly `17.0.0 20261123` (`4cb25d3a3d6`)
report it four times and then ICE, under enforce (the default),
quick_enforce and observe (warnings, then the ICE); ignore is clean.  The
bisect range is between 16.2.0 and 20260922 (not done).  It is not GCC-1012's
r17-6180 (2026-11-11), which postdates 20260922.  This branch reports
once and does not ICE.
**Verify case:** `GCC-1014`, syntax, `-std=c++26 -fcontracts`
(stock `ice[4]`, branch `error[1]`).
**Positive tests:** `g++.dg/contracts/cpp26/sfinae-narrowing-contract-reentry.C`
and its `-quick-enforce`, `-observe` and `-ignore` variants: no ICE, the
first overload is chosen (the fallback is deleted), and exactly one report
under an evaluating semantic (E226 (a): a contract violation in a SFINAE
context is reported once and substitution succeeds).  The other immediate
contexts, and declaration-only substitution, are
`sfinae-contract-report*.C`.

## Reproducer

[`gcc-1014-sfinae-narrowing-contract-reentry.cpp`](gcc-1014-sfinae-narrowing-contract-reentry.cpp):

```cpp
constexpr int fs (int v) pre (v < 5) { return v; }
template <class T> int t (decltype (T{fs (5)}) *) { return 1; }
template <class T> int t (...) { return 2; }
int x = t<char> (nullptr);
```

    $ LC_ALL=C g++ -std=c++26 -fcontracts -fsyntax-only gcc-1014-sfinae-narrowing-contract-reentry.cpp
    gcc-1014-sfinae-narrowing-contract-reentry.cpp:8:33: error: contract predicate is false in constant expression
    gcc-1014-sfinae-narrowing-contract-reentry.cpp:8:33: error: contract predicate is false in constant expression
    gcc-1014-sfinae-narrowing-contract-reentry.cpp:8:33: error: contract predicate is false in constant expression
    gcc-1014-sfinae-narrowing-contract-reentry.cpp:8:33: error: contract predicate is false in constant expression
    internal compiler error: error reporting routines re-entered.

(context lines omitted).  The local trunk build (`-g`) gives the stack:

    emit_diagnostic
    check_for_failed_contracts          constexpr.cc:11494
    cxx_eval_outermost_constant_expr    constexpr.cc:11822
    maybe_constant_value                constexpr.cc:12072
    check_narrowing                     typeck2.cc:1240
    finish_compound_literal             semantics.cc:4001
    tsubst_expr / tsubst                pt.cc:23074, 18096
    dump_template_bindings              error.cc:625
    dump_substitution                   error.cc:1894, 1972
    dump_function_decl / decl_to_string / cp_printer
    pp_format ...

## Analysis

The narrowing check of the braced initializer `T{fs (5)}` folds the source
through `maybe_constant_value`.  Stock's `cxx_eval_outermost_constant_expr`
diagnoses a contract violation it records (`check_for_failed_contracts`)
whatever the caller's `complain`, so a check made in a substitution that
must not complain still emits the error.  The ICE comes from printing one of
those errors.  Its "In instantiation of ... [with T = char; decltype
(T{fs(5)}) = char]" context is produced by `dump_template_bindings`, which
re-substitutes the `decltype` to print its value.  That re-runs the
narrowing check, which emits a contract diagnostic while the first is still
being formatted, and the diagnostic machinery aborts on re-entry.

This program is valid (or, under a terminating semantic, a diagnosable
violation in a constant evaluation); either way the compiler must not
crash.

## Fix here

On this branch the narrowing check's evaluation reports a contract violation
by M9's rules whether or not it complains, so the substitution reports it
(E226 (a)), once: a violation found in a substitution or an instantiation is
keyed by the template and its arguments, so the re-substitution for the
definition's instantiation does not report it again, and nothing is
reported while another diagnostic is being emitted, so the re-substitution
made to print the template bindings emits nothing from inside the
diagnostic (`check_for_failed_contracts`, constexpr.cc).

It was found by X0's matrix probe of stock trunk (2026-11-25) and recorded
with a regression test; the guard against reporting from inside a
diagnostic came with E226 (a)'s implementation (S1-GCC).
