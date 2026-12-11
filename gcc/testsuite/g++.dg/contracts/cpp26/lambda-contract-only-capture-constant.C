// A constant that a lambda's contract assertion names, even without
// odr-using it, is implicitly captured by a lambda with a capture-default
// ([expr.prim.lambda.capture]: an entity potentially referenced in a
// potentially-evaluated expression is captured by every intervening lambda
// with a capture-default), so a capture made only by contract assertions
// is ill-formed ([expr.prim.lambda.closure]/10; notadragon_wg21
// DECISIONS.md E242).  Without a capture-default a constant that is not
// odr-used is not captured, and that is fine.
//
// GCC once pruned the provisional capture of the constant before checking,
// and so accepted l1, l2, l3 and l5 (GCC-1030, fixed).
//
// Mirror: clang/test/Contracts/lambda-contract-only-capture-constant.cpp in
// the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

void f ()
{
  const int n = 5;
  constexpr int c = 6;
  auto l1 = [=] { contract_assert (n > 0); };		// { dg-error "not implicitly captured by a contract assertion" }
  auto l2 = [&] { contract_assert (n > 0); };		// { dg-error "not implicitly captured by a contract assertion" }
  auto l3 = [=] { contract_assert (c > 0); };		// { dg-error "not implicitly captured by a contract assertion" }
  auto l4 = [] { contract_assert (n > 0 && c > 0); };	// OK, no capture-default
  auto l5 = [=] pre (n > 0) {};				// { dg-error "not implicitly captured by a contract assertion" }
  // An odr-use is a capture, and is diagnosed.
  auto l6 = [=] { contract_assert (&n != nullptr); };	// { dg-error "not implicitly captured by a contract assertion" }
  l1 (); l2 (); l3 (); l4 (); l5 (); l6 ();
}

template <class T>
void g ()
{
  const int n = 5;
  auto l1 = [=] { contract_assert (n > 0); };		// { dg-error "not implicitly captured by a contract assertion" }
  auto l2 = [=] pre (n > 0) {};				// { dg-error "not implicitly captured by a contract assertion" }
  auto l3 = [] { contract_assert (n > 0); };		// OK, no capture-default
  l1 (); l2 (); l3 ();
}
template void g<int> ();
