// The source text of a contract predicate, which a violation reports as its
// comment, travels in the CMI: an importer evaluating the contracts of an
// exported inline function, and of an exported function template it
// instantiates, reports each predicate's text without reading this file.
// contract-comment-cmi_b.C imports and runs them.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the importer re-read the predicate text from the module's
// source file (and failed once that file was gone).

// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts -fcontract-evaluation-semantic=observe" }

export module contract_comment_cmi;
// { dg-module-cmi "contract_comment_cmi" }

export inline int f (int x) pre (x > 0) { contract_assert (x != 5); return x; }
export template <class T> T g (T t) post (r: r > 0) { return t; }
