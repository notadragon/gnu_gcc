// GCC-1020: a violation handler throwing out of a constructor's
// postcondition, or out of a destructor's precondition, leaves the member
// subobject undestroyed.
//
// Compile: g++ -std=c++26 -fcontracts -fcontract-evaluation-semantic=observe
//              gcc-1020-contract-throw-subobjects.cpp -lstdc++exp
// Expected output: "3"
// GCC: "1" (only the control B destroys its member).

#include <contracts>
#include <cstdio>

int mdtor;
struct M { ~M () { ++mdtor; } };
void handle_contract_violation (const std::contracts::contract_violation &)
{ throw 1; }

struct C { M m; C () post (false) {} };
struct D { M m; ~D () noexcept (false) pre (false) {} };
struct B { M m; B () { throw 1; } };	// control

int main ()
{
  try { C c; } catch (int) {}
  try { D d; } catch (int) {}
  try { B b; } catch (int) {}
  std::printf ("%d\n", mdtor);
}
