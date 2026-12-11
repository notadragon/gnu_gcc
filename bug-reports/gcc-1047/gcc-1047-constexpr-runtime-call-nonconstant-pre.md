# GCC-1047: a runtime call of a constexpr function whose precondition is not constant is rejected

**Status:** Open (upstream); fixed here
**Resolved by:** not identified (not bisected); the branch's constant
evaluation of contract assertions was reworked in
[46f66456e48f](https://github.com/notadragon/gnu_gcc/commit/46f66456e48f63ea1842f5b9eb94cbccbf42c84b), which also fixed GCC-1011, a
sibling
**Component:** c++ (contracts, constant evaluation)
**Keywords (upstream's):** `c++-contracts`, `c++-lambda`, `rejects-valid`
**Upstream Link:** [PR129406](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=129406)
(filed 2026-12-08 by someone else; correlated by the 2026-12-10 sweep)
**Affects:** measured 2026-12-10 against stock trunk `17.0.0 20261210`
(checking build): both reproducers are rejected with "contract condition is
not constant".  This branch (rebase of 2026-12-10, `c3b85684ac06` base)
compiles both clean.
**Verify cases:** `GCC-1047a`, `GCC-1047b` (compile, `-std=c++26
-fcontracts`).

## Reproducers

[`pr129406-a.C`](pr129406-a.C) -- a `constexpr` function whose precondition
reads a non-constant global, called at run time:

```cpp
int g = 1;
constexpr int f(int x) pre(g > 0) { return x; }
int main() { return f(5); }
```

[`pr129406-b.C`](pr129406-b.C) -- the same through a lambda, whose call
operator is implicitly `constexpr`:

```cpp
int main() {
  int cap = 10;
  auto f = [cap](int x) pre(cap > 0) { return x; };
  return f(5);
}
```

Stock:

```
pr129406-a.C:2:30: error: contract condition is not constant
pr129406-a.C:2:28: error: the value of 'g' is not usable in a constant expression
```

Neither call is manifestly constant-evaluated, so [basic.contract.eval]
gives no licence to diagnose: a precondition that is not a constant
expression only makes a constant evaluation of the call not constant.
