// P3097: a virtual call checks the interface contracts of the function it
// names in the caller's translation unit, in a contract wrapper, so a
// predicate that declares variables in a GNU statement expression is
// evaluated there.  GCC accepts a statement expression only in a function
// body (GCC-661), so the variables are in the own precondition and the body
// of a lambda called in the precondition of a virtual function, here an
// ordinary one and a C-variadic one, neither defined in this translation
// unit.  The local variable is the lambda's own; each static has vague
// linkage and is mangled in its contract specifier's scope, as with the
// callee-side check (contract-local-static-linkage.C).
// Mirror: clang/test/Contracts/p3097-stmt-expr-local-interface-check.cpp in
// the llvm_llvm-project fork, whose statement expressions are in the
// virtual functions' own preconditions.
// { dg-do compile { target { c++26 && *-*-linux* } } }
// { dg-additional-options "-fcontracts -fcontracts-p3097 -fcontract-evaluation-semantic=observe" }

extern int flag;

struct B
{
  virtual int f (int x)
    pre ([] (int y)
	   pre (__extension__ ({ int k = y; static int n = flag;
				 ++n + k > 0; }))
	 { return __extension__ ({ static int m = flag; ++m > y; }); } (x));
  virtual int g (int c, ...)
    pre ([] (int y)
	   pre (__extension__ ({ int k = y; static int n = flag;
				 ++n + k > 0; }))
	 { return __extension__ ({ static int m = flag; ++m > y; }); } (c));
};

int callf (B &b) { return b.f (1); }
int callg (B &b) { return b.g (1, 2); }

// { dg-final { scan-assembler "_ZN1B1fEi\\.contract_wrapper:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZN1B1fEiEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZGVZZN1B1fEiEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZN1B1fEiEc_NKUliE_clEiE1m" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZN1B1gEizEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZGVZZN1B1gEizEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZN1B1gEizEc_NKUliE_clEiE1m" } }
