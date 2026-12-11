// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fsyntax-only" }
// Generated from a contract-feature cross-product specification.
//
// Contract assertions met during a notional or manifestly constant evaluation.
//
// A contract assertion met while evaluating an initializer, an array
// bound or a required constant is evaluated, but what is reported depends on the
// rest of the evaluation.  A false predicate, or one that is not a core constant
// expression, is a contract violation ([basic.contract.eval]); it is recorded
// and evaluation continues.  If the evaluation outside the predicates then
// completes as a constant, each recorded violation is reported: an error under a
// terminating semantic, a warning under observe, once at its own assertion.  If it
// does not complete, everything recorded is discarded -- the variable is
// initialized at run time (an array bound becomes a VLA), or a required constant
// is simply not constant -- and the predicates are evaluated at run time.
//
// A braced initializer that can narrow is judged the same way: constant apart
// from its predicates, it is a constant judged on its value (a value that does
// not fit is also a narrowing error) and its contract violations are reported;
// otherwise it narrows from a non-constant.  A conversion that cannot narrow,
// and any evaluation that is not manifestly constant-evaluated, reports
// nothing at compile time, at any phase.
//
// Each cell sequences two assertions, each true, false, never constant, constant
// only for a known argument, or reading the argument, against a body that is
// constant, reads the argument, or is never constant, in contexts that decide
// by notional evaluation, that require a constant, that narrow, or that are not
// manifestly constant-evaluated at all; further cells cover particular shapes
// (returned calls, aggregate members, braced initializers, member initializers
// and default arguments).  Every compile cell is checked at the syntax phase and
// through code generation at -O0 and -O2, and each report is expected exactly as
// many times as marked -- once, unless one assertion is reached from several
// constructs.  The run cells check the run-time half: where the evaluation is
// not constant, or not manifestly constant-evaluated, the violations are still
// reported at run time, once each.
//
// Mirror: clang/test/Contracts/matrix-notional-observe-warnings.cpp

bool rt ();
bool rt ();

// The library's shape, so that no header is needed (Clang's -cc1 has none);
// EDG also wants libstdc++'s private (pointer, size) constructor.
namespace std
{
template <class E>
class initializer_list
{
  const E *b;
  decltype (sizeof 0) n;
  constexpr initializer_list (const E *b, decltype (sizeof 0) n)
    : b (b), n (n) {}
public:
  constexpr initializer_list () : b (nullptr), n (0) {}
  constexpr const E *begin () const { return b; }
  constexpr const E *end () const { return b + n; }
};
}

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_T_F_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_T_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_T_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_T_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second true; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_F_T_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (true)
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_F_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_F_F_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_F_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_F_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second true; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_NR_T_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (true)
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_NR_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second false; the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_CD_F_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (false)
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_CD_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_F_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (v == 1 || rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_F_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_CD_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_CD_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_NC_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v == 1 || rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_NC_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_NR_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_NR_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second not constant when the argument is unknown (reads it); the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_NC_NR_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v > 0)
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_NC_NR_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second false; the body is constant.  Called with the constant 1, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pp_NC_F_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (false)
{
  return 1;
}

int
use (int p)
{
  const int k = f (1);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pp_NC_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_T_F_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (false)
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_T_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_T_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (rt ())
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_T_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second true; the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_F_T_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (true)
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_F_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_F_F_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (false)
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_F_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_F_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second true; the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_NR_T_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (true)
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_NR_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int g = 1;
int k = f (g);
}  // namespace ns_nonconst_pp_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second false; the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_CD_F_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (false)
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_CD_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_F_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (v == 1 || rt ())
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_F_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_CD_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (rt ())
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_CD_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_NC_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v == 1 || rt ())
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_NC_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_NR_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_NR_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second not constant when the argument is unknown (reads it); the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_NC_NR_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v > 0)
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_NC_NR_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second false; the body is constant.  Called with the constant 1, in a namespace-scope variable (constant or dynamic initialization), under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_nonconst_pp_NC_F_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (false)
{
  return 1;
}

int g = 1;
int k = f (1);
}  // namespace ns_nonconst_pp_NC_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_T_F_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (false)
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_T_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_T_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_T_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second true; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_F_T_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (true)
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_F_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_F_F_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (false)
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_F_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_F_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second true; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_NR_T_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (true)
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_NR_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pp_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second false; the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_CD_F_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (false)
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_CD_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_F_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (v == 1 || rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_F_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_CD_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_CD_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_NC_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v == 1 || rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_NC_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_NR_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_NR_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second not constant when the argument is unknown (reads it); the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_NC_NR_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v > 0)
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_NC_NR_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second false; the body is constant.  Called with the constant 1, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pp_NC_F_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (false)
{
  return 1;
}

int g = 1;
constexpr int k = f (1);
}  // namespace constexpr_var_pp_NC_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second false; the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_T_F_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_T_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_T_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_T_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second true; the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_F_T_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (true)
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_F_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second false; the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_F_F_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_F_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_F_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second true; the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_NR_T_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (true)
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_NR_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second false; the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_CD_F_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_CD_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_F_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (v == 1 || rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_F_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_CD_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_CD_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_NC_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v == 1 || rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_NC_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_NR_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_NR_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second not constant when the argument is unknown (reads it); the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_NC_NR_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v > 0)
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_NC_NR_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second false; the body is constant.  Called with the constant 1, in an array bound, where VLAs are available, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace vla_pp_NC_F_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char a[f (1)];
  static_assert (sizeof a == 1);
  return sizeof a;
}
}  // namespace vla_pp_NC_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_T_F_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_T_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first true, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_T_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (true)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_T_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second true; the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_F_T_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (true)
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_F_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second false; the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_F_F_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_F_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_F_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second true; the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_NR_T_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (true)
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_NR_T_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (p)};
  return k;
}
}  // namespace narrow_pp_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second false; the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_CD_F_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_CD_F_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_F_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (v == 1 || rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_F_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first constant (true) for the known argument, not constant otherwise, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_CD_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v == 1 || rt ())
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_CD_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second constant (true) for the known argument, not constant otherwise; the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_NC_CD_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v == 1 || rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_NC_CD_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the second is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_NR_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_NR_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second not constant when the argument is unknown (reads it); the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first is reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_NC_NR_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (v > 0)
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_NC_NR_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first never constant (calls a non-constexpr function), the second false; the body is constant.  Called with the constant 1, in a braced initializer of a char local, which narrows unless its source is a constant, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_pp_NC_F_k_const_observe {
constexpr int
f (const int &v)
  pre (rt ())
  pre (false)
{
  return 1;
}

int
use (int p)
{
  char k{f (1)};
  return k;
}
}  // namespace narrow_pp_NC_F_k_const_observe

// --------------------------------------------------------------------------
// A precondition, then contract_assert after the body computes its value: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pa_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
{
  int x = 1;
  contract_assert (rt ());
  return x;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pa_F_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition, then contract_assert after the body computes its value: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pa_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
{
  int x = 1;
  contract_assert (false);
  return x;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pa_NR_F_u_const_observe

// --------------------------------------------------------------------------
// A precondition, then contract_assert after the body computes its value: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pa_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
{
  int x = 1;
  contract_assert (rt ());
  return x;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pa_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition and a postcondition: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pq_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  post (r: rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pq_F_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition and a postcondition: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pq_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  post (r: false)
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pq_NR_F_u_const_observe

// --------------------------------------------------------------------------
// A precondition and a postcondition: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_pq_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  post (r: rt ())
{
  return 1;
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_pq_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition on the called function and one on the function it calls: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_nest_F_NC_u_const_observe {
constexpr int
inner (const int &v)
  pre (rt ())
{
  return 1;
}

constexpr int
f (const int &v)
  pre (false)
{
  return inner (v);
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_nest_F_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition on the called function and one on the function it calls: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_nest_NR_F_u_const_observe {
constexpr int
inner (const int &v)
  pre (false)
{
  return 1;
}

constexpr int
f (const int &v)
  pre (v > 0)
{
  return inner (v);
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_nest_NR_F_u_const_observe

// --------------------------------------------------------------------------
// A precondition on the called function and one on the function it calls: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a const local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace const_local_nest_NR_NC_u_const_observe {
constexpr int
inner (const int &v)
  pre (rt ())
{
  return 1;
}

constexpr int
f (const int &v)
  pre (v > 0)
{
  return inner (v);
}

int
use (int p)
{
  const int k = f (p);
  static_assert (k == 1);
  return k;
}
}  // namespace const_local_nest_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition, then contract_assert after the body computes its value: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pa_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
{
  int x = 1;
  contract_assert (rt ());
  return x;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pa_F_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition, then contract_assert after the body computes its value: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pa_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
{
  int x = 1;
  contract_assert (false);
  return x;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pa_NR_F_u_const_observe

// --------------------------------------------------------------------------
// A precondition, then contract_assert after the body computes its value: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pa_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
{
  int x = 1;
  contract_assert (rt ());
  return x;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pa_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition and a postcondition: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pq_F_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (false)
  post (r: rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pq_F_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition and a postcondition: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pq_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  post (r: false)
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pq_NR_F_u_const_observe

// --------------------------------------------------------------------------
// A precondition and a postcondition: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_pq_NR_NC_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  post (r: rt ())
{
  return 1;
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_pq_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition on the called function and one on the function it calls: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_nest_F_NC_u_const_observe {
constexpr int
inner (const int &v)
  pre (rt ())
{
  return 1;
}

constexpr int
f (const int &v)
  pre (false)
{
  return inner (v);
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_nest_F_NC_u_const_observe

// --------------------------------------------------------------------------
// A precondition on the called function and one on the function it calls: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_nest_NR_F_u_const_observe {
constexpr int
inner (const int &v)
  pre (false)
{
  return 1;
}

constexpr int
f (const int &v)
  pre (v > 0)
{
  return inner (v);
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_nest_NR_F_u_const_observe

// --------------------------------------------------------------------------
// A precondition on the called function and one on the function it calls: the first not constant when the argument is unknown (reads it), the second never constant (calls a non-constexpr function); the body is constant.  Called with an object whose value is not known at compile time, in a constexpr variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constexpr_var_nest_NR_NC_u_const_observe {
constexpr int
inner (const int &v)
  pre (rt ())
{
  return 1;
}

constexpr int
f (const int &v)
  pre (v > 0)
{
  return inner (v);
}

int g = 1;
constexpr int k = f (g);
}  // namespace constexpr_var_nest_NR_NC_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a static local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace static_local_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int
use (int p)
{
  static int k = f (p);
  return k;
}
}  // namespace static_local_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a static local, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace static_local_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int
use (int p)
{
  static int k = f (1);
  return k;
}
}  // namespace static_local_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a namespace-scope const variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_const_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
const int k = f (g);
static_assert (k == 1);
}  // namespace ns_const_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a namespace-scope const variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace ns_const_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
const int k = f (1);
static_assert (k == 1);
}  // namespace ns_const_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a thread_local variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace thread_local_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
thread_local int k = f (g);
}  // namespace thread_local_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a thread_local variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace thread_local_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
thread_local int k = f (1);
}  // namespace thread_local_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a constinit variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constinit_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
constinit int k = f (g);
}  // namespace constinit_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a constinit variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace constinit_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
constinit int k = f (1);
}  // namespace constinit_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a static_assert, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace static_assert_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
static_assert (f (g) == 1);
}  // namespace static_assert_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a static_assert, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace static_assert_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
static_assert (f (1) == 1);
}  // namespace static_assert_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a template argument, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace targ_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
template <int> struct X {};
X<f (g)> x;
}  // namespace targ_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a template argument, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace targ_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
template <int> struct X {};
X<f (1)> x;
}  // namespace targ_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in an enumerator's value, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace enumerator_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
enum E { e = f (g) };
}  // namespace enumerator_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in an enumerator's value, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace enumerator_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
enum E { e = f (1) };
}  // namespace enumerator_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a case label, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace case_label_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
int
use (int s)
{
  switch (s)
    {
    case f (g):
      return 1;
    }
  return 0;
}
}  // namespace case_label_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a case label, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace case_label_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
int
use (int s)
{
  switch (s)
    {
    case f (1):
      return 1;
    }
  return 0;
}
}  // namespace case_label_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in an if constexpr condition, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace if_constexpr_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
int
use ()
{
  if constexpr (f (g) == 1)
    return 1;
  return 0;
}
}  // namespace if_constexpr_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in an if constexpr condition, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace if_constexpr_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
int
use ()
{
  if constexpr (f (1) == 1)
    return 1;
  return 0;
}
}  // namespace if_constexpr_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first not constant when the argument is unknown (reads it), the second false; the body is constant.  Called with an object whose value is not known at compile time, in a braced initializer of a constexpr char variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_constexpr_pp_NR_F_u_const_observe {
constexpr int
f (const int &v)
  pre (v > 0)
  pre (false)
{
  return 1;
}

int g = 1;
constexpr char k{f (g)};
}  // namespace narrow_constexpr_pp_NR_F_u_const_observe

// --------------------------------------------------------------------------
// Two preconditions: the first false, the second never constant (calls a non-constexpr function); the body is constant.  Called with the constant 1, in a braced initializer of a constexpr char variable, under observe.
// The evaluation completes, so the first and the second are each reported, as a warning.
// --------------------------------------------------------------------------
namespace narrow_constexpr_pp_F_NC_k_const_observe {
constexpr int
f (const int &v)
  pre (false)
  pre (rt ())
{
  return 1;
}

int g = 1;
constexpr char k{f (1)};
}  // namespace narrow_constexpr_pp_F_NC_k_const_observe

// --------------------------------------------------------------------------
// A constexpr aggregate whose initializer calls a function with a false precondition, then a returned read of its member (B2-Clang: the read's fold reported a second time): reported once, at the initializer's evaluation; the read adds nothing.  Under observe.
// --------------------------------------------------------------------------
namespace shape_agg_member_read_observe {
constexpr int
f (int v)
  pre (v > 5)
{
  return v;
}

struct S
{
  int a, b;
};

constexpr S v7{f (0), 1};

int
g ()
{
  return v7.a;
}
}  // namespace shape_agg_member_read_observe

// --------------------------------------------------------------------------
// A narrowing braced initializer (int to char) whose source completes apart from its not-constant precondition: a constant whose value fits, and the contract reported once (E225), as the array bound beside it.  Under observe.
// --------------------------------------------------------------------------
namespace shape_m9_brace_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

int
use (const R &r)
{
  char x{nc (r, 1)};
  return x;
}
}  // namespace shape_m9_brace_nc_observe

// --------------------------------------------------------------------------
// The same call as an array bound (M9): a constant bound, and the contract reported once.  Under observe.
// --------------------------------------------------------------------------
namespace shape_m9_bound_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

int
use (const R &r)
{
  char a[nc (r, 1)];
  return sizeof a;
}
}  // namespace shape_m9_bound_nc_observe

// --------------------------------------------------------------------------
// A narrowing braced initializer from a call whose precondition is false: a constant whose value fits, the contract reported once (E225), as the array bound beside it.  Under observe.
// --------------------------------------------------------------------------
namespace shape_m9_brace_false_observe {
constexpr int
fl (int v)
  pre (v > 5)
{
  return v;
}

int
use ()
{
  char x{fl (1)};
  return x;
}
}  // namespace shape_m9_brace_false_observe

// --------------------------------------------------------------------------
// The same call as an array bound (M9): a constant bound, the contract reported once.  Under observe.
// --------------------------------------------------------------------------
namespace shape_m9_bound_false_observe {
constexpr int
fl (int v)
  pre (v > 5)
{
  return v;
}

int
use ()
{
  char a[fl (1)];
  return sizeof a;
}
}  // namespace shape_m9_bound_false_observe

// --------------------------------------------------------------------------
// An int to float braced initializer from a call that completes apart from its not-constant precondition: a constant that fits, the contract reported once (E225).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_float_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

int
use (const R &r)
{
  float x{nc (r, 1)};
  return x;
}
}  // namespace shape_brace_float_nc_observe

// --------------------------------------------------------------------------
// A returned braced list converted to char from a call that completes apart from its not-constant precondition: reported once (E225).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_return_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

char
use (const R &r)
{
  return {nc (r, 1)};
}
}  // namespace shape_brace_return_nc_observe

// --------------------------------------------------------------------------
// A functional cast char{...} of such a call: reported once (E225).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_cast_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

int
use (const R &r)
{
  char x = char{nc (r, 1)};
  return x;
}
}  // namespace shape_brace_cast_nc_observe

// --------------------------------------------------------------------------
// An aggregate's char member braced-initialized from such a call: reported once (E225; N1-Clang).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_agg_char_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

struct A
{
  char c;
};

int
use (const R &r)
{
  A a{nc (r, 1)};
  return a.c;
}
}  // namespace shape_brace_agg_char_nc_observe

// --------------------------------------------------------------------------
// An initializer_list<char> from such a call: the element's narrowing check reports once (E225; N1-Clang); the backing array's initialization adds nothing (GCC-1011).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_il_char_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

int
use (const R &r)
{
  std::initializer_list<char> l{nc (r, 1)};
  return *l.begin ();
}
}  // namespace shape_brace_il_char_nc_observe

// --------------------------------------------------------------------------
// A constexpr char variable braced-initialized from a call whose precondition is false: reported once (E225; the narrowing check and the variable's own evaluation are not two reports).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_constexpr_false_observe {
constexpr int
fl (int v)
  pre (v > 5)
{
  return v;
}

int
use ()
{
  constexpr char x{fl (1)};
  return x;
}
}  // namespace shape_brace_constexpr_false_observe

// --------------------------------------------------------------------------
// A template argument char{...} of a call whose precondition is false: reported once (E225).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_targ_false_observe {
constexpr int
fl (int v)
  pre (v > 5)
{
  return v;
}

template <char>
struct X
{
};

X<char{fl (1)}> x;
}  // namespace shape_brace_targ_false_observe

// --------------------------------------------------------------------------
// A const char local braced-initialized from a call that completes apart from its not-constant precondition: notionally constant, reported once (E225, M7).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_const_local_nc_observe {
struct R
{
  int n;
};

constexpr int
nc (const R &r, int o)
  pre (o < r.n)
{
  return o;
}

int
use (const R &r)
{
  const char x{nc (r, 1)};
  return x;
}
}  // namespace shape_brace_const_local_nc_observe

// --------------------------------------------------------------------------
// A static char local braced-initialized from a call whose precondition is false: reported once (E225, M7).  Under observe.
// --------------------------------------------------------------------------
namespace shape_brace_static_local_false_observe {
constexpr int
fl (int v)
  pre (v > 5)
{
  return v;
}

int
use ()
{
  static char x{fl (1)};
  return x;
}
}  // namespace shape_brace_static_local_false_observe

// --------------------------------------------------------------------------
// A char member's default member initializer calls a function whose precondition is false, and two constexpr variables use it: the definition's narrowing check and each use are separate constructs, so three reports at the one assertion (N1-GCC, N1-Clang, N1-EDG).  Under observe.
// --------------------------------------------------------------------------
namespace shape_nsdmi_observe {
constexpr int
fl (int v)
  pre (v > 5)
{
  return v;
}

struct N
{
  char c{fl (1)};
};

constexpr N n1{};
constexpr N n2{};
}  // namespace shape_nsdmi_observe

// --------------------------------------------------------------------------
// A char parameter's default argument is a braced call whose precondition is false, and two constexpr variables call the function with it: the definition's narrowing check and each use, three reports at the one assertion (N1-GCC, N1-Clang, N1-EDG).  Under observe.
// --------------------------------------------------------------------------
namespace shape_default_arg_observe {
constexpr int
fl (int v)
  pre (v > 5)
{
  return v;
}

constexpr int
d (char c = {fl (1)})
{
  return c;
}

constexpr int u1 = d ();
constexpr int u2 = d ();
}  // namespace shape_default_arg_observe

// --------------------------------------------------------------------------
// A narrowing braced initializer T{fs (5)} in a return-type SFINAE context, fs's precondition false for 5: reported once, and the substitution succeeds (E226 (a)).  Under observe.
// --------------------------------------------------------------------------
namespace sfinae_brace_observe {
constexpr int
fs (int v)
  pre (v < 5)
{
  return v;
}

template <class T>
constexpr int
t (decltype (T{fs (5)}) *)
{
  return 1;
}

template <class T>
constexpr int
t (...)
{
  return 2;
}

static_assert (t<char> (nullptr) == 1);

int
pick ()
{
  return t<char> (nullptr);
}
}  // namespace sfinae_brace_observe

// --------------------------------------------------------------------------
// An array bound T[fs (5)] in the same SFINAE position (M9): reported once, a constant bound, and the substitution succeeds (E226 (a)).  Under observe.
// --------------------------------------------------------------------------
namespace sfinae_bound_observe {
constexpr int
fs (int v)
  pre (v < 5)
{
  return v;
}

template <class T>
constexpr int
t (decltype (sizeof (T[fs (5)])) *)
{
  return 1;
}

template <class T>
constexpr int
t (...)
{
  return 2;
}

static_assert (t<char> (nullptr) == 1);

int
pick ()
{
  return t<char> (nullptr);
}
}  // namespace sfinae_bound_observe

// --------------------------------------------------------------------------
// A template argument fs (sizeof (T) + 4) converted to char, a value that fits, in the same SFINAE position: the conversion's narrowing check and the argument's evaluation are one report, however often the substitution converts it, and the substitution succeeds (E225, E226 (a)).  Under observe.
// --------------------------------------------------------------------------
namespace sfinae_targ_char_observe {
constexpr int
fs (int v)
  pre (v < 5)
{
  return v;
}

template <char>
struct XC
{
};

template <class T>
constexpr int
t (XC<fs (sizeof (T) + 4)> *)
{
  return 1;
}

template <class T>
constexpr int
t (...)
{
  return 2;
}

static_assert (t<char> (nullptr) == 1);

int
pick ()
{
  return t<char> (nullptr);
}
}  // namespace sfinae_targ_char_observe

// Each report on an assertion line, exactly once:
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:69:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:91:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:112:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:134:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:135:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:156:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:157:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:178:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:200:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:201:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:222:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:223:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:245:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:266:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:289:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:310:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:333:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:354:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:376:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:377:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:398:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:399:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:421:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:438:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:454:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:471:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:472:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:488:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:489:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:505:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:522:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:523:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:539:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:540:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:557:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:573:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:591:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:607:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:625:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:641:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:658:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:659:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:675:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:676:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:693:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:710:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:726:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:743:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:744:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:760:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:761:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:777:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:794:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:795:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:811:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:812:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:829:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:845:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:863:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:879:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:897:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:913:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:930:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:931:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:947:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:948:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:965:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:987:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1008:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1030:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1031:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1052:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1053:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1074:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1096:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1097:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1118:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1119:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1141:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1162:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1185:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1206:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1229:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1250:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1272:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1273:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1294:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1295:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1317:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1338:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1358:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1379:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1380:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1400:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1401:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1421:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1442:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1443:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1463:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1464:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1485:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1505:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1527:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1547:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1569:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1589:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1610:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1611:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1631:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1632:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1652:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1655:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1675:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1678:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1698:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1701:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1721:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1722:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1743:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1744:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1765:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1766:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1787:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1794:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1815:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1822:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1843:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1850:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1871:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1874:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1889:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1892:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1907:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1910:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1925:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1926:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1942:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1943:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1959:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1960:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1976:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1983:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:1999:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2006:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2022:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2029:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2045:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2046:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2066:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2067:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2087:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2088:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2105:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2106:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2123:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2124:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2140:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2141:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2157:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2158:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2174:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2175:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2191:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2192:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2208:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2209:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2225:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2226:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2243:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2244:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2261:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2262:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2278:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2279:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2295:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2296:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2321:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2322:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2347:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2348:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2370:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2371:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2393:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2394:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2410:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2411:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2426:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2456:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2480:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2499:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2518:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2542:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2566:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2589:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2613:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2642:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2661:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2680:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2704:[0-9]+: warning: [^\n]*contract condition is not constant[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2723:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2742:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2742:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2742:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2762:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2762:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2762:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2783:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2817:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
// { dg-regexp {[^\n]*matrix-notional-observe-warnings\.C:2851:[0-9]+: warning: [^\n]*contract predicate is false in constant expression[^\n]*\n} }
