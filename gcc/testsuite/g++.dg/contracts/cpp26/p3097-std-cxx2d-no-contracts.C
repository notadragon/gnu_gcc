// C++29 enables -fcontracts-p3097 only while contracts are on: with
// -fno-contracts there is no __cpp_contracts, and no error for the
// option either.
// { dg-do preprocess }
// { dg-options "-std=c++2d -fno-contracts" }

#ifdef __cpp_contracts
#error "__cpp_contracts"
#endif
