// E226 (a): a contract violation in a constant evaluation in the immediate
// context of a substitution of template arguments is reported -- an error
// under a terminating semantic, a warning under observe -- once, and the
// substitution succeeds: a contract never makes the expression non-constant
// (E225, M9), so the semantic never changes which candidate is chosen.  Each
// context has a callee of its own; each expected report one dg-regexp, which
// prunes one, so a second is an excess error.  The static_asserts pin the
// chosen candidate under every semantic: the first candidate returns a P,
// the fallback an F.  Most cases only declare their templates, so only the
// substitution evaluates the contract.  A candidate that substitution keeps
// but overload resolution does not choose is reported too: the evaluation
// happened.  A signature substituted again (another call, the context of a
// diagnostic) does not report again; one substituted with other arguments
// does.  The noexcept-specifier and if constexpr cases are not immediate
// contexts and report once for each specialization.
// sfinae-contract-report-quick-enforce.C, -observe.C and -ignore.C include
// this file; -run.C and -run-ignore.C run the chosen candidates.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce -O0" }
// The call context and the explanation are not what this tests.
// { dg-prune-output "In substitution of" }
// { dg-prune-output "In instantiation of" }
// { dg-prune-output "required from here" }
// { dg-prune-output "required by substitution of" }
// { dg-prune-output "required for the satisfaction of" }
// { dg-prune-output "in requirements" }
// { dg-prune-output "in 'constexpr' expansion of" }
// { dg-prune-output "the comparison reduces to" }

// Each case's callee: its precondition is false for 5.
constexpr int f_brace (int v) pre (v < 5) { return v; }
constexpr int f_brace_def (int v) pre (v < 5) { return v; }
constexpr int f_bound (int v) pre (v < 5) { return v; }
constexpr int f_bound_dep (int v) pre (v < 5) { return v; }
constexpr int f_targ (int v) pre (v < 5) { return v; }
constexpr int f_dflt_type (int v) pre (v < 5) { return v; }
constexpr int f_dflt_value (int v) pre (v < 5) { return v; }
constexpr int f_alias (int v) pre (v < 5) { return v; }
constexpr int f_enable_if (int v) pre (v < 5) { return v; }
constexpr int f_atomic (int v) pre (v < 5) { return v; }
constexpr int f_requires (int v) pre (v < 5) { return v; }
constexpr int f_concept (int v) pre (v < 5) { return v; }
constexpr int f_noexcept (int v) pre (v < 5) { return v; }
constexpr int f_partial (int v) pre (v < 5) { return v; }
constexpr int f_not_chosen (int v) pre (v < 5) { return v; }
constexpr int f_two_args (int v) pre (v < 5) { return v; }
constexpr int f_noexcept_spec (int v) pre (v < 5) { return v; }
constexpr int f_if_constexpr (int v) pre (v < 5) { return v; }
constexpr int f_targ_fits (int v) pre (v < 5) { return v; }
constexpr int f_targ_nofit (int v) pre (v < 5) { return v; }
constexpr int f_targ_def (int v) pre (v < 5) { return v; }
constexpr int f_targ_char_def (int v) pre (v < 5) { return v; }

// Which candidate was chosen: the first returns a P, the fallback an F.
struct P { char c[1]; };
struct F { char c[2]; };
template <int> struct X {};
template <char> struct XC {};
template <bool> struct B {};
template <bool C, class R> struct ei { using type = R; };
template <class R> struct ei<false, R> {};
template <bool C, class R> using ei_t = typename ei<C, R>::type;

// A narrowing braced initializer (int to char): declarations only, so only
// the substitution evaluates it.
template <class T> P brace (decltype (T{f_brace (5)}) *);
template <class T> F brace (...);
static_assert (sizeof (brace<char> (nullptr)) == sizeof (P));

// The same with definitions, called from two functions and in an unevaluated
// operand: the signature is substituted more than once, reported once.
template <class T> P brace_def (decltype (T{f_brace_def (5)}) *) { return {}; }
template <class T> F brace_def (...) { return {}; }
int use_brace_def_1 () { return sizeof (brace_def<char> (nullptr)); }
int use_brace_def_2 () { return sizeof (brace_def<char> (nullptr)); }
static_assert (sizeof (brace_def<char> (nullptr)) == sizeof (P));

// An array bound not dependent on T, evaluated where the template is defined:
// a constant bound (M9), not a VLA.
template <class T> P bound (decltype (sizeof (T[f_bound (5)])) *);
template <class T> F bound (...);
static_assert (sizeof (bound<char> (nullptr)) == sizeof (P));

// An array bound evaluated by the substitution.
template <class T> P bound_dep (decltype (sizeof (T[f_bound_dep (sizeof (T) + 4)])) *);
template <class T> F bound_dep (...);
static_assert (sizeof (bound_dep<char> (nullptr)) == sizeof (P));

// A template argument (a converted constant expression).
template <class T> P targ (X<f_targ (sizeof (T) + 4)> *);
template <class T> F targ (...);
static_assert (sizeof (targ<char> (nullptr)) == sizeof (P));

// A template argument converted to a narrower type (int to char).  The
// substitution converts it for the function type and again for the
// parameter's declaration: one violation.  9 fits: the first candidate.
template <class T> P targ_fits (XC<f_targ_fits (sizeof (T) + 4)> *);
template <class T> F targ_fits (...);
static_assert (sizeof (targ_fits<char> (nullptr)) == sizeof (P));
// 1004 does not fit.  The contract does not make the source non-constant,
// so it is judged on its value under every semantic (E225): the conversion
// narrows, the substitution fails, and the fallback is chosen -- the
// violation still reported, once.  GCC chooses the first candidate under
// every semantic, with or without contracts: the narrowing of a
// value-dependent template argument is never checked (GCC-1015).
template <class T> P targ_nofit (XC<f_targ_nofit (sizeof (T) + 1003)> *);
template <class T> F targ_nofit (...);
static_assert (sizeof (targ_nofit<char> (nullptr)) == sizeof (F)); // { dg-bogus "static assertion failed" "GCC-1015" { xfail *-*-* } }
// Template arguments of constexpr definitions called in a constant
// expression: instantiating the definition substitutes the signature again,
// and the argument has the value the substitution found there too.
template <class T> constexpr int targ_def (X<f_targ_def (sizeof (T) + 4)> *) { return 1; }
template <class T> constexpr int targ_def (...) { return 2; }
static_assert (targ_def<char> (nullptr) == 1);
template <class T> constexpr int targ_char_def (XC<f_targ_char_def (sizeof (T) + 4)> *) { return 1; }
template <class T> constexpr int targ_char_def (...) { return 2; }
static_assert (targ_char_def<char> (nullptr) == 1);

// Default template arguments, a type and a value.
template <class T, class = decltype (T{f_dflt_type (5)})> P dflt_type (int);
template <class T> F dflt_type (...);
static_assert (sizeof (dflt_type<char> (0)) == sizeof (P));
template <class T, int = f_dflt_value (sizeof (T) + 4)> P dflt_value (int);
template <class T> F dflt_value (...);
static_assert (sizeof (dflt_value<char> (0)) == sizeof (P));

// An alias template.
template <class T> using alias_t = decltype (T{f_alias (5)});
template <class T> P alias (alias_t<T> *);
template <class T> F alias (...);
static_assert (sizeof (alias<char> (nullptr)) == sizeof (P));

// An enable_if-style alias template on a constant condition.
template <class T> ei_t<(f_enable_if (sizeof (T) + 4) > 0), P> enable_if (int);
template <class T> F enable_if (...);
static_assert (sizeof (enable_if<char> (0)) == sizeof (P));

// A requires-clause's atomic constraint, a requires-expression and a concept.
template <class T> requires (f_atomic (sizeof (T) + 4) > 0) P atomic (int);
template <class T> F atomic (...);
static_assert (sizeof (atomic<char> (0)) == sizeof (P));
template <class T> requires requires { T{f_requires (5)}; } P req (int);
template <class T> F req (...);
static_assert (sizeof (req<char> (0)) == sizeof (P));
template <class T> concept narrows_not = requires { T{f_concept (5)}; };
template <narrows_not T> P concept_ (int);
template <class T> F concept_ (...);
static_assert (sizeof (concept_<char> (0)) == sizeof (P));

// A noexcept operand.
template <class T> P noex (B<noexcept (T{f_noexcept (5)})> *);
template <class T> F noex (...);
static_assert (sizeof (noex<char> (nullptr)) == sizeof (P));

// A class template partial specialization.
template <class T, class = void> struct partial { static constexpr int v = 2; };
template <class T> struct partial<T, decltype (void (T{f_partial (5)}))> { static constexpr int v = 1; };
static_assert (partial<char>::v == 1);

// A candidate that substitution keeps but overload resolution does not
// choose (the second is the better match for 0): still reported, once.
template <class T> P not_chosen (decltype (T{f_not_chosen (5)}) *, long);
template <class T> F not_chosen (T *, int);
static_assert (sizeof (not_chosen<char> (nullptr, 0)) == sizeof (F));

// Two substitutions with different arguments are two violations.
template <class T> P two_args (decltype (T{f_two_args (5)}) *);
template <class T> F two_args (...);
static_assert (sizeof (two_args<char> (nullptr)) == sizeof (P));
static_assert (sizeof (two_args<signed char> (nullptr)) == sizeof (P));

// Not immediate contexts: a noexcept-specifier and if constexpr, each
// evaluated once for each specialization.
template <class T> int noexcept_spec () noexcept (f_noexcept_spec (sizeof (T) + 4) > 0) { return 1; }
bool noexcept_spec_1 = noexcept (noexcept_spec<char> ());
bool noexcept_spec_2 = noexcept (noexcept_spec<char> ());
template <class T> int if_constexpr () { if constexpr (f_if_constexpr (sizeof (T) + 4) > 0) return 1; else return 2; }
int use_if_constexpr () { return if_constexpr<char> () + if_constexpr<char> (); }

// Once each, and twice for two_args.
// { dg-regexp {[^\n]*sfinae-contract-report\.C:31:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:32:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:33:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:34:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:35:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:36:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:37:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:38:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:39:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:40:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:41:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:42:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:43:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:44:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:45:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:46:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:46:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:47:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:48:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:49:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:50:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:51:[0-9]+: error: contract predicate is false in constant expression\n} }
// { dg-regexp {[^\n]*sfinae-contract-report\.C:52:[0-9]+: error: contract predicate is false in constant expression\n} }
