// GCC-1026: a function declared through a typedef or alias of a function
// type is rejected when it carries contract specifiers.
//
// Compile: g++ -std=c++26 -fcontracts -fsyntax-only
//              gcc-1026-function-type-alias-contract.cpp
// Expected: clean (P2900R14, "Function Type Aliases"; the declarator
// declares a function).
// GCC: one error per declaration ("expected initializer before 'pre'" on
// stock; "a function-contract-specifier cannot appear on a declaration of
// non-function type" on the contracts-p3850 branch).

using ft = int (int);
ft f pre (true);
ft g post (r: r != 0);
typedef int tt (int);
tt h pre (true);
struct S { ft m pre (true); };
