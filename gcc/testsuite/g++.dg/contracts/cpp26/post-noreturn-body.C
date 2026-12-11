// A function with a postcondition whose body never returns -- an infinite
// loop, or a throw -- compiles, and the postcondition is never evaluated:
// a function returning int (with and without a result name) as well as one
// returning void.  The throwing ones are called and the exception caught.
// A result-named postcondition on a body that flows off the end without
// returning a value (emitted, never called), and on class returns, in a
// register and through a hidden return pointer, whose body is a
// [[noreturn]] call (called; the callee throws).
// post-noreturn-body-O2.C is this test at -O2; the P3097 variants add
// virtual functions.
//
// Mirror: clang/test/Contracts/post-noreturn-body.cpp in the
// llvm_llvm-project fork, and codegen/post_noreturn_body in the
// edgcpp_compiler fork.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -O0" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

int loop_int () post (true) { while (true) {} }
int loop_int_named () post (r: r > 0) { while (true) {} }
void loop_void () post (true) { while (true) {} }
int loop_int_for () post (false) { for (;;) {} }

int throw_int () post (true) { throw 1; }
int throw_int_named () post (r: r > 0) { throw 2; }
void throw_void () post (false) { throw 3; }
int throw_int_false () post (false) { throw 4; }

template <typename T>
T loop_tmpl () post (true) { while (true) {} }
template <typename T>
T throw_tmpl () post (false) { throw 5; }

auto loop_lambda = [] () -> int post (true) { while (true) {} };
auto throw_lambda = [] () -> int post (false) { throw 6; };

[[noreturn]] void die (int i) { throw i; }

int flow_off () post (r: true) { }	// { dg-warning "no return statement" }

struct Small { int a; };
Small small_die () post (r: r.a > 0) { die (7); }

struct Big { Big () : a (0) {} ~Big () {} int a; };
Big big_die () post (r: r.a > 0) { die (8); }

/* Referenced, so that each is emitted, but never called.  */
volatile bool never = false;

#ifndef POST_NORETURN_EXTRA
#define POST_NORETURN_EXTRA() 0
#endif

int
main ()
{
  if (never)
    {
      loop_int ();
      loop_int_named ();
      loop_void ();
      loop_int_for ();
      loop_tmpl<int> ();
      loop_lambda ();
      flow_off ();
    }

  int caught = 0;
  try { throw_int (); } catch (int i) { caught += i; }
  try { throw_int_named (); } catch (int i) { caught += i; }
  try { throw_void (); } catch (int i) { caught += i; }
  try { throw_int_false (); } catch (int i) { caught += i; }
  try { throw_tmpl<int> (); } catch (int i) { caught += i; }
  try { throw_lambda (); } catch (int i) { caught += i; }
  try { small_die (); } catch (int i) { caught += i; }
  try { big_die (); } catch (int i) { caught += i; }
  if (caught != 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8)
    __builtin_abort ();
  if (POST_NORETURN_EXTRA () != 0)
    __builtin_abort ();
}
