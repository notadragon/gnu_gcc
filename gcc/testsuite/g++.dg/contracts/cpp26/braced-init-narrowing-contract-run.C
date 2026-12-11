// The observe case of braced-init-narrowing-contract.C, run: the narrowing
// check warns once for each source whose only non-constant part is a
// contract predicate and judges it on its value, which fits.  The variables
// initialized are automatic, so their initialization is not manifestly
// constant-evaluated: the preconditions are evaluated again at run time, the
// handler is called for each violation, and execution continues with the
// value.  The constexpr variable's initializer is manifestly
// constant-evaluated: it warns once and is not checked at run time.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }
// { dg-prune-output "in 'constexpr' expansion of" }

#include <contracts>

int violations;

void
handle_contract_violation (const std::contracts::contract_violation &)
{
  ++violations;
}

struct R { int n; };

constexpr int nc (const R &r, int o) pre (o < r.n) { return o; }
constexpr int f (int o) pre (o < 1) { return o; }
constexpr int g (int o) pre (o < 1) { return o; }
// { dg-regexp {[^\n]*braced-init-narrowing-contract-run\.C:26:[0-9]+: warning: contract condition is not constant\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract-run\.C:27:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*braced-init-narrowing-contract-run\.C:28:[0-9]+: warning: contract predicate is false in constant expression\n} }

constexpr char m{g (5)};

[[gnu::noipa]] char
use_nc (const R &r)
{
  char x{nc (r, 3)};
  return x;
}

[[gnu::noipa]] char
use_f ()
{
  char x{f (5)};
  return x;
}

int
main ()
{
  R big{10}, zero{0};
  if (use_nc (big) != 3 || violations != 0)
    __builtin_abort ();
  if (use_nc (zero) != 3 || violations != 1)
    __builtin_abort ();
  if (use_f () != 5 || violations != 2)
    __builtin_abort ();
  if (m != 5 || violations != 2)
    __builtin_abort ();
}
