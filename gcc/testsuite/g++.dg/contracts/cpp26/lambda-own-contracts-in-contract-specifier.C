// A lambda in a function contract specifier may have contract assertions of
// its own.  They are the lambda's: its own parameters and its own result
// name are named in them, not entities of the enclosing function, and are
// not captures.  The shapes: a precondition naming its own parameter, a
// postcondition naming its own result name, a contract_assert in its body,
// the lambda in a member function's and a function template's specifier, in
// a postcondition, a generic lambda, nested lambdas (in the lambda's own
// contract and in its body), and an explicit capture named in the lambda's
// own precondition and postcondition (GCC-1044).  A capture made by a
// capture-default only for those assertions is
// lambda-own-contracts-in-contract-specifier-errors.C; mangling, ...-mangling.C;
// run time, ...-run.C.
//
// Mirror: clang/test/Contracts/lambda-own-contracts-in-contract-specifier.cpp
// in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

inline int f1 (int x) pre ([] (int q) pre (q > 0) { return q > 0; } (x))
{ return x; }

inline int f2 (int x) pre ([] (int q) post (r: r > 0) { return q; } (x) > 0)
{ return x; }

inline int f3 (int x)
  pre ([] (int q) { contract_assert (q > 0); return q > 0; } (x))
{ return x; }

struct S
{
  int g (int x) pre ([] (int q) pre (q > 0) { return q > 0; } (x));
};
int S::g (int x) { return x; }

template <class T>
bool t (T x) pre ([] (T q) pre (q > 0) { return q > 0; } (x))
{ return true; }
template bool t<int> (int);

// A non-reference parameter a postcondition names must be const, the
// lambda's own as much as a function's.
inline int f6 (int x)
  post (r: [] (const int q) pre (q > 0) post (s: s == q) { return q; } (r) > 0)
{ return x; }

inline int f7 (int x)
  pre ([] (auto q) pre (q > 0) post (r: r) { return q > 0; } (x))
{ return x; }

inline int nest (int x)
  pre ([] (int q) pre ([] (int w) pre (w > 0) { return w > 0; } (q))
       { return q > 0; } (x))
{ return x; }

inline int nestb (int x)
  pre ([] (int q) { return [] (int w) pre (w > 0) { return w > 0; } (q); } (x))
{ return x; }

// Captures: an explicitly captured parameter is named in the lambda's own
// precondition and postcondition, and in a lambda in its own precondition.
inline int k1 (int x) pre ([x] (int q) pre (x > 0) { return q > 0; } (x))
{ return x; }

inline int k2 (int x) pre ([x] (int q) post (r: r == x) { return q; } (x) > 0)
{ return x; }

inline int k4 (int x)
  pre ([x] (int q) pre ([=] { return x > 0 && q > 0; } ()) { return q > 0; } (x))
{ return x; }

// A capture-default capture for a lambda in the lambda's body, not in a
// contract assertion of it, is an ordinary capture.
inline int k8 (int x)
  pre ([=] (int q) pre (q > 0) { return [=] { return x > 0; } () && q > 0; } (x))
{ return x; }

// By reference, in a member function and in a template.
struct K
{
  int m (int x) pre ([&x] (int q) pre (x > 0) post (r: r == x) { return q; } (x) > 0)
  { return x; }
};

template <class T>
T kt (T x) pre ([x] (T q) pre (x > 0) post (r: r == x) { return q; } (x) > 0)
{ return x; }

int
use (int a)
{
  S s;
  K k;
  return f1 (a) + f2 (a) + f3 (a) + s.g (a) + t (a) + f6 (a) + f7 (a)
	 + nest (a) + nestb (a) + k1 (a) + k2 (a) + k4 (a) + k8 (a) + k.m (a) + kt (a);
}
