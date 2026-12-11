// PR129386 (postcondition after a trivial_abi parameter is destroyed)
// g++ -std=c++26 -fcontracts -fcontract-evaluation-semantic=observe pr129386-run.C && ./a.out  # prints "violation"
#include <contracts>
#include <cstdio>
void handle_contract_violation (const std::contracts::contract_violation &)
{ std::puts ("violation"); }
struct [[clang::trivial_abi]] S {
  int val; bool alive;
  S (int v) : val (v), alive (true) {}
  ~S () { alive = false; val = -999; }
};
int f (const S s) post (r : s.alive && r == s.val) { return s.val; }
int main () { return f (S (5)) == 5 ? 0 : 1; }
