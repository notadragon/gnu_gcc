// GCC-1040: an entity local to a constructor or destructor is mangled under
// the unified constructor or destructor (C4 / D4), not the complete-object
// one (C1 / D1).  No contracts involved.
//
// Itanium C++ ABI 5.1.7 (Scope Encoding): "For entities in constructors and
// destructors, the mangling of the complete object constructor or destructor
// is used as the base function name, i.e. the C1 or D1 version."
//
// Compile: g++ -std=c++20 -c abi-names.cpp -o abi-names.o
//          g++ -std=c++20 gcc-1040-ctor-local-complete-object.cpp abi-names.o
// Expected: links, and a.out prints "3" (Clang does).
// GCC: undefined references to _ZZN1SC1EvE1n, _ZZZN1SC1EvENKUlvE_clEvE1m
// and _ZZN1SD1EvE1d, which abi-names.cpp names: GCC defines
// _ZZN1SC4EvE1n, _ZZZN1SC4EvENKUlvE_clEvE1m and _ZZN1SD4EvE1d.  So a
// constructor's static locals and lambdas get different names from GCC and
// from Clang, and a program mixing the two can hold two copies of one
// static local.

extern "C" int printf(const char *, ...);
int abi_sum();

struct S {
  S() {
    static int n;                       // _ZZN1SC1EvE1n
    ++n;
    [] { static int m; ++m; }();        // _ZZZN1SC1EvENKUlvE_clEvE1m
  }
  ~S() { static int d; ++d; }           // _ZZN1SD1EvE1d
};

int main() {
  { S s; }
  // THE BUG: abi_sum reads the three statics by their ABI names.
  printf("%d\n", abi_sum());
  return 0;
}
