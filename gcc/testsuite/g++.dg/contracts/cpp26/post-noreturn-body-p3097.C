// post-noreturn-body.C under -fcontracts-p3097, with virtual functions
// whose bodies never return: called directly and through a base, so that
// P3097's interface checks are generated too.
//
// Mirror: clang/test/Contracts/post-noreturn-body.cpp in the
// llvm_llvm-project fork, and codegen/post_noreturn_body in the
// edgcpp_compiler fork.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3097 -fcontract-evaluation-semantic=enforce -O0" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }
// The included flow_off has no return statement.
// { dg-prune-output "no return statement" }

struct B
{
  virtual int loop () post (true) { while (true) {} }
  virtual void loop_void () post (true) { while (true) {} }
  virtual int raise () post (r: r > 0) { throw 10; }
  virtual void raise_void () post (false) { throw 20; }
};

struct D : B
{
  int loop () override post (false) { while (true) {} }
  void loop_void () override post (false) { while (true) {} }
  int raise () override post (r: r < 0) { throw 100; }
  void raise_void () override post (false) { throw 200; }
};

int
post_noreturn_virtual ()
{
  extern volatile bool never;
  D d;
  B b;
  B *pd = &d;
  B *pb = &b;
  if (never)
    {
      pd->loop ();
      pd->loop_void ();
      d.loop ();
      pb->loop ();
    }
  int caught = 0;
  try { pd->raise (); } catch (int i) { caught += i; }
  try { pd->raise_void (); } catch (int i) { caught += i; }
  try { pb->raise (); } catch (int i) { caught += i; }
  try { pb->raise_void (); } catch (int i) { caught += i; }
  try { d.raise (); } catch (int i) { caught += i; }
  return caught - (100 + 200 + 10 + 20 + 100);
}

#define POST_NORETURN_EXTRA post_noreturn_virtual
#include "post-noreturn-body.C"
