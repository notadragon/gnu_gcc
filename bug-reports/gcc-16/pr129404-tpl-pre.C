// PR129404 (template case, precondition)
// g++ -std=c++26 -fcontracts -c pr129404-tpl-pre.C
template <typename T>
int h(T v)
{
  auto f = [v](const int x) pre(v > 0) { return v + x; };
  return f(5);
}
int main() { return h(10); }
