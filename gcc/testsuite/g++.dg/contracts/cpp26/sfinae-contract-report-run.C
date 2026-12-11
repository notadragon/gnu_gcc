// sfinae-contract-report.C's candidates, defined and run under the observe
// semantic: each problem is a warning at compile time, once, and the program
// prints the candidate that ran -- the same one as under every other semantic
// (sfinae-contract-report-run-ignore.C prints the same lines).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// { dg-prune-output "In substitution of" }
// { dg-prune-output "In instantiation of" }
// { dg-prune-output "required from here" }
// { dg-prune-output "required by substitution of" }
// { dg-prune-output "required for the satisfaction of" }
// { dg-prune-output "in requirements" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

constexpr int f_brace (int v) pre (v < 5) { return v; }
constexpr int f_bound (int v) pre (v < 5) { return v; }
constexpr int f_targ (int v) pre (v < 5) { return v; }
constexpr int f_dflt_value (int v) pre (v < 5) { return v; }
constexpr int f_enable_if (int v) pre (v < 5) { return v; }
constexpr int f_atomic (int v) pre (v < 5) { return v; }
constexpr int f_requires (int v) pre (v < 5) { return v; }
constexpr int f_partial (int v) pre (v < 5) { return v; }
constexpr int f_not_chosen (int v) pre (v < 5) { return v; }
constexpr int f_targ_fits (int v) pre (v < 5) { return v; }

template <int> struct X {};
template <char> struct XC {};
template <bool C, class R> struct ei { using type = R; };
template <class R> struct ei<false, R> {};

template <class T> const char *brace (decltype (T{f_brace (5)}) *) { return "first"; }
template <class T> const char *brace (...) { return "fallback"; }
template <class T> const char *bound (decltype (sizeof (T[f_bound (sizeof (T) + 4)])) *) { return "first"; }
template <class T> const char *bound (...) { return "fallback"; }
template <class T> const char *targ (X<f_targ (sizeof (T) + 4)> *) { return "first"; }
template <class T> const char *targ (...) { return "fallback"; }
template <class T> const char *targ_fits (XC<f_targ_fits (sizeof (T) + 4)> *) { return "first"; }
template <class T> const char *targ_fits (...) { return "fallback"; }
template <class T, int = f_dflt_value (sizeof (T) + 4)> const char *dflt_value (int) { return "first"; }
template <class T> const char *dflt_value (...) { return "fallback"; }
template <class T> typename ei<(f_enable_if (sizeof (T) + 4) > 0), const char *>::type enable_if (int) { return "first"; }
template <class T> const char *enable_if (...) { return "fallback"; }
template <class T> requires (f_atomic (sizeof (T) + 4) > 0) const char *atomic (int) { return "first"; }
template <class T> const char *atomic (...) { return "fallback"; }
template <class T> requires requires { T{f_requires (5)}; } const char *req (int) { return "first"; }
template <class T> const char *req (...) { return "fallback"; }
template <class T, class = void> struct partial { static constexpr const char *v = "fallback"; };
template <class T> struct partial<T, decltype (void (T{f_partial (5)}))> { static constexpr const char *v = "first"; };
template <class T> const char *not_chosen (decltype (T{f_not_chosen (5)}) *, long) { return "first"; }
template <class T> const char *not_chosen (T *, int) { return "second"; }

int
main ()
{
  __builtin_printf ("brace %s\n", brace<char> (nullptr));
  __builtin_printf ("bound %s\n", bound<char> (nullptr));
  __builtin_printf ("targ %s\n", targ<char> (nullptr));
  __builtin_printf ("targ_fits %s\n", targ_fits<char> (nullptr));
  __builtin_printf ("dflt_value %s\n", dflt_value<char> (0));
  __builtin_printf ("enable_if %s\n", enable_if<char> (0));
  __builtin_printf ("atomic %s\n", atomic<char> (0));
  __builtin_printf ("req %s\n", req<char> (0));
  __builtin_printf ("partial %s\n", partial<char>::v);
  __builtin_printf ("not_chosen %s\n", not_chosen<char> (nullptr, 0));
}

// { dg-output "brace first\[\n\r\]+bound first\[\n\r\]+targ first\[\n\r\]+targ_fits first\[\n\r\]+dflt_value first\[\n\r\]+enable_if first\[\n\r\]+atomic first\[\n\r\]+req first\[\n\r\]+partial first\[\n\r\]+not_chosen second" }

// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:16:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:17:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:18:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:19:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:20:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:21:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:22:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:23:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:24:[0-9]+: warning: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report-run\.C:25:[0-9]+: warning: contract predicate is false in constant expression\n} }
