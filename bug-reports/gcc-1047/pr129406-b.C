// PR129406 (lambda, implicitly constexpr)
// g++ -std=c++26 -fcontracts -c pr129406-b.C
int main() {
  int cap = 10;
  auto f = [cap](int x) pre(cap > 0) { return x; };
  return f(5);
}
