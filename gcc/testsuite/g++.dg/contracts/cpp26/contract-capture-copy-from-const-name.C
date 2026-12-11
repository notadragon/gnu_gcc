// A simple-capture by copy in a contract assertion is initialized from the
// captured name as it is seen there, which is const-ified
// ([expr.prim.id.unqual]), so a type whose only copy constructor takes a
// non-const reference cannot be captured that way (notadragon_wg21
// DECISIONS.md E240).
//
// Mirrors a case found by the P2900 upstream-stack test-gap sweep, where an
// earlier Clang implementation accepted it.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }
// { dg-prune-output "initializing argument" }

struct NC { NC (); NC (NC &); bool ok () const { return true; } };

void f (NC value) pre ([value] { return value.ok (); } ()) {}	// { dg-error "discards qualifiers" }

void g ()
{
  NC value;
  contract_assert ([value] { return value.ok (); } ());	// { dg-error "discards qualifiers" }
}
