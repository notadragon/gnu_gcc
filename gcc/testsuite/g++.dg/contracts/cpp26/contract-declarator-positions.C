// A function declared through a typedef or alias of a function type may
// carry contract specifiers: the declarator declares a function, which is
// all [dcl.decl.general] and [class.mem.general] require, and P2900's
// "Function Type Aliases" subsection says so (DECISIONS.md E228.1; GCC-1026,
// fixed).  Such a declaration names no parameters, so its predicates can use
// only the result name and entities outside the function.  What must be
// rejected is a declarator whose type merely involves a function type
// without declaring a function: a pointer or reference to one, or a typedef.
// The alias or typedef carrying contracts itself is pinned in
// contract-on-non-function-declarator.C; the rest of the alias forms are in
// contract-on-function-type-alias-declaration.C.
//
// Mirror: clang/test/Contracts/contract-declarator-positions.cpp in the
// llvm_llvm-project fork.
//
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

using FAlias = int(int);
FAlias g_alias pre(true);

typedef int FTypedef(int);
FTypedef g_typedef pre(true);

// The post spelling, with a result name.
FAlias g_alias_post post(r : r != 0);

struct T {
  FAlias m pre(true);
  int ok_member(int x) pre(x > 0);
};

// Declarators that name the function type without declaring a function.
FAlias *g_pointer pre(true);				// { dg-error "cannot appear on a declaration of non-function type" }
FAlias &g_reference pre(true) = g_alias;		// { dg-error "cannot appear on a declaration of non-function type" }
decltype((g_alias)) g_decltype_ref pre(true) = g_alias;	// { dg-error "cannot appear on a declaration of non-function type" }
typedef FAlias FAgain pre(true);			// { dg-error "cannot appear on a typedef" }
struct U {
  FAlias *m_pointer pre(true);				// { dg-error "cannot appear on a declaration of non-function type" }
  typedef FAlias FMember pre(true);			// { dg-error "cannot appear on a typedef" }
};

// Controls: these declare functions by writing a parameter list.
int ok_free(int x) pre(x > 0);
