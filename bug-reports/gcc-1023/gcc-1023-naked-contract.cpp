// GCC-1023: a contract on a naked function is accepted and its check
// emitted inside the function, which has no frame.
//
// Compile: g++ -std=c++26 -fcontracts -S -o - gcc-1023-naked-contract.cpp
// Expected: an error on each function.
// GCC: clean; f begins with the test of x and a call to the violation
// entry point, ahead of the asm.

__attribute__((naked)) void f (int x) pre (x > 0) { __asm__ ("ret"); }
__attribute__((naked)) void g (int x) { contract_assert (x > 0); __asm__ ("ret"); }
