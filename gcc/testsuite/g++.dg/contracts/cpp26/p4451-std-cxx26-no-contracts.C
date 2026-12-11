// C++26 enables -fcontracts-p4451 only while contracts are on: with
// -fno-contracts there is neither __cpp_contracts nor the P4451 macro.
// { dg-do preprocess }
// { dg-options "-std=c++26 -fno-contracts" }

#ifdef __cpp_contracts
#error "__cpp_contracts"
#endif
#ifdef __gcc_contracts_p4451
#error "__gcc_contracts_p4451"
#endif
