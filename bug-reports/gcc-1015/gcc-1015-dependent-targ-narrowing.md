# GCC-1015: a value-dependent non-type template argument that narrows once substituted is accepted

**Status:** Open (upstream); open here
**Component:** c++ (templates)
**Keywords (ours -- upstream sets its own):** `accepts-invalid`, `rejects-valid`
**Upstream Link:** None found (searched 2026-11-25) -- filing owed.
PR57891 (FIXED 2018) is the non-dependent form (`XC<1004>`, now a
narrowing error) and its duplicates PR60715, PR70500, PR86237 and PR86596
are closed with it; PR105808 (UNCONFIRMED) is about deduction of a
template parameter's value, not this.
**Affects:** measured 2026-11-25 -- stock 13.4.0, 14.4.0 (`-std=c++20`),
15.3.0, 16.1.0, 16.2.0 and trunk `17.0.0 20261123` choose the first
candidate in both cases of the reproducer; Clang 18 and 22 choose the
fallback.  Not a regression.  This branch behaves as stock.
**Verify cases:** `GCC-1015` (syntax, `-std=c++20`).
**Tests (this branch):** XFAIL watch, the `targ_nofit` case in
`g++.dg/contracts/cpp26/sfinae-contract-report.C` (and its
`-quick-enforce`, `-observe`, `-ignore` variants):
`static_assert (sizeof (targ_nofit<char> (nullptr)) == sizeof (F))` with
`dg-bogus "static assertion failed" "GCC-1015" { xfail *-*-* }`.

## Reproducer

[`gcc-1015-dependent-targ-narrowing.cpp`](gcc-1015-dependent-targ-narrowing.cpp),
no contracts:

```cpp
constexpr int g (int v) { return v; }
struct P { char c[1]; };
struct F { char c[2]; };
template <char> struct XC {};

template <class T> P a (XC<sizeof (T) + 1003> *);
template <class T> F a (...);
static_assert (sizeof (a<char> (nullptr)) == sizeof (F), "a");    // fails

template <class T> P b (XC<g (sizeof (T) + 1003)> *);
template <class T> F b (...);
static_assert (sizeof (b<char> (nullptr)) == sizeof (F), "b");    // fails

// control: a braced initializer's narrowing does fail the substitution
template <class T> P c (decltype (char{g (sizeof (T) + 1003)}) *);
template <class T> F c (...);
static_assert (sizeof (c<char> (nullptr)) == sizeof (F), "c");    // holds
```

A template argument for a non-type template parameter is a converted
constant expression of the parameter's type ([temp.arg.nontype]/1), and a
converted constant expression allows no narrowing conversion
([expr.const]).  1004 does not fit `char`, so for `T = char` the argument
is invalid in the immediate context, the substitution fails, and the
fallback is chosen.  GCC instead forms `XC<(char) 1004>` and chooses the
first candidate.

The same holds outside SFINAE, where it is accepts-invalid:

```cpp
template <char> struct XC {};
template <class T> XC<sizeof (T) + 1003> *y ();
int z = sizeof (y<char> ());   // accepted; Clang: "non-type template
                               // argument evaluates to 1004, which cannot
                               // be narrowed to type 'char'"
```

## Where it goes wrong

At the template's definition the argument is value-dependent.
`convert_nontype_argument` (pt.cc) converts it with
`build_converted_constant_expr`, whose `check_narrowing` (typeck2.cc)
returns early for an instantiation-dependent source ("Don't emit bogus
warnings with e.g. value-dependent trees"), and the conversion is kept as
an ordinary conversion to `char` rather than an `IMPLICIT_CONV_EXPR`
marked `IMPLICIT_CONV_EXPR_NONTYPE_ARG` (which `tsubst_expr` would convert
again with `convert_nontype_argument_maybe_dependent`).  Substitution then
folds `(char) (sizeof (char) + 1003)`, and the second conversion, `char`
to `char`, cannot narrow: `check_narrowing` never sees an `int` source
with a known value (measured under gdb on a checking build: it is called
once, at the definition, and not during the substitution).

## How it was found

Adding Clang's `targ_nofit` shape (S1-Clang) to GCC's E226 tests: with a
precondition on the called function, GCC chose the same candidate under
every semantic (so the contracts work is consistent), but the first one,
where Clang and the standard choose the fallback.  Without contracts the
choice is the same, so this is stock.

## Draft upstream report

**Summary:** Value-dependent non-type template argument that narrows after
substitution is accepted (no SFINAE, no diagnostic)

**Component:** c++ -- **Version:** 17.0 (trunk 20261123); also 13 through
16 -- **Keywords:** accepts-invalid

Testcase (`-std=c++20`):

```cpp
template <char> struct XC {};
struct P { char c[1]; };
struct F { char c[2]; };

template <class T> P a (XC<sizeof (T) + 1003> *);
template <class T> F a (...);
static_assert (sizeof (a<char> (nullptr)) == sizeof (F));

template <class T> XC<sizeof (T) + 1003> *y ();
int z = sizeof (y<char> ());
```

The static_assert fails: deduction for the first `a` succeeds although its
parameter type would be `XC<1004>`, and 1004 cannot be converted to `char`
in a converted constant expression ([temp.arg.nontype]/1, [expr.const]).
The use of `y<char>` should likewise be rejected; it is accepted.  Clang
chooses the second `a` and rejects `y<char>` ("non-type template argument
evaluates to 1004, which cannot be narrowed to type 'char'").  The
non-dependent `XC<1004>` is rejected (PR57891).
