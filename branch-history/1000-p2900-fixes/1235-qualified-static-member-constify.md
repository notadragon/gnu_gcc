---
id: 1235-qualified-static-member-constify
subject: 'c++: contracts: P2900: constify a qualified name of a static data member in a template'
depends: [1050-predicate-lambda-constify]
regenerates: []
fixes: [gcc-1007]
---

## Rationale

GCC-1007.  [expr.prim.id.qual] makes a qualified name of a variable declared
outside a contract assertion a const lvalue in its predicate, and outside a
template `++A::v` in a precondition is rejected.  In a template it was
accepted, in the template and in its instantiation.

`finish_qualified_id_expr` keeps a qualified name of a static data member
of a class that is not the current instantiation as a `SCOPE_REF` in a
template, so `constify_contract_access`, which only looked at a `VAR_DECL`,
a `PARM_DECL` or a dereference of one, left it alone.  It now const-ifies a
`SCOPE_REF` of known type that names a static data member, and a
dereference of one for a reference member.  On instantiation,
`tsubst_qualified_id` resolves the name to the `VAR_DECL` and returned it
unconst-ified; it now const-ifies its result in a predicate, as
`finish_id_expression_1` does outside a template.  A dependent `T::v`
takes only that second path.  Taking the address of a static data member
is unaffected (pointer to const, as outside a template); a pointer to
member is an `OFFSET_REF`, which const-ification leaves alone.

## Compile gap

None.

## Contents

- gcc/cp/contracts.cc : /^\t  \|\| \(TREE_CODE \(decl\) == SCOPE_REF && TREE_TYPE \(decl\)$/, /^\t\t  \|\| \(TREE_CODE \(TREE_OPERAND \(decl, 0\)\) == SCOPE_REF$/
- gcc/cp/pt.cc : /A qualified name of a variable in a contract predicate is const-ified,/
- gcc/testsuite/g++.dg/contracts/cpp26/constify-qualified-static-member-template.C : *
