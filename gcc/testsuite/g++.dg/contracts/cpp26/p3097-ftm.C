// P3097: Feature-test macro -- raises __cpp_contracts to 202612L.  Clients
// compare __cpp_contracts >= 202612L.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3097" }

#if __cpp_contracts < 202612L
#error "__cpp_contracts not raised to 202612L with -fcontracts-p3097"
#endif
