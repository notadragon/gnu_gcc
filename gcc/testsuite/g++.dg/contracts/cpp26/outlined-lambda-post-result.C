// GCC-1045: with -fcontract-checks-outlined, a captureless lambda in the
// contract specifier of a member function defined in its class left the
// rest of the specifier parsed outside the function: generating the
// closure's conversion to function pointer cleared current_function_decl.
// A postcondition's result binding was then not the function's, and the
// outlined postcondition check function never remapped it, reading an
// uninitialized value instead (outlined-lambda-post-result-run.C).  Under
// P3097 it ICEd (p3097-outlined-lambda-post-result.C).
// Mirror: none (outlined checks are GCC-only).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-checks-outlined -fcontract-evaluation-semantic=enforce" }

struct B
{
  int v (int x)
    pre ([] (int q) { return q > 0; } (x))
    post (r: r > 0)
  { return x; }
};

void k1 () { B b; b.v (1); }

// A class temporary with a destructor beside the lambda, in both kinds of
// assertion.
struct D
{
  int v;
  D (int v) : v (v) {}
  ~D () {}
  bool ok () const { return v > 0; }
};

struct C
{
  int v (int x)
    pre (D{x}.ok ())
    pre ([] (int q) { return q > 0; } (x))
    post (r: D{r}.ok ())
  { return x; }
};

void k2 () { C c; c.v (1); }

// A lambda in the postcondition too, before another postcondition.
struct E
{
  int v (int x) const
    pre ([] (int q) { return q > 0; } (x))
    post (r: [] (int q) { return q > 0; } (r))
    post (s: s > 0)
  { return x; }
};

void k3 () { E e; e.v (1); }

// A member template.
struct G
{
  template <class T>
  T v (T x)
    pre ([] (T q) { return q > 0; } (x))
    post (r: r > 0)
  { return x; }
};

void k4 () { G g; g.v (1); }

// A declaration before the definition: its specifier is parsed with no
// function body either.
int n (int x)
  pre ([] (int q) { return q > 0; } (x))
  post (r: r > 0);

int n (int x) { return x; }

void k5 () { n (1); }
