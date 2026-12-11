// A local class declared in a GNU statement expression in a lambda's own
// precondition: accepted, and mangled in the precondition's scope, in a
// function and in a function template's instantiation, with a member
// function of the class used.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

inline void
e (int y)
{
  auto l = [] (int x) pre (__extension__ ({ struct L {}; true; })) {};
  l (y);
}

inline int
ef (int y)
{
  return [] (int x)
    pre (__extension__ ({ struct L { int g () { return 1; } };
			  L ().g () > 0; }))
  { return x; } (y);
}
// { dg-final { scan-assembler "_ZZZ2efiENKUliE_clEiEc_N1L1gEv:" } }

template<class T> int
et (T y)
{
  return [] (int x)
    pre (__extension__ ({ struct L { int g () { return 1; } };
			  L ().g () > 0; }))
  { return x; } (y);
}
// { dg-final { scan-assembler "_ZZZ2etIiEiT_ENKUliE_clEiEc_N1L1gEv:" } }

int use (int a) { e (a); return ef (a) + et (a); }
