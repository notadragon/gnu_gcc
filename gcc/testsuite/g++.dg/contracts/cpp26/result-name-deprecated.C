// [[deprecated]] does not apply to a result name: [dcl.attr.deprecated]
// lists the entities it may appertain to, and a result name is not a
// variable (notadragon_wg21 DECISIONS.md E244).  It is diagnosed as an
// ignored attribute (-Wattributes), and a use of the result name is not
// warned about as deprecated (GCC-1033, fixed).  [[maybe_unused]] stays
// accepted (result-name-attributes.C).
//
// Mirror: clang/test/Contracts/result-name-deprecated-ignored.cpp in the
// llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -Wall" }

int f () post (r [[deprecated]] : r > 0) { return 1; }	// { dg-warning "'deprecated' attribute ignored on a result name" }
// { dg-bogus "is deprecated" "" { target *-*-* } .-1 }
int g () post (r [[deprecated, maybe_unused]] : true) { return 1; }	// { dg-warning "'deprecated' attribute ignored on a result name" }
