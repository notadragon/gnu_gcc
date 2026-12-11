// When the contract-violation handler exits via an exception from a
// constructor's postcondition, the constructed subobjects -- members (an
// array member's elements too), bases and, for a complete object, virtual
// bases -- are destroyed ([except.ctor]), as when the constructor's body
// throws; for a delegating constructor, the whole object, through its
// destructor.  So are they when it exits from a destructor's precondition:
// the destructor invocations that would follow its body are performed.  A
// function-try-block covers neither: the checks are outside it, so its
// handler does not run.  GCC-1020 (fixed; stock GCC destroyed none of them).
//
// Mirror: clang/test/Contracts/Runnable/handler-throw-structor-subobjects-run.cpp
// in the llvm_llvm-project fork.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

void handle_contract_violation (const std::contracts::contract_violation &)
{
  throw 42;
}

int live = 0;
int dtors = 0;
struct M { M () { ++live; } ~M () { --live; } };
struct B { B () { ++live; } ~B () { --live; } };
struct V { V () { ++live; } ~V () { --live; } };

// Constructor postconditions.
struct C { M m; C () post (false) {} };
struct CA { M m[3]; CA () post (false) {} };
struct CB : B, virtual V { M m; CB () post (false) {} };
// A base subobject: CD's constructor destroys the V it constructed.
struct CD : CB { M m2; CD () {} };
struct CDel
{
  M m;
  CDel (int) {}
  CDel () post (false) : CDel (1) {}
  ~CDel () { ++dtors; }
};
struct CTry
{
  M m;
  CTry () post (false) try {} catch (...) { live = -100; }
};
struct CEarly
{
  M m;
  CEarly (bool b) post (false) { if (b) return; ++live; --live; }
};

// Destructor preconditions.
struct D { M m; ~D () noexcept (false) pre (false) {} };
struct DB : B, virtual V { M m; ~DB () noexcept (false) pre (false) {} };
struct DA { M m[2]; ~DA () noexcept (false) pre (false) {} };
struct DTry
{
  M m;
  ~DTry () noexcept (false) pre (false) try {} catch (...) { live = -100; }
};

template <class T, class... A>
bool check (A... a)
{
  live = 0;
  try { T t (a...); } catch (int) {}
  return live == 0;
}

int main ()
{
  if (!check<C> ())
    __builtin_abort ();
  if (!check<CA> ())
    __builtin_abort ();
  if (!check<CB> ())
    __builtin_abort ();
  if (!check<CD> ())
    __builtin_abort ();
  if (!check<CDel> () || dtors != 1)
    __builtin_abort ();
  if (!check<CTry> ())
    __builtin_abort ();
  if (!check<CEarly> (true) || !check<CEarly> (false))
    __builtin_abort ();
  if (!check<D> ())
    __builtin_abort ();
  if (!check<DB> ())
    __builtin_abort ();
  if (!check<DA> ())
    __builtin_abort ();
  if (!check<DTry> ())
    __builtin_abort ();
}
