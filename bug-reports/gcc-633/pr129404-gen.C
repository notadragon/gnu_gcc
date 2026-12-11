// PR129404 (generic lambda case)
// g++ -std=c++26 -fcontracts -c pr129404-gen.C
int main()
{
  int cap = 10;
  auto f = [cap](auto x) pre(cap > 0 && x > 0) { return cap + x; };
  return f(5);
}
