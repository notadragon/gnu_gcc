// A constructor with a precondition, constructed with caller-side
// precondition checks (-fcontracts-client-check=pre), compiles.
// { dg-do compile { target c++20 } }
// { dg-additional-options "-fcontracts -fcontracts-client-check=pre -Wno-c++26-extensions" }

struct X
{
    // x in main is an automatic variable, so its initialization is not
    // manifestly constant-evaluated and the false precondition is a
    // run-time violation only: no diagnostic, even when
    // -fimplicit-constexpr makes the constructor constexpr (GCC-1012; the
    // -implicit-constexpr.C variant runs that).
    X (int x) noexcept
     pre (x>1)			// { dg-bogus "predicate is false" }
    {
      try {
       int i = 1;
      }
      catch(...) {
      }
    }
};

int main()
{
  try {
    X x(-42);
  } catch (...) {
  }
}
