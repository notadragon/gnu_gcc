// GCC-1045: under P3097 with -fcontract-checks-outlined, a virtual function
// with a captureless lambda in its precondition and any postcondition,
// called both virtually (through the interface wrapper) and directly, ICEd
// in expand_expr_real_1 in its outlined postcondition function, B::v.post.
// The result binding, left outside the function by the lambda's conversion
// function (outlined-lambda-post-result.C), was given the wrapper's context
// by the wrapper's copy of the contracts.
// Mirror: none (outlined checks are GCC-only).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3097 -fcontract-checks-outlined -fcontract-evaluation-semantic=enforce" }

// The reproducer.
struct B
{
  virtual int v (int x)
    pre ([] (int q) { return q > 0; } (x))
    post (r: r > 0)
  { return x; }
};

void h1 (B &b) { b.v (1); }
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
  virtual int v (int x)
    pre (D{x}.ok ())
    pre ([] (int q) { return q > 0; } (x))
    post (r: D{r}.ok ())
  { return x; }
};

void h2 (C &c) { c.v (1); }
void k2 () { C c; c.v (1); }

// A lambda in the postcondition too, before another postcondition.
struct E
{
  virtual int v (int x)
    pre ([] (int q) { return q > 0; } (x))
    post (r: [] (int q) { return q > 0; } (r))
    post (s: s > 0)
  { return x; }
};

void h3 (E &e) { e.v (1); }
void k3 () { E e; e.v (1); }

// An overrider with contracts of its own.
struct F : B
{
  int v (int x) override
    pre ([] (int q) { return q > -1; } (x))
    post (r: r > -1)
  { return x; }
};

void h4 (B &b) { b.v (1); }
void k4 () { F f; f.v (1); }
