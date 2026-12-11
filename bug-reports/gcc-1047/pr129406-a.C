// PR129406 (constexpr function)
// g++ -std=c++26 -fcontracts -c pr129406-a.C
int g = 1;
constexpr int f(int x) pre(g > 0) { return x; }
int main() { return f(5); }
