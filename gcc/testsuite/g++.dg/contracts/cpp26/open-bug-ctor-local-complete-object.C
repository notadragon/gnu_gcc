// Watch test for an open bug (GCC-1040 in this repository's bug-reports/):
// an entity local to a constructor or destructor is mangled under the
// unified constructor or destructor (C4 / D4) instead of the complete-object
// one (C1 / D1).
//
// Itanium C++ ABI 5.1.7 (Scope Encoding): "For entities in constructors and
// destructors, the mangling of the complete object constructor or destructor
// is used as the base function name, i.e. the C1 or D1 version."  Clang and
// EDG's C-generating back end use C1 / D1; stock GCC 13 through trunk use
// C4 / D4, so a constructor's static locals and lambdas, including the
// closure types of its contract specifiers, have different names in objects
// from GCC and from Clang.
//
// When GCC follows the ABI, every scan-assembler below XPASSes: remove the
// xfails, and update contract-lambda-mangling-member.C, which pins today's
// C4 names.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

struct S
{
  S (int x) pre ([] (int q) { return q > 0; } (x))
  {
    static int n;
    ++n;
    [] (int q) { return q; } (x);
  }
  ~S () { static int d; ++d; }
};

void use () { S s (1); }

// The contract closure, the body lambda, the body static and the
// destructor's static, by the ABI's names.
// { dg-final { scan-assembler "_ZZN1SC1EiEc_NKUliE_clEi:" { xfail *-*-* } } }
// { dg-final { scan-assembler "_ZZN1SC1EiENKUliE_clEi:" { xfail *-*-* } } }
// { dg-final { scan-assembler "_ZZN1SC1EiE1n:" { xfail *-*-* } } }
// { dg-final { scan-assembler "_ZZN1SD1EvE1d:" { xfail *-*-* } } }
// No local entity is mangled under the unified constructor or destructor.
// { dg-final { scan-assembler-not "_ZZN1SC4Ei" { xfail *-*-* } } }
// { dg-final { scan-assembler-not "_ZZN1SD4Ev" { xfail *-*-* } } }
