// GCC-1040, second translation unit: names the constructor's and the
// destructor's local entities of gcc-1040-ctor-local-complete-object.cpp by
// the Itanium ABI's encoding (5.1.7: the complete-object C1 / D1).  Kept
// out of that file so that no declaration in it shares a symbol with these.
//
// Compile: g++ -std=c++20 -c abi-names.cpp -o abi-names.o

extern int ctor_n __asm__("_ZZN1SC1EvE1n");
extern int lambda_m __asm__("_ZZZN1SC1EvENKUlvE_clEvE1m");
extern int dtor_d __asm__("_ZZN1SD1EvE1d");

int abi_sum() { return ctor_n + lambda_m + dtor_d; }
