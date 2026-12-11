// PR129435 (result name on a function deduced void)
// g++ -std=c++26 -fcontracts -c pr129435-1.C
auto g() post(r : r == 0) {}
