// A requires-clause comes before the function contract specifiers, for a
// function declarator ([dcl.decl.general], [class.mem.general]) and for a
// lambda-declarator ([expr.prim.lambda.general]).  Written the other way
// round, the order is diagnosed and the clause is still read, so nothing
// else is reported (DECISIONS.md E237; GCC-1028, fixed).  The right order
// is accepted (the controls).
//
// Mirror: clang/test/Contracts/lambda-requires-after-contract-ordering.cpp
// in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

template <class T> concept C = true;

struct S
{
  template <class T>
  void p () pre (true) requires C<T>;	// { dg-error "'requires' must appear before the function contract specifiers" }
  template <class T>
  void q () requires C<T> pre (true);
};

template <class T>
int fw (T v) pre (v > T {}) requires C<T>;	// { dg-error "'requires' must appear before the function contract specifiers" }
template <class T>
int fr (T v) requires C<T> pre (v > T {});

auto lw = [] <class T> (T) pre (true) requires C<T> {};	// { dg-error "'requires' must appear before the function contract specifiers" }
auto lr = [] <class T> (T) requires C<T> pre (true) {};
