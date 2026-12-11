# GCC-1008: a name before `::` that finds a non-class type alias is accepted

**Status:** Open (upstream); open here
**Component:** c++ (name lookup)
**Keywords (ours -- upstream sets its own):** `accepts-invalid`
**Upstream Link:** [PR66900](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=66900)
(NEW since 2015, filed by someone else; see also PR26950, the enumeration
form in C++03)
**Affects:** measured 2026-11-18 -- stock 13.4.0, 14.4.0, 15.3.0, 16.1.0,
16.2.0 and trunk `17.0.0 20261110` accept the reproducer; Clang 18 through
trunk reject it ("'scl' (aka 'int') is not a class, namespace, or
enumeration").  This branch accepts it too.
**Verify cases:** `GCC-1008` (syntax, `-std=c++23`).
**Tests (this branch):** XFAIL watch test, struct `E1` in
`g++.dg/contracts/cpp26/p4451-r1-edges.C` (and its `-p3400` / `-both`
variants): `pre<scl::enforced>` on a member function, where a later
member `using scl = int;` hides the namespace alias
`scl = std::contracts::controls`.

## Reproducer

[`gcc-1008-type-alias-hides-namespace-before-scope.cpp`](gcc-1008-type-alias-hides-namespace-before-scope.cpp):

```cpp
namespace N { int x; }
namespace scl = N;

int f()
{
  using scl = int;  // hides the namespace alias in this block
  return scl::x;    // accepted; must be an error (`scl` is `int`)
}

struct S
{
  int g() { return scl::x; }  // accepted; complete-class context
                              // finds the member alias below
  using scl = int;
};
```

[basic.lookup.qual.general] p1: lookup of the name preceding `::`
considers only namespaces, types, and templates whose specializations are
types; if the name found does not designate a namespace or a class,
enumeration, or dependent type, the program is ill-formed.  Both lookups
of `scl` find the type alias `scl = int`, which hides the namespace alias,
so both uses are ill-formed.  GCC instead skips the non-class type and
continues to the namespace alias, accepting both.

## How it was found

Implementing D4451R1 (the label is any id-expression that ordinary lookup
resolves to the library's declaration, since P4451R2
`std::contracts::controls::enforced`), Clang
rejects `pre<scl::enforced>` in a member function when a later member
`using scl = int;` hides the namespace alias; GCC accepts it.  The
difference is this stock lookup behaviour, not the contracts code: the
reproducer above has no contracts at all.  The EDG front end in GNU mode
matches GCC.

## Upstream

PR66900 has the same shape (`typedef int N;` hiding `namespace N`, then
`N::j`) and is confirmed (NEW, keyword `accepts-invalid`).  Nothing to
file; a comment adding the complete-class-context form is optional and the
user's call.
