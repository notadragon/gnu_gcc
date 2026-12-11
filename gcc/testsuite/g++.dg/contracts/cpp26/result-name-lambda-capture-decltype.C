// The result name of a postcondition is const in the predicate
// ([expr.prim.id.unqual]), and so is a lambda's capture of it, by copy or by
// reference: decltype ((r)) is const int & in the body of each.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the explicit copy capture gave int &.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

template <class, class> constexpr bool same = false;
template <class T> constexpr bool same<T, T> = true;

int f () post (r: [r] { static_assert (same<decltype ((r)), const int &>); return true; } ()) { return 1; }
int g () post (r: [&r] { static_assert (same<decltype ((r)), const int &>); return true; } ()) { return 1; }
int h () post (r: [=] { static_assert (same<decltype ((r)), const int &>); return true; } ()) { return 1; }
int k () post (r: [&] { static_assert (same<decltype ((r)), const int &>); return true; } ()) { return 1; }
int m () post (r: same<decltype ((r)), const int &>) { return 1; }
