// A generic lambda called with the result name, in the postcondition of a
// function or a lambda with a deduced return type, is accepted.  The
// predicate is parsed as a template whose only parameter is the result's
// placeholder type, so the generic lambda's own template parameters are a
// level below it, and the substitution once the return type is deduced
// instantiates the lambda as a function template's instantiation would
// (GCC-1017, fixed: an ICE in tsubst).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

auto f () post (r: [] (auto q) { return q > 0; } (r)) { return 1; }
auto fc () post (r: [r] (auto q) { return r == q; } (r)) { return 1; }
auto ft () post (r: [] <class T> (T q) { return q > 0; } (r)) { return 1; }

auto lam = [] (const int v) post (r: [r] (auto q) { return r == q; } (v))
  { return v; };

struct S {
  auto m () post (r: [&] (auto q) { return r == q; } (1)) { return 1; }
};

int u = f () + fc () + ft () + lam (1) + S{}.m ();
