// [[likely]] and [[unlikely]] may appertain to any statement
// ([dcl.attr.likelihood], [stmt.pre]), an assertion statement included, so
// on `contract_assert' they are accepted silently, as on an expression
// statement (GCC-1021, fixed; stock GCC ignored them with "attributes at
// the beginning of statement are ignored").
//
// Mirror: clang/test/Contracts/likely-attribute-before-contract-assert.cpp
// in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -Wattributes" }

void g ();

void f (int x)
{
  [[likely]] contract_assert (x > 0);
  if (x) [[unlikely]] contract_assert (x > 1);
  [[likely]] g ();
  if (x) [[unlikely]] g ();
}
