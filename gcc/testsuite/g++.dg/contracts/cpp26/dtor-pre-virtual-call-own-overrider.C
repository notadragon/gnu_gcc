// A virtual call in the precondition of a destructor, or in the
// postcondition of a constructor, of a base class resolves to that class's
// own final overrider ([class.cdtor]): the precondition is evaluated before
// the object's dynamic type reverts to the base, but the call must already
// see the base, and the postcondition after the derived class's
// constructor has not yet begun.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the destructor's precondition saw the derived overrider.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

struct P
{
  virtual int id () const { return 1; }
  ~P () pre (id () == 1) {}
};
struct D : P { int id () const override { return 2; } };

struct Q
{
  virtual int id () const { return 1; }
  Q () post (id () == 1) {}
};
struct E : Q { int id () const override { return 2; } };

int main ()
{
  { D d; }
  { E e; }
  if (violations != 0)
    __builtin_abort ();
}
