// GCC-1041: with caller-side checking, a temporary in the precondition or
// postcondition of a function defined and called in this translation unit
// -- a class prvalue, or the closure object of a lambda called in the
// predicate -- ICEd in gimple_add_tmp_var.  The function's own check and
// the caller-side wrapper's check are copies of one predicate, and both
// kept the temporary's variable.  Each shape below failed on its own.
// The -quick, -pre and -outlined tests include this file with other
// options, and -run checks what the checks do.
// Mirror: none (Clang has no caller-side checking).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -fcontracts-client-check=all" }

struct T { int v; bool ok () const { return v > 0; } };
struct D { int v; ~D (); bool ok () const { return v > 0; } };

// An inline function.
inline int f1 (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }

// With a static local in the lambda.
inline int f2 (int x)
  pre ([] (int q) { static int n; ++n; return q > 0; } (x))
{ return x; }

// A lambda with a capture.
inline int f3 (int x) pre ([x] { return x > 0; } ()) { return x; }

// A function that is not inline.
int f4 (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }

// A class prvalue, with and without a destructor.
inline int f5 (int x) pre (T{x}.ok ()) { return x; }
inline int f6 (int x) pre (D{x}.ok ()) { return x; }

// A function with no parameters.
inline int f8 () pre (D{1}.ok ()) { return 0; }

// A postcondition.
inline int f7 (int x) post (r: [] (int q) { return q > 0; } (r)) { return x; }

// Member functions, const and not, with and without a static local.
struct S {
  int m1 (int x) const pre ([] (int q) { return q > 0; } (x)) { return x; }
  int m2 (int x) const
    pre ([] (int q) { static int n; ++n; return q > 0; } (x))
  { return x; }
  int m3 (int x) pre ([] (int q) { static int n; ++n; return q > 0; } (x))
  { return x; }
  int m4 (int x) pre (T{x}.ok ()) { return x; }
};

// A function template.
template <class U>
U t1 (U x) pre ([] (U q) { return q > 0; } (x)) { return x; }
template <class U>
U t2 (U x) pre ([] (U q) { static int n; ++n; return q > 0; } (x))
{ return x; }

int
use (S &s, const S &cs)
{
  return (f1 (1) + f2 (1) + f3 (1) + f4 (1) + f5 (1) + f6 (1) + f7 (1) + f8 ()
	  + cs.m1 (1) + cs.m2 (1) + s.m3 (1) + s.m4 (1)
	  + t1 (1) + t2 (1L));
}
