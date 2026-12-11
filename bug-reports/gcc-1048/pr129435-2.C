// PR129435 (postcondition on a function deduced void, outlined)
// g++ -std=c++26 -fcontracts -fcontract-checks-outlined -c pr129435-2.C
auto g() post(true) {}
