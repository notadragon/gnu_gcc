// A destructor's precondition is checked once the destructor has begun, so
// the vtable pointer already names the destructor's own class
// ([class.cdtor]): a virtual call made through a reference to the object --
// which the compiler cannot resolve statically -- reaches that class's final
// overrider, for an empty body, a non-empty body and a function-try-block.
// The function-try-block's handler does not see a violation either: the
// precondition is outside it.  dtor-pre-virtual-call-own-overrider.C makes
// the call on `this' directly.
//
// Mirror: clang/test/Contracts/Runnable/dtor-pre-virtual-call-vptr-run.cpp
// in the llvm_llvm-project fork.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

struct P;
[[gnu::noipa]] int id_of (const P &p);
struct P
{
  virtual int id () const { return 1; }
  ~P () pre (id_of (*this) == 1) {}
};
int id_of (const P &p) { return p.id (); }
struct D : P { int id () const override { return 2; } };

struct PB;
[[gnu::noipa]] int id_of (const PB &p);
struct PB
{
  virtual int id () const { return 1; }
  ~PB () pre (id_of (*this) == 1) { __asm__ volatile (""); }
};
int id_of (const PB &p) { return p.id (); }
struct DB : PB { int id () const override { return 2; } };

int handled;
struct PT;
[[gnu::noipa]] int id_of (const PT &p);
struct PT
{
  virtual int id () const { return 1; }
  ~PT () pre (id_of (*this) == 1) try {} catch (...) { ++handled; }
};
int id_of (const PT &p) { return p.id (); }
struct DT : PT { int id () const override { return 2; } };

int main ()
{
  { D d; }
  { DB d; }
  { DT d; }
  if (violations != 0 || handled != 0)
    __builtin_abort ();
}
