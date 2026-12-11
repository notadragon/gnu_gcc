// A capture-default capturing a parameter only because the contract
// assertions of a lambda in a function contract specifier name it is
// ill-formed ([expr.prim.lambda.closure]; DECISIONS.md E242), also when the
// name is in a lambda in that contract or in a contract_assert in the
// lambda's body, as for a lambda in a function body (GCC-1043: the first two
// ICEd in insert_capture_proxy, the nested ones were accepted).  One error
// per line.
//
// Mirror: clang/test/Contracts/lambda-own-contracts-in-contract-specifier.cpp
// in the llvm_llvm-project fork (k3, k5).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

inline int k3 (int x)		// { dg-message "declared here" }
  pre ([=] (int q) pre (x > 0) { return q > 0; } (x)) // { dg-error "'x' is not implicitly captured by a contract assertion" }
{ return x; }

inline int k5 (int x)		// { dg-message "declared here" }
  pre ([=] (int q) pre ([=] { return x > 0 && q > 0; } ()) { return q > 0; } (x)) // { dg-error "'x' is not implicitly captured by a contract assertion" }
{ return x; }

template <class T>
T k6 (T x)			// { dg-message "declared here" }
  pre ([=] (T q) post (r: r == x) { return q; } (x) > 0) // { dg-error "'x' is not implicitly captured by a contract assertion" }
{ return x; }

// A lambda in a contract_assert in the lambda's body.
inline int k7 (int x)		// { dg-message "declared here" }
  pre ([=] (int q) { contract_assert ([=] { return x > 0; } ()); return q > 0; } (x)) // { dg-error "'x' is not implicitly captured by a contract assertion" }
{ return x; }

int use (int a) { return k3 (a) + k5 (a) + k6 (a) + k7 (a); }
