// Watch test for an open bug (GCC-1038): a static structured binding
// declared in a GNU statement expression in a lambda's own precondition
// ICEs in gimple_add_tmp_var.  The same declaration in a statement
// expression in the lambda's body compiles.  When it is fixed, dg-ice
// reports an XPASS, and the binding is mangled in the precondition's scope,
// _ZZZ2sbiENKUliE_clEiEc_DC1u1vE (contract-local-entity-mangling.C).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-ice "GCC-1038" }

struct P { int a, b; };

inline int
sb (int x)
{
  auto l = [] (int y) -> int
    pre (__extension__ ({ static auto [u, v] = P{1, 2}; u + v > y; }))
  { return y; };
  return l (x);
}

int use (int a) { return sb (a); }
