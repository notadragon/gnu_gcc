// A lambda capturing the result name, in the postcondition of a function
// with a deduced return type that is not a template, is accepted: by
// reference, and by copy, implicitly or explicitly (notadragon_wg21
// DECISIONS.md E231).  The predicate is parsed as a template whose only
// parameter is the result's placeholder type, so the lambda is formed once
// the return type is deduced, as it is in a function template (GCC-1016,
// fixed).  Also the same in a member function, a lambda, with a placeholder
// under declarators (auto &, const auto *), with decltype(auto), with a
// nested lambda, and a lambda taking the result as an argument.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

auto ff () post (r: [&] { return r > 0; } ()) { return 1; }
auto fc () post (r: [=] { return r > 0; } ()) { return 1; }
auto fe () post (r: [r] { return r > 0; } ()) { return 1; }
auto fi () post (r: [s = r] { return s > 0; } ()) { return 1; }
template <class T>
auto ft (T t) post (r: [&] { return r > 0; } ()) { return t; }
template <class T>
auto ftc (T t) post (r: [=] { return r > 0; } ()) { return t; }
template <class T>
auto fte (T t) post (r: [r] { return r > 0; } ()) { return t; }
auto fa () post (r: [] (int q) { return q > 0; } (r)) { return 1; }

int g = 1;
auto &fref () post (r: [&] { return &r == &g; } ()) { return g; }
const auto *fptr () post (r: [r] { return r == &g; } ()) { return &g; }
decltype(auto) fdecl () post (r: [&] { return &r == &g; } ()) { return (g); }
auto fnest () post (r: [&] { return [&] { return r > 0; } (); } ())
{ return 1; }

struct S {
  int v = 1;
  auto m () post (r: [&] { return r == v; } ()) { return v; }
  auto mc () const post (r: [r, this] { return r == v; } ()) { return v; }
};

auto lam = [] (const int v) post (r: [r, v] { return r == v; } ()) { return v; };

int u = (ft (1) + ftc (1) + fte (1) + fa () + ff () + fc () + fe () + fi ()
	 + fref () + *fptr () + fdecl () + fnest () + S{}.m () + S{}.mc ()
	 + lam (1));
