// Watch test for an open bug (GCC-1039): under caller-side checking, a
// variable declared in a GNU statement expression in a lambda's own
// precondition ICEs in expand_expr_real_1.  With callee-side checking only
// it compiles (stmt-expr-local-lambda-pre.C).  When it is fixed, dg-ice
// reports an XPASS.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fcontracts-client-check=all" }
// { dg-ice "GCC-1039" }
// { dg-prune-output "during RTL pass" }

inline int
g (int x)
{
  auto l = [] (int y) pre (__extension__ ({ int n = y; n > 0; }))
  { return y; };
  return l (x);
}

int use (int a) { return g (a); }
