// PR129404 (template case, postcondition)
// g++ -std=c++26 -fcontracts -c pr129404-tpl-post.C
template <typename T>
int h(T v)
{
  auto f = [v](const int x) pre(v > 0) post(r : r == v + x) { return v + x; };
  return f(5);
}
int main() { return h(10); }
