---
id: 1410-p2900-language-rules
subject: 'c++: contracts: P2900: language rules for keywords, declarators and result names'
depends: []
regenerates: []
fixes: [gcc-1021, gcc-1022, gcc-1023, gcc-1026]
---

## Rationale

A set of P2900 rules the base facility applied wrongly or not at all.

* `contract_assert` is a keyword in every language mode when `-fcontracts`
  asks for contracts, as it is from C++26 on (`init_reswords`).  Contracts
  are a C++26 feature, so before C++26 each precondition, postcondition and
  assertion statement written with a standard spelling draws a pedwarn
  under `-Wc++26-extensions`; the reserved spellings `__pre`, `__post` and
  `__contract_assert` draw none.  `pre` and `post` already worked in every
  mode, C++98 included.
* `[[likely]]` and `[[unlikely]]` may appertain to an assertion statement,
  as to any statement ([dcl.attr.likelihood]); they are no longer dropped
  with "attributes at the beginning of statement are ignored".
* A function declared through a typedef or alias of a function type (`ft
  f pre (true);`) may carry contracts: the declarator declares a function,
  which is all [dcl.decl.general] asks.  With no parameter list to hold
  it, the parser parks the seq on the declarator-id, and `grokdeclarator`
  collects it from there and refuses it, as before, when the declaration
  turns out not to be of a function (a pointer or reference to one, a
  typedef).
* A deduction guide cannot have a function contract specifier
  ([temp.deduct.guide]).
* A naked function cannot have one, nor contain an assertion statement:
  there is no prologue or epilogue to evaluate it in, and its parameters
  cannot be named outside inline assembly.  The specifier is diagnosed at
  the definition, so that a later declaration adding the attribute is
  caught.
* A requires-clause written after the function contract specifiers, of a
  function or of a lambda, is diagnosed as being in the wrong order, and is
  read as if written in the right place, so nothing else is reported.
* A result name the predicate never uses draws `-Wunused-variable`, and
  one that hides a variable or data member of an enclosing scope draws
  `-Wshadow` (or `-Wshadow=local`), as for a structured binding;
  `[[maybe_unused]]` and the name-independent `_` are exempt.
* `[[deprecated]]` on a result name is ignored with a `-Wattributes`
  warning: a result name is not a variable, and the attribute does not
  apply to it ([dcl.attr.deprecated]).
* Only a declaration of `::handle_contract_violation` with the replaceable
  function's parameter-type-list declares the replaceable handler
  ([dcl.fct.def.replace]), so only it is checked (and only it is aliased
  for the runtime); a function of that name with another parameter list
  is an ordinary overload.  The handler may be `noexcept` or not.

## Compile gap

None.

## Contents

- gcc/cp/cp-tree.h : /^      tree contract_specifiers;$/
- gcc/cp/decl.cc : /\[temp\.deduct\.guide\] has no function-contract-specifier-seq/, /A seq the parser could not place on a parameter list: the$/
- gcc/cp/lex.cc : /contract_assert is reserved from C\+\+26 on, and in every language mode/
- gcc/cp/parser.cc : /^  declarator->u\.id\.contract_specifiers = NULL_TREE;$/, /\[\[likely\]\] and \[\[unlikely\]\] may appertain to an assertion$/, #84:0, #97:0, #113:2, /^\/\* A requires-clause written after a function-contract-specifier-seq,$/, @cp_parser_requires_clause_after_contracts:0
- gcc/testsuite/g++.dg/contracts/cpp26/contract-assert-keyword-cxx20.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-on-function-type-alias-constexpr.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-on-function-type-alias-declaration.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contract-on-function-type-alias-redecl.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/deduction-guide-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/likely-contract-assert.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/naked-contract.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/pre-post-cxx98-pedantic.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/pre-post-cxx98.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/requires-after-contract-specifiers.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-deprecated.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/result-name-unused-shadow.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/basic.contract.eval.p8-3.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/constexpr-modify1a.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/contracts-nested-class2.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dcl.contract.func.p7-t1.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dcl.contract.func.p7-t2.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dcl.contract.func.p7.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dcl.contract.res.p1-2.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dcl.contract.res.p1-NT.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dcl.contract.res.p1.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/debug-and-opt.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/eh-spec-dynamic.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/deferred1.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/empty-nt-param.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/expr.prim.id.unqual.p7-2.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/function-contract-specifier-seq.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/non-trivial-ice.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/over.call.func.p3.1.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/callerside-checks/ctor.C : /^\/\/ \{ dg-additional-options "-fcontracts -fcontracts-client-check=pre -Wno-c\+\+26-extensions" \}$/
