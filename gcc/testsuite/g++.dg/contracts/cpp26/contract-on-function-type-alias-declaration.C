// A function declared through a function type alias, a typedef, decltype,
// typeof or an alias template may carry function contract specifiers: the
// declarator declares a function ([dcl.decl.general], [class.mem.general];
// DECISIONS.md E228.1; GCC-1026).  Such a declaration names no parameters,
// so its predicates can name only other entities and the result.
// Redeclarations are contract-on-function-type-alias-redecl.C, constant
// evaluation contract-on-function-type-alias-constexpr.C.
//
// Mirror: clang/test/Contracts/contract-on-function-type-alias-declaration.cpp
// in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

using ft = int(int);
typedef int ftd(int);
bool ok();

ft f post(r : r != 0);
ftd g pre(ok());
struct S {
  ft m pre(ok()) post(r : r > 0);
  static ft sm pre(ok());
  friend ft fr pre(ok());
  // The predicate is a complete-class context, as for any member function.
  ft later pre(member_declared_later());
  static bool member_declared_later();
};

int h(int);
decltype(h) h2 pre(ok());
__typeof__(h) h3 pre(ok());
ft (parenthesized) pre(ok());
ft two_a pre(ok()), two_b post(r : r > 0);

// A block-scope declaration.
void local() {
  ft lf pre(ok());
}

// A const member function through an abominable function type, whose
// predicate names a member.
using cmf = int() const;
struct T {
  int v;
  cmf get post(r : r == v);
};

// Through an alias template, and through a dependent function type in a
// class template, which declares a function in every specialization.
template <class R> using fn_of = R(int);
fn_of<long> at pre(ok());
template <class R> struct D {
  fn_of<R> dm post(r : r != R());
};
template struct D<int>;
