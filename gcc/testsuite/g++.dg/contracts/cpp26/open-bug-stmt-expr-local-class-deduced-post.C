// Watch test for an open bug (GCC-1037): a local class declared in a GNU
// statement expression in the postcondition of a lambda whose return type
// is deduced ICEs in tsubst_function_decl when the postcondition is rebuilt
// once the return type is known: the class was declared while the
// predicate was parsed as if in a template, but its implicit member
// functions carry no template information to substitute.  A local
// enumeration in the same place crashes too (a segmentation fault).  With a
// trailing return type it compiles (contract-local-entity-mangling.C).
// When it is fixed, dg-ice reports an XPASS.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-ice "GCC-1037" }

inline int
f (int x)
{
  auto l = [] (int y)
    post (r: __extension__ ({ struct S { int v; }; S{1}.v > r; }))
  { return y; };
  return l (x);
}

int use (int a) { return f (a); }
