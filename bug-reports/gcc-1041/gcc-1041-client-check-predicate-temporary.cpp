// GCC-1041: with -fcontracts-client-check=all, a temporary of class type in
// the precondition of a function that is defined and called in the same
// translation unit ICEs in gimple_add_tmp_var.  The closure object of a
// lambda called in the predicate is such a temporary.
//
//   g++ -std=c++26 -fcontracts -fcontracts-client-check=all -c \
//       gcc-1041-client-check-predicate-temporary.cpp

struct T { int v; bool ok () const { return v > 0; } };

inline int f (int x) pre (T{x}.ok ()) { return x; }
inline int g (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }

int use () { return f (1) + g (1); }
