// GCC-1021: [[likely]] / [[unlikely]] on an assertion statement are
// ignored with a warning.
//
// Compile: g++ -std=c++26 -fcontracts -fsyntax-only
//              gcc-1021-likely-contract-assert.cpp
// Expected: clean, as for the expression statements (the controls).
// GCC: "attributes at the beginning of statement are ignored" twice.

void g ();

void f (int x)
{
  [[likely]] contract_assert (x > 0);
  if (x) [[unlikely]] contract_assert (x > 1);
  [[likely]] g ();			// control
  if (x) [[unlikely]] g ();		// control
}
