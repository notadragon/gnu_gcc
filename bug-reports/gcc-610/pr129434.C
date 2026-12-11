// PR129434
// g++ -std=c++26 -fcontracts -fcontract-checks-outlined -c pr129434.C
int main() {
  int cap = 10;
  auto f = [cap](int x) pre(cap > 0) { return cap + x; };
  return f(5);
}
