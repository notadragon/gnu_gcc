// A result name in a function template's postcondition, instantiated with
// a void return type, is a hard error and never a substitution failure:
// contract assertions are not in the immediate context ([dcl.contract.func];
// notadragon_wg21 DECISIONS.md E238).  So a requires-expression naming the
// call is satisfied (the contract is not looked at to decide it), and the
// call itself, or the instantiation of a definition, is diagnosed.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

template <class T> T f () post (r : true);	// { dg-error "function does not return a value to test" }
template <class T> T d () post (r : true) { }	// { dg-error "function does not return a value to test" }

template <class T> concept CanF = requires { f<T> (); };
static_assert (CanF<void>);

void h ()
{
  f<void> ();
  d<void> ();
}
