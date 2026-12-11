# GCC-1040: entities local to a constructor or destructor are mangled under C4 / D4, not C1 / D1

**Status:** Open (upstream); open here
**Component:** c++ (mangling)
**Keywords (ours -- upstream sets its own):** `ABI`, `wrong-code`
**Upstream Link:** None found (searched 2026-12-08: Bugzilla quicksearch
for "C4 mangling", "C4 local", "constructor local static mangl", "unified
constructor mangl", "complete object constructor local", "C1 C4 lambda").
PR124864 (a constructor's static local `_ZZN1AC4EvE1p` shown as optimized
out under LTO) and PR115649 (the `C4` constructor in DWARF) mention the
name but not the mangling.  Filing owed.
**Affects:** measured 2026-12-08 in the Space (M2-interop) -- RHEL
`gcc-toolset-13` GCC 13.3.1 and this branch (`17.0.0 20261123`) mangle
`_ZZN1SC4EiE1n`, `_ZZN1SC4EiENKUliE_clEi`, `_ZZN1SD4EvE1d`; this
branch's Clang and EDG's C-generating back end mangle the same entities
`_ZZN1SC1EiE1n`, `_ZZN1SC1EiENKUliE_clEi`, `_ZZN1SD1EvE1d`.  The released
GCC 14-16 trees from Compiler Explorer do not run in the Space (they need
glibc 2.32+, the Space has 2.28); `write_special_name_constructor` and
`write_special_name_destructor` (mangle.cc), which write the `4` for the
abstract maybe-in-charge constructor and destructor that local entities
take as their context, are unchanged from releases/gcc-13.1.0 through
releases/gcc-16.2.0 and this branch.  Not a regression.  This branch
behaves as stock.
**Verify cases:** `GCC-1040` (setup: `abi-names.cpp` with `-c`; then run,
`-std=c++20 abi-names.o`).
**Tests (this branch):** XFAIL watch
`g++.dg/contracts/cpp26/open-bug-ctor-local-complete-object.C`
(scan-assembler for the C1 / D1 names of a constructor's contract closure,
body lambda and static, and a destructor's static; scan-assembler-not for
C4 / D4).  `contract-lambda-mangling-member.C` pins today's C4 names.

## Reproducer

[`gcc-1040-ctor-local-complete-object.cpp`](gcc-1040-ctor-local-complete-object.cpp)
and [`abi-names.cpp`](abi-names.cpp), no contracts:

```cpp
// gcc-1040-ctor-local-complete-object.cpp
extern "C" int printf(const char *, ...);
int abi_sum();

struct S {
  S() {
    static int n;                       // _ZZN1SC1EvE1n
    ++n;
    [] { static int m; ++m; }();        // _ZZZN1SC1EvENKUlvE_clEvE1m
  }
  ~S() { static int d; ++d; }           // _ZZN1SD1EvE1d
};

int main() {
  { S s; }
  printf("%d\n", abi_sum());
  return 0;
}

// abi-names.cpp
extern int ctor_n __asm__("_ZZN1SC1EvE1n");
extern int lambda_m __asm__("_ZZZN1SC1EvENKUlvE_clEvE1m");
extern int dtor_d __asm__("_ZZN1SD1EvE1d");

int abi_sum() { return ctor_n + lambda_m + dtor_d; }
```

```
g++ -std=c++20 -c abi-names.cpp -o abi-names.o
g++ -std=c++20 gcc-1040-ctor-local-complete-object.cpp abi-names.o
```

With Clang (both files) it links and prints 3.  GCC fails to link: it
defines `_ZZN1SC4EvE1n`, `_ZZZN1SC4EvENKUlvE_clEvE1m` and
`_ZZN1SD4EvE1d`.  The ABI names are referenced from a second translation
unit: with the `asm` declarations in the same file as `S`, Clang's link
failed too (measured 2026-12-08), so a single-file reproducer cannot tell
the two compilers apart.

The Itanium C++ ABI, 5.1.7 (Scope Encoding), after the `<local-name>`
productions: "For entities in constructors and destructors, the mangling
of the complete object constructor or destructor is used as the base
function name, i.e. the C1 or D1 version.  This yields mangled names that
are consistent across the versions."  Its example names a local class's
constructor `_ZZ1gvEN1SC1Ev` and a string literal in it
`_ZZZ1gvEN1SC1EvEs`.

## Consequence

A constructor's or destructor's static locals, lambdas (and their static
locals), local classes and string literals get one name from GCC and
another from Clang (and EDG).  An inline constructor compiled by both into
one program then has two copies of each such static, and both are used
whenever the translation units do not end up calling one shared
out-of-line constructor: when each inlines its own (-O2, measured GCC with
Clang, GCC with EDG's C back end), or when they call different constructor
symbols (-O0, measured: Clang's objects call `C2` for a class without
virtual bases, g++'s `C1`).  GCC and Clang both at -O0 happened to share
one constructor and one copy (notadragon_wg21
`src/projects/p3850impl/interoptest/mangling/`, M2-interop).  C++26 contract
assertions add a new case: the closure types of a constructor's
precondition, `_ZZN1SC4EiEc_NKUliE_clEi` from GCC against
`_ZZN1SC1EiEc_NKUliE_clEi` from Clang.

## Where it goes wrong

`write_local_name` (mangle.cc) writes the encoding of the entity's
function context.  For a constructor or destructor that context is the
abstract, maybe-in-charge function the front end parses (the clones C1,
C2 and the deleting destructor are made from it later), and
`write_special_name_constructor` / `write_special_name_destructor` write
`4` for it ("the old-style [unified] constructor").  The ABI rule asks for
the complete-object variant in that position.

## How it was found

notadragon_wg21 M2-interop (DECISIONS.md E293), comparing the names GCC,
Clang and EDG give the closure types of contract specifiers (the
`Ec` scope); the same difference shows for every constructor-local
entity, with or without contracts.
