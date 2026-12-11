/* C++ contracts.

   Copyright (C) 2020-2026 Free Software Foundation, Inc.
   Originally by Jeff Chapman II (jchapman@lock3software.com) for proposed
   C++20 contracts.
   Rewritten for C++26 contracts by:
     Nina Ranns (dinka.ranns@googlemail.com)
     Iain Sandoe (iain@sandoe.co.uk)
     Ville Voutilainen (ville.voutilainen@gmail.com).

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3, or (at your option)
any later version.

GCC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "cp-tree.h"
#include "stringpool.h"
#include "diagnostic.h"
#include "options.h"
#include "contracts.h"
#include "tree.h"
#include "tree-inline.h"
#include "attribs.h"
#include "tree-iterator.h"
#include "print-tree.h"
#include "stor-layout.h"
#include "intl.h"
#include "cgraph.h"
#include "opts.h"
#include "output.h"
#include "predict.h"
#include "file-prefix-map.h"

/*  Design notes.

  There are three phases:
    1. Parsing and semantic checks.
       Most of the code for this is in the parser, with helpers provided here.
    2. Emitting contract assertion AST nodes into function bodies.
       This is initiated from "finish_function ()"
    3. Lowering the contract assertion AST nodes to control flow, constant
       data and calls to the violation handler.
       This is initiated from "cp_genericize ()".

  The organisation of the code in this file is intended to follow those three
  phases where possible.

  Contract Assertion State
  ========================

  contract_assert () does not require any special handling and can be
  represented directly by AST inserted in the function body.

  'pre' and 'post' function contract specifiers require most of the special
  handling, since they must be tracked across re-declarations of functions and
  there are constraints on how such specifiers may change in these cases.

  The contracts specification identifies a "first declaration" of any given
  function - which is the first encountered when parsing a given TU.
  Subsequent re-declarations may not add or change the function contract
  specifiers from any introduced on this first declaration.  It is, however,
  permitted to omit specifiers on re-declarations.

  Since the implementation of GCC's (re-)declarations is a destructive merge
  we need to keep some state on the side to determine whether the re-declaration
  rules are met.  In this current design we have chosen not to add another tree
  to each function decl but, instead, keep a map from function decl to contract
  specifier state.  In this state we record the 'first declaration' specifiers
  which are used to validate re-declaration(s) and to report the initial state
  in diagnostics.

  We need (for example) to compare
    pre ( x > 2 ) equal to
    pre ( z > 2 ) when x and z refer to the same function parameter in a
    re-declaration.

  The mechanism used to determine if two contracts are the same is to compare
  the folded trees.  This makes use of current compiler machinery, rather than
  constructing some new AST comparison scheme.  However, it does introduce an
  additional complexity in that we need to defer such comparison until parsing
  is complete - and function contract specifiers in class declarations must be
  deferred parses, since it is also permitted for specifiers to refer to class
  members.

  When we encounter a definition, the parameter names in a function decl are
  re-written to match those of the definition (thus the expected names will
  appear in debug information etc).  At this point, we also need to re-map
  any function parameter names that appear in function contract specifiers
  to agree with those of the definition - although we intend to keep the
  'first declaration' record consistent for diagnostics.

  Since we shared some code from the C++2a contracts implementation, pre and
  post specifiers are represented by chains of attributes, where the payload
  of the attribute is an AST node.  However during the parse, these are not
  inserted into the function bodies, but kept in the decl-keyed state described
  above.  A future improvement planned here is to store the specifiers using a
  tree vec instead of the attribute list.

  Emitting contract AST
  =====================

  When we reach `finish_function ()` and therefore are committed to potentially
  emitting code for an instance, we build a new variant of the function body
  with the pre-condition AST inserted before the user's function body, and the
  post condition AST (if any) linked into the function return.

  Lowering the contract assertion AST
  ===================================

  In all cases (pre, post, contract_assert) the AST node is lowered to control
  flow and (potentially) calls to the violation handler and/or termination.
  This is done during `cp_genericize ()`.  In the current implementation, the
  decision on the control flow is made on the basis of the setting of a command-
  line flag that determines a TU-wide contract evaluation semantic, which has
  the following initial set of behaviours:

    'ignore'	    : contract assertion AST is lowered to 'nothing',
		      i.e. omitted.
    'enforce'	    : contract assertion AST is lowered to a check, if this
		      fails a violation handler is called, followed by
		      std::terminate().
    'quick_enforce' : contract assertion AST is lowered to a check, if this
		      fails, std::terminate () is called.
    'observe'	    : contract assertion AST is lowered to a check, if this
		      fails, a violation handler is called, the code then
		      continues.

  In each case, the "check" might be a simple 'if' (when it is determined that
  the assertion condition does not throw) or the condition evaluation will be
  wrapped in a try-catch block that treats any exception thrown when evaluating
  the check as equivalent to a failed check.  It is noted in the violation data
  object whether a check failed because of an exception raised in evaluation.

  At present, a simple (but potentially space-inefficient) scheme is used to
  store constant data objects that represent the read-only data for the
  violation.  The exact form of this is subject to revision as it represents
  ABI that must be agreed between implementations (as of this point, that
  discussion is not yet concluded).  */

/* Contract matching.  */

bool comparing_contracts;

/* True if the contract is valid.  */

static bool
contract_valid_p (tree contract)
{
  return CONTRACT_CONDITION (contract) != error_mark_node;
}

/* True if every contract in CONTRACTS parsed.  Only meaningful once they
   have been: a DEFERRED_PARSE condition is not error_mark_node, so an
   unparsed contract reads as valid here.  */

static bool
contract_all_valid_p (tree contracts)
{
  if (!contracts)
    return true;

  for (tree contract : tree_vec_range (contracts))
    if (!contract_valid_p (contract))
      return false;
  return true;
}

/* Compare the contract conditions of OLD_CONTRACT and NEW_CONTRACT.
   Returns false if the conditions are equivalent, and true otherwise.  */

static bool
mismatched_contracts_p (tree old_contract, tree new_contract)
{
  /* Different kinds of contracts do not match.  */
  if (TREE_CODE (old_contract) != TREE_CODE (new_contract))
    {
      auto_diagnostic_group d;
      error_at (EXPR_LOCATION (new_contract),
		"mismatched contract specifier in declaration");
      inform (EXPR_LOCATION (old_contract), "previous contract here");
      return true;
    }

  /* A deferred contract tentatively matches.  */
  if (CONTRACT_CONDITION_DEFERRED_P (new_contract))
    return false;

  /* A postcondition's result-name-introducer is part of the token sequence
     the one-definition rule compares: both have one, or neither does.  */
  if (POSTCONDITION_P (old_contract)
      && ((POSTCONDITION_IDENTIFIER (old_contract) == NULL_TREE)
	  != (POSTCONDITION_IDENTIFIER (new_contract) == NULL_TREE)))
    {
      auto_diagnostic_group d;
      error_at (EXPR_LOCATION (new_contract),
		"mismatched postcondition result name in declaration");
      inform (EXPR_LOCATION (old_contract), "previous contract here");
      return true;
    }

  /* A condition already diagnosed as erroneous is not compared again
     (GCC-938).  */
  if (CONTRACT_CONDITION (old_contract) == error_mark_node
      || CONTRACT_CONDITION (new_contract) == error_mark_node)
    return false;

  /* Compare the conditions of the contracts as written, not folded: the
     one-definition rule compares token sequences, and two conditions that
     fold to the same value need not be the same.  */
  bool saved_comparing_contracts = comparing_contracts;
  comparing_contracts = true;
  bool matching_p = cp_tree_equal (CONTRACT_CONDITION (old_contract),
				   CONTRACT_CONDITION (new_contract));
  comparing_contracts = saved_comparing_contracts;

  if (!matching_p)
    {
      auto_diagnostic_group d;
      error_at (EXPR_LOCATION (CONTRACT_CONDITION (new_contract)),
		"mismatched contract condition in declaration");
      inform (EXPR_LOCATION (CONTRACT_CONDITION (old_contract)),
	      "previous contract here");
      return true;
    }

  /* Both are terminating contract assertions, or neither is (P4451): both
     have an assertion-control-specifier or neither does.  */
  if (CONTRACT_TERMINATING_P (old_contract)
      != CONTRACT_TERMINATING_P (new_contract))
    {
      auto_diagnostic_group d;
      error_at (EXPR_LOCATION (new_contract),
		"mismatched assertion-control-specifier in declaration");
      inform (EXPR_LOCATION (old_contract), "previous contract here");
      return true;
    }

  return false;
}

/* Compare the contract specifiers of OLDDECL and NEWDECL. Returns true
   if the contracts match, and false if they differ.  */

static bool
match_contract_specifiers (location_t oldloc, tree old_contracts,
			   location_t newloc, tree new_contracts)
{
  /* Contracts only match if they are both specified.  */
  if (!old_contracts || !new_contracts)
    return true;

  int old_len = TREE_VEC_LENGTH (old_contracts);
  int new_len = TREE_VEC_LENGTH (new_contracts);

  /* If we don't have the same number, the contracts don't match.  */
  if (old_len != new_len)
    {
      auto_diagnostic_group d;
      error_at (newloc,
		"declaration has a different number of contracts than "
		"previously declared");
      inform (oldloc,
	      new_len > old_len
	      ? "previous declaration with fewer contracts here"
	      : "previous declaration with more contracts here");
      return false;
    }

  /* Compare each contract in turn.  */
  for (int ix = 0; ix < MIN (old_len, new_len); ix++)
    {
      tree old_contract = TREE_VEC_ELT (old_contracts, ix);
      tree new_contract = TREE_VEC_ELT (new_contracts, ix);

      /* If either contract is ill-formed, skip the rest of the comparison,
	 since we've already diagnosed an error.  */
      if (!contract_valid_p (new_contract) || !contract_valid_p (old_contract))
	return false;

      if (mismatched_contracts_p (old_contract, new_contract))
	return false;
    }


  return true;
}

/* Return true if CONTRACT is checked under the current semantic.  */

static bool
contract_active_p (tree contract)
{
  return get_evaluation_semantic (contract) != CES_IGNORE;
}

/* Return true if any contract of FNDECL is checked under the
   current semantic.  */

static bool
contract_any_active_p (tree fndecl)
{
  tree contracts = get_fn_contract_specifiers (fndecl);
  if (!contracts)
    return false;

  for (tree contract : tree_vec_range (contracts))
    if (contract_active_p (contract))
      return true;
  return false;
}

/* True if FNDECL has any checked contracts whose TREE_CODE is
   C.  */

static bool
has_active_contract_condition (tree fndecl, tree_code c)
{
  tree contracts = get_fn_contract_specifiers (fndecl);
  if (!contracts)
    return false;

  for (tree contract : tree_vec_range (contracts))
    if (TREE_CODE (contract) == c && contract_active_p (contract))
      return true;
  return false;
}

/* True if FNDECL has any checked or assumed preconditions.  */

static bool
has_active_preconditions (tree fndecl)
{
  return has_active_contract_condition (fndecl, PRECONDITION_STMT);
}

/* True if FNDECL has any checked or assumed postconditions.  */

static bool
has_active_postconditions (tree fndecl)
{
  return has_active_contract_condition (fndecl, POSTCONDITION_STMT);
}

/* True if evaluating FNDECL's postconditions could exit via an exception, so
   the returned object -- which exists by the time they run -- has to be
   destroyed on that path.

   Only "observe" and "enforce" let an exception out of a handler call:
   "ignore" and "assume" never evaluate the predicate, "quick_enforce"
   terminates without calling the handler at all, and the P4298 "noexcept_"
   variants call it under noexcept, so a throw there terminates rather than
   propagating.  all_contracts_statically_nonthrowing already draws exactly
   that line, and is conservative about the two ways the semantic can change
   under us at runtime: a P3595 dynamic selector (CONTRACT_DYNAMIC) or an
   assertion-control label (CONTRACT_LABEL).

   Upstream has no per-assertion semantics to consult -- one global
   -fcontract-evaluation-semantic and no noexcept_ variants -- so it can only
   answer this for the whole translation unit.  */

static bool
postconditions_may_throw_p (tree fndecl)
{
  if (!flag_exceptions || !has_active_postconditions (fndecl))
    return false;

  return !all_contracts_statically_nonthrowing (get_fn_contract_specifiers
						(fndecl), fndecl,
						POSTCONDITION_STMT);
}

/* Return true if any contract in CONTRACTS is not yet parsed.  */

bool
contract_any_deferred_p (tree contracts)
{
  if (!contracts)
    return false;

  for (tree contract : tree_vec_range (contracts))
    if (CONTRACT_CONDITION_DEFERRED_P (contract))
      return true;
  return false;
}

/* Returns true if function decl FNDECL has contracts and we need to
   process them for the purposes of either building caller or definition
   contract checks.
   This function does not take into account whether caller or definition
   side checking is enabled. Those checks will be done from the calling
   function which will be able to determine whether it is doing caller
   or definition contract handling.  */

static bool
handle_contracts_p (tree fndecl)
{
  return (flag_contracts
	  && !processing_template_decl
	  && (CONTRACT_HELPER (fndecl) == ldf_contract_none)
	  && contract_any_active_p (fndecl));
}

/* For use with the tree inliner. This preserves non-mapped local variables,
   such as postcondition result variables, during remapping.  */

static tree
retain_decl (tree decl, copy_body_data *)
{
  return decl;
}

/* Lookup a name in std::, or inject it.  */

static tree
lookup_std_type (tree name_id)
{
  tree res_type = lookup_qualified_name
    (std_node, name_id, LOOK_want::TYPE | LOOK_want::HIDDEN_FRIEND);

  if (TREE_CODE (res_type) == TYPE_DECL)
    res_type = TREE_TYPE (res_type);
  else
    {
      push_nested_namespace (std_node);
      res_type = make_class_type (RECORD_TYPE);
      create_implicit_typedef (name_id, res_type);
      DECL_SOURCE_LOCATION (TYPE_NAME (res_type)) = BUILTINS_LOCATION;
      DECL_CONTEXT (TYPE_NAME (res_type)) = current_namespace;
      TREE_PUBLIC (TYPE_NAME (res_type)) = true;
      pushdecl_namespace_level (TYPE_NAME (res_type), /*hidden*/true);
      pop_nested_namespace (std_node);
    }
  return res_type;
}

/* Get constract_assertion_kind of the specified contract. Used when building
  contract_violation object.  */

static contract_assertion_kind
get_contract_assertion_kind (tree contract)
{
  if (CONTRACT_ASSERTION_KIND (contract))
    {
      tree s = CONTRACT_ASSERTION_KIND (contract);
      tree i = (TREE_CODE (s) == INTEGER_CST) ? s
					      : DECL_INITIAL (STRIP_NOPS (s));
      gcc_checking_assert (!type_dependent_expression_p (s) && i);
      return (contract_assertion_kind) tree_to_uhwi (i);
    }

  switch (TREE_CODE (contract))
  {
    case ASSERTION_STMT:	return CAK_ASSERT;
    case PRECONDITION_STMT:	return CAK_PRE;
    case POSTCONDITION_STMT:	return CAK_POST;
    default: break;
  }

  gcc_unreachable ();
}

/* Get contract_evaluation_semantic of the specified contract.  */

contract_evaluation_semantic
get_evaluation_semantic (const_tree contract)
{
  if (CONTRACT_EVALUATION_SEMANTIC (contract))
    {
      tree s = CONTRACT_EVALUATION_SEMANTIC (contract);
      tree i = (TREE_CODE (s) == INTEGER_CST) ? s
					      : DECL_INITIAL (STRIP_NOPS (s));
      gcc_checking_assert (!type_dependent_expression_p (s) && i);
      switch (contract_evaluation_semantic ev =
	      (contract_evaluation_semantic) tree_to_uhwi (i))
	{
	/* This needs to be kept in step with any added semantics.  */
	case CES_IGNORE:
	case CES_OBSERVE:
	case CES_ENFORCE:
	case CES_QUICK:
	  return ev;
	default:
	  break;
	}
    }

  gcc_unreachable ();
}

/* Get location of the last contract in CONTRACTS.  */

static location_t
get_contract_end_loc (tree contracts)
{
  gcc_checking_assert (contracts && TREE_VEC_LENGTH (contracts) > 0);
  tree last = TREE_VEC_ELT (contracts, TREE_VEC_LENGTH (contracts) - 1);
  return EXPR_LOCATION (last);
}

/* Build the contract specifiers for a function from CONTRACTS, which are in
   source order.  Returns NULL_TREE when there are none.  */

tree
build_contract_specifiers (vec<tree, va_gc> *contracts)
{
  unsigned len = vec_safe_length (contracts);
  if (!len)
    return NULL_TREE;

  tree specs = make_tree_vec (len);
  for (unsigned ix = 0; ix < len; ix++)
    TREE_VEC_ELT (specs, ix) = (*contracts)[ix];
  return specs;
}

/* Append the contract specifiers in SECOND to those in FIRST, either of
   which may be NULL_TREE.  Neither input is modified.  */

tree
contract_specifiers_concat (tree first, tree second)
{
  if (!first)
    return second;
  if (!second)
    return first;

  int flen = TREE_VEC_LENGTH (first);
  int slen = TREE_VEC_LENGTH (second);
  tree specs = make_tree_vec (flen + slen);
  for (int ix = 0; ix < flen; ix++)
    TREE_VEC_ELT (specs, ix) = TREE_VEC_ELT (first, ix);
  for (int ix = 0; ix < slen; ix++)
    TREE_VEC_ELT (specs, flen + ix) = TREE_VEC_ELT (second, ix);
  return specs;
}

struct GTY(()) contract_decl
{
  tree contract_specifiers;
  location_t note_loc;
};

/* Hash a key of the maps below by something a precompiled header preserves:
   writing one moves every tree, and a table hashed on the old addresses
   finds almost nothing when read back (PCH is not rehashed).  A decl or a
   type hashes by its uid, an identifier by its spelling; anything else --
   a contract statement, say, which never outlives the function it is
   in -- by its address.  */

struct contract_pch_hash : ggc_ptr_hash <tree_node>
{
  static hashval_t hash (tree t)
  {
    if (DECL_P (t))
      return DECL_UID (t);
    if (TYPE_P (t))
      return TYPE_UID (t);
    if (identifier_p (t))
      return IDENTIFIER_HASH_VALUE (t);
    return ggc_ptr_hash <tree_node>::hash (t);
  }
};

struct contract_decl_traits
  : simple_hashmap_traits <contract_pch_hash, contract_decl> {};
struct pch_traits
  : simple_hashmap_traits <contract_pch_hash, tree> {};

static GTY(()) hash_map<tree, contract_decl, contract_decl_traits>
  *contract_decl_map;

/* True if a use of `this' at the current point is in a contract predicate,
   where [expr.prim.this] combines const with the cv-qualifiers of its type --
   and so of the object it points to, whether reached explicitly or through an
   implicit member access.  */

bool
contract_this_is_const_p (void)
{
  return flag_contracts && processing_contract_condition;
}

/* Return PTR, a value of `this', as a pointer to const: the type `this' has
   within a contract predicate.  */

tree
contract_const_this (tree ptr)
{
  if (ptr == NULL_TREE || ptr == error_mark_node)
    return ptr;
  tree type = TREE_TYPE (ptr);
  if (!type || !TYPE_PTR_P (type) || CP_TYPE_CONST_P (TREE_TYPE (type)))
    return ptr;
  tree obj = TREE_TYPE (type);
  obj = cp_build_qualified_type (obj, cp_type_quals (obj) | TYPE_QUAL_CONST);
  return build_nop (build_pointer_type (obj), ptr);
}

/* Converts a contract condition to bool and ensures it has a location.  */

tree
finish_contract_condition (cp_expr condition)
{
  if (!condition || error_operand_p (condition))
    return condition;

  /* Ensure we have the condition location saved in case we later need to
     emit a conversion error during template instantiation and wouldn't
     otherwise have it.  This differs from maybe_wrap_with_location in that
     it allows wrappers on EXCEPTIONAL_CLASS_P which includes CONSTRUCTORs.  */
  if (!CAN_HAVE_LOCATION_P (condition)
      && condition.get_location () != UNKNOWN_LOCATION)
    {
      tree_code code
	= (((CONSTANT_CLASS_P (condition) && TREE_CODE (condition) != STRING_CST)
	    || (TREE_CODE (condition) == CONST_DECL && !TREE_STATIC (condition)))
	  ? NON_LVALUE_EXPR : VIEW_CONVERT_EXPR);
      condition = build1_loc (condition.get_location (), code,
			      TREE_TYPE (condition), condition);
      EXPR_LOCATION_WRAPPER_P (condition) = true;
    }

  /* A parameter pack named in the predicate must be expanded within it, as in
     any other expression.  */
  if (check_for_bare_parameter_packs (condition))
    return error_mark_node;

  if (type_dependent_expression_p (condition))
    return condition;

  return condition_conversion (condition);
}

/* True when TYPE is a reference type, or a pack expansion whose pattern is
   one.  A reference cannot be cv-qualified; cp_build_qualified_type recurses
   through a pack expansion into its pattern, so both spellings have to be
   recognized together.  */

static bool
contract_ref_or_ref_pack_p (tree type)
{
  if (!type || type == error_mark_node)
    return false;
  if (TREE_CODE (type) == TYPE_PACK_EXPANSION)
    type = PACK_EXPANSION_PATTERN (type);
  return type && type != error_mark_node && TYPE_REF_P (type);
}

/* Wrap the DECL into VIEW_CONVERT_EXPR representing const qualified version
   of the declaration.  */

tree
view_as_const (tree decl)
{
  if (decl
      && !CP_TYPE_CONST_P (TREE_TYPE (decl))
      /* A reference type cannot be cv-qualified, and there is nothing here to
	 constify: a reference is immutable already, and access *through* it is
	 constified where it is dereferenced, on the REFERENCE_REF below.

	 This is reachable only for a function parameter PACK of reference
	 type.  A non-pack reference parameter reaches this as an already
	 dereferenced REFERENCE_REF, whose type is the referent's, so it never
	 gets here.  A pack element is still a bare PARM_DECL at this point,
	 because the pack has not been expanded, and its type is a
	 TYPE_PACK_EXPANSION whose PATTERN is the reference -- which is why
	 testing the type itself is not enough: cp_build_qualified_type
	 recurses into the pattern, so the reference check fires in there and
	 the hard error ("'const' qualifiers cannot be applied to 'Args&'")
	 rejected a well-formed program.  PR c++/126878, and PR c++/126039 for
	 the `auto&&...' spelling of the same thing.

	 Leaving the pack alone is correct rather than merely quiet: at
	 instantiation each expanded element is an ordinary reference
	 parameter and is constified through the usual path.  */
      && !contract_ref_or_ref_pack_p (TREE_TYPE (decl)))
    {
      gcc_checking_assert (!contract_const_wrapper_p (decl));
      tree ctype = TREE_TYPE (decl);
      location_t loc =
	  EXPR_P (decl) ? EXPR_LOCATION (decl) : DECL_SOURCE_LOCATION (decl);
      ctype = cp_build_qualified_type (ctype, (cp_type_quals (ctype)
					       | TYPE_QUAL_CONST));
      decl = build1 (VIEW_CONVERT_EXPR, ctype, decl);
      SET_EXPR_LOCATION (decl, loc);
      /* Mark the VCE as contract const wrapper.  */
      CONST_WRAPPER_P (decl) = true;
    }
  return decl;
}

/* True if DECL is declared in one of the binding levels between the current
   one and CONTRACT_LEVEL, exclusive of CONTRACT_LEVEL itself -- that is,
   inside a lambda that appears in the predicate rather than outside the
   predicate.  [expr.prim.id.unqual]/3+d only constifies a variable "declared
   outside of C".  */

static bool
declared_inside_contract_predicate_p (tree decl,
				      cp_binding_level *contract_level)
{
  for (cp_binding_level *b = current_binding_level;
       b && b != contract_level;
       b = b->level_chain)
    for (tree t = b->names; t; t = DECL_CHAIN (t))
      if (t == decl)
	return true;
  return false;
}

/* True if DECL, named at the current point, must be constified because it is
   named from inside a LAMBDA appearing in a contract predicate.

   processing_contract_condition only tests whether the INNERMOST binding
   level is the contract scope, so it is false as soon as a lambda in the
   predicate pushes its own scopes; [expr.prim.id.unqual]/3+d still covers a
   variable named there.  The paragraph's own example is explicit about this:
   given a namespace-scope `int n`, `pre([=,&i,*this] mutable { ++n; ... }())`
   marks `++n` an error.  When the innermost level is the contract scope, the
   ordinary path handles the name and this is not reached.

   Two exemptions keep the rest of that example working:

     * A lambda capture proxy is not the variable; the id-expression denotes a
       member of the closure type, which the example marks OK (`++p`, `++r`).
       A captured entity that must be const already is -- the capture
       initializer was constified out in the enclosing predicate, which is why
       `++i` on a by-reference capture is an error for its own reason.
     * An entity declared inside the predicate -- a local of the lambda -- is
       not "declared outside of C" (`++j`, `++k` in the example).

   Members reached through a captured `*this` (`++this->z`, `++z`) never come
   here: they are FIELD_DECLs on the member-access path, not variables.  */

static bool
constify_from_lambda_in_predicate_p (tree decl)
{
  if (processing_contract_condition)
    return false;

  cp_binding_level *contract_level = NULL;
  for (cp_binding_level *b = current_binding_level; b; b = b->level_chain)
    {
      if (b->kind == sk_contract)
	{
	  contract_level = b;
	  break;
	}
      /* A contract scope is inside a function; reaching namespace scope means
	 there is none enclosing us.  */
      if (b->kind == sk_namespace)
	return false;
    }
  if (!contract_level)
    return false;

  /* Reach the underlying declaration: the caller may hand us a location
     wrapper, or a dereference of a reference (including a by-reference
     capture), and is_capture_proxy asserts on the former.  */
  tree d = decl;
  STRIP_ANY_LOCATION_WRAPPER (d);
  if (REFERENCE_REF_P (d))
    {
      d = TREE_OPERAND (d, 0);
      STRIP_ANY_LOCATION_WRAPPER (d);
    }
  /* A template parameter of reference type is not declared in the
     predicate.  */
  if (TREE_CODE (d) == TEMPLATE_PARM_INDEX)
    return true;
  if (!DECL_P (d))
    return false;

  if (is_capture_proxy (d))
    return false;

  return !declared_inside_contract_predicate_p (d, contract_level);
}

/* True if naming DECL at the current point is a use from inside a contract
   predicate that [expr.prim.id.unqual]/3+d constifies.  */

bool
constify_in_contract_predicate_p (tree decl)
{
  return (processing_contract_condition
	  || constify_from_lambda_in_predicate_p (decl));
}

/* Constify access to DECL from within the contract condition.

   P3098: Postcondition capture VAR_DECLs are exempt from const-ification.
   They are local to the assertion and the user may need to mutate them in
   the predicate (e.g., post [iter = x] (++iter == y)).  Captures are
   identified by VAR_P && DECL_ARTIFICIAL.  Note: this exemption may be
   revisited if the design changes -- captures could become const in a
   future revision.  */

tree
constify_contract_access (tree decl)
{
  /* We check if we have a variable, a parameter, a variable of reference type,
   * or a parameter of reference type
   */
  if (!TREE_READONLY (decl)
      && (VAR_P (decl)
	  || (TREE_CODE (decl) == PARM_DECL)
	  /* In a template, a qualified name of a static data member.  */
	  || (TREE_CODE (decl) == SCOPE_REF && TREE_TYPE (decl)
	      && VAR_P (TREE_OPERAND (decl, 1)))
	  || (REFERENCE_REF_P (decl)
	      && (VAR_P (TREE_OPERAND (decl, 0))
		  || (TREE_CODE (TREE_OPERAND (decl, 0)) == PARM_DECL)
		  || (TREE_CODE (TREE_OPERAND (decl, 0)) == SCOPE_REF
		      && VAR_P (TREE_OPERAND (TREE_OPERAND (decl, 0), 1)))
		  || (TREE_CODE (TREE_OPERAND (decl, 0))
		      == TEMPLATE_PARM_INDEX)))))
    decl = view_as_const (decl);

  return decl;
}

/* Indicate that PARM_DECL DECL is ODR used in a postcondition.  */

static void
set_parm_used_in_post (tree decl, bool constify = true)
{
  gcc_checking_assert (TREE_CODE (decl) == PARM_DECL);
  DECL_LANG_FLAG_4 (decl) = constify;
}

/* Test if PARM_DECL is ODR used in a postcondition.  */

static bool
parm_used_in_post_p (const_tree decl)
{
  /* Check if this parameter is odr used within a function's postcondition  */
  return ((TREE_CODE (decl) == PARM_DECL) && DECL_LANG_FLAG_4 (decl));
}

/* Data for check_postcondition_odr_use_r.  */

struct postcondition_odr_use_data
{
  tree fndecl;		/* The function whose postcondition this is.  */
  location_t loc;	/* Fallback location for the diagnostic.  */
  bool diagnosed;	/* An odr-use was diagnosed.  */
};

static tree check_postcondition_odr_use_r (tree *, int *, void *);

/* E is a discarded-value expression inside a postcondition predicate.  Its
   potential results ([basic.def.odr]/2) are not odr-uses, so a parameter that
   is one of them is exempt; everything else in E is walked normally, because
   a subexpression that is not a potential result -- an argument to a call, the
   condition of a ?: -- is evaluated and odr-uses whatever it names.  */

static void
walk_discarded_operand (tree e, postcondition_odr_use_data *d)
{
  if (!e)
    return;

  STRIP_ANY_LOCATION_WRAPPER (e);
  /* The contract const wrapper and plain lvalue wrappers are transparent.  A
     NOP_EXPR is deliberately not stripped: an ordinary conversion applies the
     lvalue-to-rvalue conversion, which makes its operand odr-used.  */
  while (TREE_CODE (e) == VIEW_CONVERT_EXPR
	 || TREE_CODE (e) == NON_LVALUE_EXPR)
    {
      e = TREE_OPERAND (e, 0);
      STRIP_ANY_LOCATION_WRAPPER (e);
    }

  /* A cast to void is itself a discarded-value expression, and convert_to_void
     also builds one when it does not fold the operand away.

     TREE_TYPE can be null here, so test it before asking what it is.  A
     postcondition's result binding is a PARM_DECL of type auto until the
     return type is deduced, which makes the predicate type-dependent while it
     is being parsed; a dependent member access, call, subscript or ?: is then
     built by build_min_nt, and those carry no type at all.  A null-typed tree
     is never a cast to void, so skipping this is also the right answer and
     not merely a safe one.  (Dependent unary and binary operators do get a
     dependent type, which is why `(r.id, true)` crashed here and
     `(r.id + 0, true)` did not.)  */
  if (TREE_TYPE (e)
      && VOID_TYPE_P (TREE_TYPE (e))
      && (TREE_CODE (e) == CONVERT_EXPR || TREE_CODE (e) == NOP_EXPR)
      && TREE_OPERAND_LENGTH (e) == 1)
    {
      walk_discarded_operand (TREE_OPERAND (e, 0), d);
      return;
    }
  /* In a template the cast to void is still the dependent CAST_EXPR (its
     operand a TREE_LIST of one expression) or STATIC_CAST_EXPR.  */
  if (TREE_TYPE (e) && VOID_TYPE_P (TREE_TYPE (e)))
    {
      if (TREE_CODE (e) == CAST_EXPR
	  && TREE_OPERAND (e, 0)
	  && TREE_CODE (TREE_OPERAND (e, 0)) == TREE_LIST
	  && !TREE_CHAIN (TREE_OPERAND (e, 0)))
	{
	  walk_discarded_operand (TREE_VALUE (TREE_OPERAND (e, 0)), d);
	  return;
	}
      if (TREE_CODE (e) == STATIC_CAST_EXPR)
	{
	  walk_discarded_operand (TREE_OPERAND (e, 0), d);
	  return;
	}
    }

  switch (TREE_CODE (e))
    {
    case PARM_DECL:
      /* A potential result, and not odr-used -- unless the lvalue-to-rvalue
	 conversion is applied after all, which for a discarded-value
	 expression happens only for a volatile glvalue ([expr.context]).  */
      if (!CP_TYPE_VOLATILE_P (TREE_TYPE (e)))
	return;
      break;

    case COMPOUND_EXPR:
      /* `(a, b)` discarded: b supplies the potential results, and a is itself
	 a discarded-value expression.  This is what `post ((x, y, true))`
	 needs, since that parses as `((x, y), true)`.  */
      walk_discarded_operand (TREE_OPERAND (e, 0), d);
      walk_discarded_operand (TREE_OPERAND (e, 1), d);
      return;

    case COND_EXPR:
      /* The second and third operands supply the potential results; the
	 condition is evaluated for its value.  */
      cp_walk_tree_without_duplicates (&TREE_OPERAND (e, 0),
				       check_postcondition_odr_use_r, d);
      walk_discarded_operand (TREE_OPERAND (e, 1), d);
      walk_discarded_operand (TREE_OPERAND (e, 2), d);
      return;

    case COMPONENT_REF:
      /* A class member access naming a non-static data member: its object
	 expression supplies the potential results ([basic.def.odr]/3), so
	 `(s.m, true)` does not odr-use s.  Unless the access is volatile,
	 when the lvalue-to-rvalue conversion is applied to it.  */
      if (TREE_TYPE (e)
	  && TREE_CODE (TREE_OPERAND (e, 1)) == FIELD_DECL
	  && !CP_TYPE_VOLATILE_P (TREE_TYPE (e)))
	{
	  walk_discarded_operand (TREE_OPERAND (e, 0), d);
	  return;
	}
      /* In a template, an access through a type-dependent object is built by
	 build_min_nt with the member still a name: whether it names a
	 non-static data member, and whether it is volatile, is not known until
	 substitution.  Take the object as a potential result for now; the
	 walk over the substituted predicate decides (GCC-663).  */
      if (TREE_CODE (TREE_OPERAND (e, 1)) != FIELD_DECL
	  && type_dependent_expression_p (TREE_OPERAND (e, 0)))
	{
	  walk_discarded_operand (TREE_OPERAND (e, 0), d);
	  return;
	}
      break;

    default:
      break;
    }

  cp_walk_tree_without_duplicates (&e, check_postcondition_odr_use_r, d);
}

/* cp_walk_tree callback implementing [dcl.contract.func]/7 over a FINISHED
   postcondition predicate: "If the predicate of a postcondition assertion of
   a function f odr-uses a non-reference parameter of f, that parameter ...
   shall have const type."  */

static tree
check_postcondition_odr_use_r (tree *tp, int *walk_subtrees, void *data)
{
  tree t = *tp;
  auto *d = (postcondition_odr_use_data *) data;

  /* An unevaluated operand is not an odr-use.  Most of these have already
     folded away by now, but a dependent one has not.

     The set to stop at is not a judgement call: cp_walk_subtrees enters
     exactly three kinds of subtree under `cp_unevaluated`, and this switch
     covers all three -- including a decltype whose operand is still
     dependent, and a requires-expression, which survives into the finished
     predicate whether or not anything in it is dependent.  */
  switch (TREE_CODE (t))
    {
    case SIZEOF_EXPR:
    case ALIGNOF_EXPR:
    case NOEXCEPT_EXPR:
    case AT_ENCODE_EXPR:
    case DECLTYPE_TYPE:
    case REQUIRES_EXPR:
      *walk_subtrees = 0;
      return NULL_TREE;

    /* An unexpanded pack, or a pack-index-expression whose index has not yet
       selected an element.  Substitution rewrites these to the element that
       is actually odr-used, and the walk that runs then sees only that one;
       descending here would check every element of the pack.  */
    case PACK_INDEX_EXPR:
      *walk_subtrees = 0;
      return NULL_TREE;

    /* A typeid survives unlowered only in a template.  Its operand is
       unevaluated unless it is a glvalue of polymorphic class type, which a
       dependent operand is not known to be; after substitution typeid is
       lowered, and the walk over the substituted predicate decides.  */
    case TYPEID_EXPR:
      {
	tree op = TREE_OPERAND (t, 0);
	tree type = TYPE_P (op) ? NULL_TREE : TREE_TYPE (op);
	if (!type || dependent_type_p (type)
	    || !(CLASS_TYPE_P (type) && TYPE_POLYMORPHIC_P (type)))
	  {
	    *walk_subtrees = 0;
	    return NULL_TREE;
	  }
	break;
      }

    case COMPOUND_EXPR:
      {
	/* [expr.context]: the left operand of a comma is a discarded-value
	   expression, and the lvalue-to-rvalue conversion is not applied to
	   it unless it is volatile-qualified.  A parameter that is that
	   operand is therefore not odr-used ([basic.def.odr]/5) -- this is
	   PR c++/126897, `void f (bool b) post ((b, true)) {}`.

	   convert_to_void has usually already replaced a side-effect-free
	   discarded operand with void_node, in which case there is nothing
	   here to find; but it does not fold a DEPENDENT predicate, which is
	   what a postcondition with a result-name-introducer has while it is
	   being parsed.  So recognise the shape rather than relying on it.

	   What is exempt is the set of potential results of the discarded
	   operand, not everything in it: in `(f (b), true)` the parameter is
	   an argument to the call, and that is an odr-use however the call's
	   value is discarded.  walk_discarded_operand computes that set.  */
	*walk_subtrees = 0;
	walk_discarded_operand (TREE_OPERAND (t, 0), d);
	cp_walk_tree_without_duplicates (&TREE_OPERAND (t, 1),
					 check_postcondition_odr_use_r, data);
	return NULL_TREE;
      }

    default:
      break;
    }

  if (PACK_EXPANSION_P (t))
    {
      *walk_subtrees = 0;
      return NULL_TREE;
    }

  if (TREE_CODE (t) != PARM_DECL)
    return NULL_TREE;

  /* [dcl.contract.func]/7 constrains a NON-REFERENCE parameter.  A use of
     a reference parameter is an INDIRECT_REF around the PARM_DECL, and the
     walk descends through it to the PARM_DECL, so the reference case has to
     be excluded explicitly.  */
  if (TYPE_REF_P (TREE_TYPE (t)))
    return NULL_TREE;

  /* The rule is about a parameter of f.  A lambda appearing in the predicate
     has parameters of its own, and they are none of f's business -- naming
     one is not a use of a parameter of f at all.

     Identify those positively rather than by "context is not FNDECL": a
     parameter's DECL_CONTEXT is not reliably the decl we were handed (a
     redeclaration chain has several, and the contract may hang off any of
     them), so an identity test would silently skip everything.  A lambda's
     operator(), on the other hand, is recognisable on its own terms -- and
     when the contracted function is a lambda, its own parameters still have
     DECL_CONTEXT == FNDECL and so are not skipped here.  */
  tree ctx = DECL_CONTEXT (t);
  if (ctx && ctx != d->fndecl
      && TREE_CODE (ctx) == FUNCTION_DECL
      && LAMBDA_FUNCTION_P (ctx))
    return NULL_TREE;

  /* The synthesised parameter holding the return value is artificial.  */
  if (DECL_ARTIFICIAL (t))
    return NULL_TREE;

  set_parm_used_in_post (t);

  if (!dependent_type_p (TREE_TYPE (t))
      && !CP_TYPE_CONST_P (TREE_TYPE (t)))
    {
      auto_diagnostic_group dg;
      location_t loc = DECL_SOURCE_LOCATION (t);
      if (d->loc != UNKNOWN_LOCATION)
	loc = d->loc;
      error_at (loc, "a value parameter used in a postcondition must be const");
      inform (DECL_SOURCE_LOCATION (t), "parameter declared here");
      d->diagnosed = true;
    }

  return NULL_TREE;
}

/* Apply [dcl.contract.func]/7 to the finished postcondition predicate
   CONDITION of FNDECL.

   This runs on the FINISHED expression rather than on each id-expression as
   it is parsed, because whether a parameter is odr-used is not known until
   the expression around it is.  The motivating case is PR c++/126897:

     void f (bool b) post ((b, true)) {}

   The left operand of a comma is a discarded-value expression to which the
   lvalue-to-rvalue conversion is not applied, so naming `b` there is not an
   odr-use ([basic.def.odr]/5) and the program is well-formed.  Checking at
   id-expression time could not know that -- the parser had an identifier, not
   an expression -- and rejected it.

   Nothing here has to model discarded-value contexts: convert_to_void already
   replaces a side-effect-free discarded operand with void_node, so such a
   parameter is simply not in the finished tree.  What the walk must do is
   avoid descending into the two places a parameter can appear without being
   odr-used and WITHOUT being dropped -- an unevaluated operand, and an
   unexpanded pack.

   If DIAGNOSED is non-null, *DIAGNOSED is set to whether an odr-use was
   diagnosed: the caller then marks the postcondition erroneous, so that
   nothing else -- its D4405 analysis evaluation in particular -- reports on
   it again (GCC-938).  */

void
check_postcondition_param_odr_uses (tree condition, tree fndecl,
				    location_t loc, bool *diagnosed)
{
  if (diagnosed)
    *diagnosed = false;
  if (!condition || condition == error_mark_node
      || TREE_CODE (condition) == DEFERRED_PARSE)
    return;

  postcondition_odr_use_data data = { fndecl, loc, false };
  cp_walk_tree_without_duplicates (&condition, check_postcondition_odr_use_r,
				   &data);
  if (diagnosed)
    *diagnosed = data.diagnosed;
}

/* [dcl.fct.def.coroutine]/5 says a coroutine behaves as if the top-level
   cv-qualifiers on all its parameters were removed -- so a by-value
   parameter is never truly const within the coroutine's real definition,
   however it is spelled.  A postcondition odr-using such a parameter must
   have it const ([dcl.contract.func]), and the two requirements cannot
   both be met.  The standard states the consequence outright, as a note
   ([dcl.fct.def.coroutine]/6): "An odr-use of a non-reference parameter in
   a postcondition assertion of a coroutine is ill-formed."

   A reference parameter is fine: its copy is bound to the same object.  So is
   a precondition, which is not subject to the const rule.

   This cannot be checked where the const rule is, because a function is not
   known to be a coroutine until its body has been parsed -- which is after
   its contracts.  FNDECL's parameters carry the flag set by
   check_postcondition_param_odr_uses, so the check is a walk once we know.  */

void
diagnose_coroutine_postcondition_params (tree fndecl)
{
  for (tree parm = DECL_ARGUMENTS (fndecl); parm; parm = DECL_CHAIN (parm))
    if (parm_used_in_post_p (parm))
      {
	auto_diagnostic_group d;
	error_at (DECL_SOURCE_LOCATION (parm),
		  "parameter %qD is odr-used in a postcondition of a "
		  "coroutine", parm);
	inform (DECL_SOURCE_LOCATION (parm),
		"a coroutine copies its parameters at the beginning of the "
		"replacement body, so a postcondition cannot name one; "
		"consider a reference parameter");
      }
}

/* OBJECT is the object expression of a class member access, or of a call,
   naming a static member or an enumerator, in a postcondition predicate
   being built.  Its potential results are not the member access's
   ([basic.def.odr]/3 includes them only for a non-static data member), so a
   parameter that is OBJECT is odr-used however the access is used -- but
   build_class_member_access_expr and keep_unused_object_arg drop an object
   without side effects, and the walk over the finished predicate never sees
   it (GCC-666).  Apply [dcl.contract.func]/7 to it here.  */

void
check_postcondition_object_odr_use (tree object)
{
  if (!flag_contracts
      || !processing_postcondition_predicate
      || cp_unevaluated_operand
      || !object)
    return;

  STRIP_ANY_LOCATION_WRAPPER (object);
  while (TREE_CODE (object) == VIEW_CONVERT_EXPR
	 || TREE_CODE (object) == NON_LVALUE_EXPR)
    {
      object = TREE_OPERAND (object, 0);
      STRIP_ANY_LOCATION_WRAPPER (object);
    }

  if (TREE_CODE (object) == PARM_DECL)
    check_postcondition_param_odr_uses (object, NULL_TREE, UNKNOWN_LOCATION);
}

/* [dcl.contract.func]/6: a deleted function, or one defaulted on its first
   declaration, shall not have a function-contract-specifier-seq.  DECL has
   just been marked as one of those; DELETED_P says which.  Diagnose a
   contract on it and drop the contract, rather than silently ignoring it --
   such a function has no body the precondition could guard, so the contract
   was simply doing nothing.

   The paragraph's third case, a *virtual* function, is deliberately not
   implemented here: P3097 is the proposal that lifts precisely that
   restriction, and this branch implements P3097.  A defaulted function that
   is not on its first declaration is unaffected -- the contract lives on the
   earlier declaration, which is where it belongs.  */

void
check_contract_on_defaulted_or_deleted (tree decl, bool deleted_p)
{
  if (!flag_contracts || !DECL_P (decl) || TREE_CODE (decl) != FUNCTION_DECL)
    return;

  /* Only a first-declaration default is restricted.  */
  if (!deleted_p && !DECL_DEFAULTED_IN_CLASS_P (decl))
    return;

  tree specs = get_fn_contract_specifiers (decl);
  if (!specs || specs == error_mark_node)
    return;

  error_at (DECL_SOURCE_LOCATION (decl),
	    deleted_p
	    ? G_("deleted function %qD cannot have a "
		 "function-contract-specifier")
	    : G_("function %qD defaulted on its first declaration cannot "
		 "have a function-contract-specifier"),
	    decl);
  remove_fn_contract_specifiers (decl);
}

/* Maps a FUNCTION_DECL to a TREE_LIST recording, for a declaration that
   duplicate_decls merged away, a parameter whose dependent type was not
   const: TREE_PURPOSE is its index in the parameter list and TREE_VALUE is
   the PARM_DECL itself, which carries both the type to substitute and the
   location to point at.

   Keyed on the function rather than on a parameter because which PARAMETERS
   survive a merge varies -- the definition's win -- while the surviving
   FUNCTION_DECL is always duplicate_decls' OLDDECL, which is also the pattern
   an instantiation is later made from.  Keying on a parameter loses any
   declaration that is neither the first nor the last of three.

   See check_postcondition_redecl_parm_types.  */

static GTY(()) hash_set<tree> *postcondition_redecl_parms_checked;

static void record_postcondition_redecl_parm (tree, unsigned, tree);

/* Carry the "odr used in a postcondition" property of the parameter T1 of
   OLDDECL over to the parameter T2 of a redeclaration or instantiation that
   corresponds to it, and check that T2 satisfies the const requirement.  */

static void
check_postcondition_parm_in_redecl (tree olddecl, tree t1, tree t2,
				    unsigned idx)
{
  /* Either of these declarations may be the one duplicate_decls discards, and
     which it is depends on things this function cannot see (a definition's
     parameters win).  Record both: recording is idempotent, and a parameter
     that does survive is checked directly anyway, so a redundant record costs
     nothing.  Recording only T1 loses the middle declaration of three
     (PR c++/127196).  Record them whether or not the pattern's predicate has
     marked T1: an access through a dependent object is only known to odr-use
     its object after substitution (GCC-663), and
     check_postcondition_redecl_parm_types looks only at parameters that turn
     out to be odr-used.  */
  record_postcondition_redecl_parm (olddecl, idx, t1);
  record_postcondition_redecl_parm (olddecl, idx, t2);

  if (!parm_used_in_post_p (t1))
    return;

  set_parm_used_in_post (t2);

  if (!dependent_type_p (TREE_TYPE (t2))
      && !CP_TYPE_CONST_P (TREE_TYPE (t2))
      && !TREE_READONLY (t2))
    {
      auto_diagnostic_group d;
      error_at (DECL_SOURCE_LOCATION (t2),
		"value parameter %qD used in a postcondition must be "
		"const", t2);
      inform (DECL_SOURCE_LOCATION (olddecl), "previous declaration here");
    }
}

/* PR c++/127196.  Record, against the surviving FUNCTION_DECL OLDDECL, that
   the parameter PARM at index IDX of a declaration being merged away has a
   dependent type that is not const.  [dcl.contract.func]/7 requires the
   corresponding parameter on all declarations to be const once the predicate
   odr-uses it, and a dependent type cannot be judged until the arguments are
   known -- by which time this declaration is gone.  */

static void
record_postcondition_redecl_parm (tree olddecl, unsigned idx, tree parm)
{
  /* uses_template_parms, not dependent_type_p: the caller also runs from
     tsubst_function_decl, where processing_template_decl is 0 and
     dependent_type_p asserts if handed a TEMPLATE_TYPE_PARM.  */
  if (!uses_template_parms (TREE_TYPE (parm))
      || CP_TYPE_CONST_P (TREE_TYPE (parm))
      || TREE_READONLY (parm))
    return;

  hash_map_maybe_create<hm_ggc> (postcondition_redecl_parms);

  tree &parms = postcondition_redecl_parms->get_or_insert (olddecl);
  for (tree p = parms; p; p = TREE_CHAIN (p))
    if (tree_to_uhwi (TREE_PURPOSE (p)) == idx && TREE_VALUE (p) == parm)
      return;
  parms = tree_cons (build_int_cstu (size_type_node, idx), parm, parms);
}

/* PR c++/127196.  PATTERN is a function template whose instantiation SPEC has
   just had its parameters substituted with ARGS.  Apply
   [dcl.contract.func]/7 to the declarations that were merged away: substitute
   each recorded parameter's type and require it to be const.

   Nothing is reported when the instantiation's own parameter is already
   non-const, because it has been diagnosed on its own account -- by the walk
   over the substituted predicate, or by check_postcondition_parm_in_redecl.
   This function exists precisely for the case where the surviving parameter
   looks fine and an earlier declaration did not.

   It runs twice per instantiation: from tsubst_function_decl, where the
   parameters carry what the pattern's predicate decided, and again from
   tsubst_contract once the predicate itself has been substituted -- a
   member access through a dependent object is only known to odr-use its
   object then (GCC-663).  It reports at most once for SPEC;
   POSTCONDITION_REDECL_PARMS_CHECKED holds the instantiations it has
   reported for.  (Not their parameters: regenerate_decl_from_template
   replaces those between the two calls.)  */

void
check_postcondition_redecl_parm_types (tree pattern, tree spec, tree args)
{
  if (!postcondition_redecl_parms)
    return;

  tree *slot = postcondition_redecl_parms->get (pattern);
  if (!slot)
    return;

  if (!postcondition_redecl_parms_checked)
    postcondition_redecl_parms_checked = hash_set<tree>::create_ggc (8);
  else if (postcondition_redecl_parms_checked->contains (spec))
    return;

  for (tree p = *slot; p; p = TREE_CHAIN (p))
    {
      unsigned idx = tree_to_uhwi (TREE_PURPOSE (p));
      tree recorded = TREE_VALUE (p);

      /* Find the instantiation's parameter at that index.  */
      tree sp = FUNCTION_FIRST_USER_PARM (spec);
      for (unsigned i = 0; sp && sp != void_list_node && i < idx; ++i)
	sp = TREE_CHAIN (sp);
      if (!sp || sp == void_list_node)
	continue;

      if (!parm_used_in_post_p (sp))
	continue;
      /* Already ill-formed on its own account; do not say it twice.  */
      if (!CP_TYPE_CONST_P (TREE_TYPE (sp)) && !TREE_READONLY (sp))
	continue;

      /* A parameter whose type became a reference by substitution is not
	 a value parameter, and is exempt.  */
      tree type = tsubst (TREE_TYPE (recorded), args, tf_none, NULL_TREE);
      if (type == error_mark_node || uses_template_parms (type)
	  || CP_TYPE_CONST_P (type) || TYPE_REF_P (type))
	continue;

      postcondition_redecl_parms_checked->add (spec);
      auto_diagnostic_group d;
      error_at (DECL_SOURCE_LOCATION (sp),
		"value parameter %qD used in a postcondition must be const",
		sp);
      inform (DECL_SOURCE_LOCATION (recorded),
	      "declared %qT here, which is not const", type);
      break;
    }
}

/* Check if parameters used in postconditions are const qualified on
   a redeclaration that does not specify contracts or on an instantiation
   of a function template.  */

void
check_postconditions_in_redecl (tree olddecl, tree newdecl)
{
  tree contract_spec = get_fn_contract_specifiers (olddecl);
  if (!contract_spec)
    return;

  tree first1 = FUNCTION_FIRST_USER_PARM (olddecl);
  tree first2 = FUNCTION_FIRST_USER_PARM (newdecl);

  /* A function parameter pack occupies a single slot in the pattern (OLDDECL)
     but expands to N parameters in the instantiation (NEWDECL), so the two
     lists cannot be walked in lockstep throughout: a pack that expands to
     nothing leaves NEWDECL's list the shorter of the two, and a parameter
     written after a pack sits at a different position in each list.

     What does correspond however the packs expand is the run of parameters
     before the first pack -- aligned from the front -- and the run after the
     last pack -- aligned from the back.  Walk those two runs, and skip the
     packs themselves: whether each odr-used element must be const is checked
     by the walk over the substituted predicate
     (check_postcondition_param_odr_uses), which by then sees the elements a
     pack expanded to.  Only a parameter written BETWEEN two packs is left
     unchecked here, which takes a second function parameter pack -- one that
     can never be deduced, and so never expands to anything.  */

  int len1 = 0, len2 = 0, first_pack = -1, last_pack = -1;
  for (tree t = first1; t && t != void_list_node; t = TREE_CHAIN (t), ++len1)
    if (DECL_PACK_P (t))
      {
	if (first_pack < 0)
	  first_pack = len1;
	last_pack = len1;
      }
  for (tree t = first2; t && t != void_list_node; t = TREE_CHAIN (t))
    ++len2;

  /* The run before the first pack, which is the whole list when there is no
     pack at all.  */
  tree t1 = first1, t2 = first2;
  unsigned idx = 0;
  for (int i = first_pack < 0 ? len1 : first_pack; i > 0;
       --i, t1 = TREE_CHAIN (t1), t2 = TREE_CHAIN (t2), ++idx)
    check_postcondition_parm_in_redecl (olddecl, t1, t2, idx);

  if (first_pack < 0)
    return;

  /* The run after the last pack, aligned from the back of each list.  The
     second skip is nonnegative: NEWDECL can fall short of OLDDECL by at most
     one parameter per pack, and the LAST_PACK + 1 parameters up to and
     including the last pack are at least that many.  */
  int skip1 = last_pack + 1;
  int skip2 = skip1 + (len2 - len1);
  gcc_checking_assert (skip2 >= 0);

  t1 = chain_index (skip1, first1);
  t2 = chain_index (skip2, first2);
  /* Index by position in NEWDECL's list, which is the one an instantiation's
     parameters correspond to.  */
  idx = skip2;
  for (; t1 && t1 != void_list_node && t2 && t2 != void_list_node;
       t1 = TREE_CHAIN (t1), t2 = TREE_CHAIN (t2), ++idx)
    check_postcondition_parm_in_redecl (olddecl, t1, t2, idx);
}

/* Map from FUNCTION_DECL to a FUNCTION_DECL for either the PRE_FN or POST_FN.
   These are used to parse contract conditions and are called inside the body
   of the guarded function.  */
static GTY(()) hash_map<tree, tree, pch_traits> *decl_pre_fn;
static GTY(()) hash_map<tree, tree, pch_traits> *decl_post_fn;

/* Given a pre or post function decl (for an outlined check function) return
   the decl for the function for which the outlined checks are being
   performed.  */
static GTY(()) hash_map<tree, tree, pch_traits> *orig_from_outlined;

/* Makes PRE the precondition function for FNDECL.  */

static void
set_precondition_function (tree fndecl, tree pre)
{
  gcc_assert (pre);
  hash_map_maybe_create<hm_ggc> (decl_pre_fn);
  gcc_checking_assert (!decl_pre_fn->get (fndecl));
  decl_pre_fn->put (fndecl, pre);

  hash_map_maybe_create<hm_ggc> (orig_from_outlined);
  gcc_checking_assert (!orig_from_outlined->get (pre));
  orig_from_outlined->put (pre, fndecl);
}

/* Makes POST the postcondition function for FNDECL.  */

static void
set_postcondition_function (tree fndecl, tree post)
{
  gcc_checking_assert (post);
  hash_map_maybe_create<hm_ggc> (decl_post_fn);
  gcc_checking_assert (!decl_post_fn->get (fndecl));
  decl_post_fn->put (fndecl, post);

  hash_map_maybe_create<hm_ggc> (orig_from_outlined);
  gcc_checking_assert (!orig_from_outlined->get (post));
  orig_from_outlined->put (post, fndecl);
}

/* For a given pre or post condition function, find the checked function.  */
tree
get_orig_for_outlined (tree fndecl)
{
  gcc_checking_assert (fndecl);
  tree *result = hash_map_safe_get (orig_from_outlined, fndecl);
  return result ? *result : NULL_TREE ;
}

/* For a given function OLD_FN set suitable names for NEW_FN (which is an
   outlined contract check) usually by appending '.pre' or '.post'.

   For functions with special meaning names (i.e. main and cdtors) we need to
   make special provisions and therefore handle all the contracts function
   name changes here, rather than requiring a separate update to mangle.cc.

   PRE specifies if we need an identifier for a pre or post contract check.  */

static void
contracts_fixup_names (tree new_fn, tree old_fn, bool pre, bool wrapper)
{
  bool cdtor = DECL_CXX_CONSTRUCTOR_P (old_fn)
	       || DECL_CXX_DESTRUCTOR_P (old_fn);
  const char *fname = IDENTIFIER_POINTER (DECL_NAME (old_fn));
  const char *append = wrapper ? "contract_wrapper"
			       : (pre ? "pre" : "post");
  size_t len = strlen (fname);
  /* Cdtor names have a space at the end.  We need to remove that space
     when forming the new identifier.  */
  char *nn = xasprintf ("%.*s%s%s",
			cdtor ? (int)len-1 : int(len),
			fname,
			JOIN_STR,
			append);
  DECL_NAME (new_fn) = get_identifier (nn);
  free (nn);

  /* Now do the mangled version.  */
  fname = IDENTIFIER_POINTER (DECL_ASSEMBLER_NAME (old_fn));
  nn = xasprintf ("%s%s%s", fname, JOIN_STR, append);
  SET_DECL_ASSEMBLER_NAME (new_fn, get_identifier (nn));
  free (nn);
}

/* Build a declaration for the pre- or postcondition of a guarded FNDECL.  */

static tree
build_contract_condition_function (tree fndecl, bool pre)
{
  if (error_operand_p (fndecl))
    return error_mark_node;

  /* Start the copy.  */
  tree fn = copy_decl (fndecl);

  /* Don't propagate declaration attributes to the checking function,
     including the original contracts.  */
  DECL_ATTRIBUTES (fn) = NULL_TREE;

  /* If requested, disable optimisation of checking functions; this can, in
     some cases, prevent UB from eliding the checks themselves.  */
  if (flag_contract_disable_optimized_checks)
    DECL_ATTRIBUTES (fn)
      = tree_cons (get_identifier ("optimize"),
		   build_tree_list (NULL_TREE, build_string (3, "-O0")),
		   NULL_TREE);

  /* Now parse and add any internal representation of these attrs to the
     decl.  */
  if (DECL_ATTRIBUTES (fn))
    cplus_decl_attributes (&fn, DECL_ATTRIBUTES (fn), 0);

  /* A possible later optimization may delete unused args to prevent extra arg
     passing.  */

  /* Copy the function parameters, if present.  Disable warnings for them.

     A by-value parameter is passed BY REFERENCE to the checking function.
     The predicate runs in another function here, so a by-value parameter
     would be evaluated against a copy: a mutation the predicate performs
     would be invisible to the guarded function's body and to its caller,
     while a mutation of shared state in the same predicate would still be
     visible.  That partial application is not something the permission to
     elide a predicate in [basic.contract.eval] allows -- eliding produces
     all of a predicate's side effects or none of them, never some.  Having
     chosen to evaluate the predicate, we owe it the same objects an inline
     check would see.

     Artificial parameters (`this', __in_chrg, __vtt_parm) are left alone:
     they are not named by predicates and `this' is already a pointer.  So
     are types with TREE_ADDRESSABLE set -- a class with a non-trivial copy
     constructor or destructor is ALREADY passed by invisible reference, so
     the checking function and the guarded function share the object without
     any help.  Adding a reference on top of that produces a reference to the
     reference slot, and the predicate then writes through a pointer to the
     wrong thing.  (Measured: doing so turns a working case into a silently
     wrong one.)  */
  const bool by_ref = flag_contract_checks_outlined;
  int artificial = num_artificial_parms_for (fndecl);

  DECL_ARGUMENTS (fn) = NULL_TREE;
  if (DECL_ARGUMENTS (fndecl))
    {
      tree *last_a = &DECL_ARGUMENTS (fn);
      int idx = 0;
      for (tree p = DECL_ARGUMENTS (fndecl); p; p = TREE_CHAIN (p), ++idx)
	{
	  *last_a = copy_decl (p);
	  if (by_ref
	      && idx >= artificial
	      && !TYPE_REF_P (TREE_TYPE (*last_a))
	      && !TREE_ADDRESSABLE (TREE_TYPE (*last_a))
	      && TREE_TYPE (*last_a) != error_mark_node)
	    TREE_TYPE (*last_a)
	      = cp_build_reference_type (TREE_TYPE (*last_a), /*rval=*/false);
	  suppress_warning (*last_a);
	  DECL_CONTEXT (*last_a) = fn;
	  last_a = &TREE_CHAIN (*last_a);
	}
    }

  /* Build the argument type list from the parameters just created, so the
     two cannot drift apart.  For an iobj member function the `this' pointer
     is re-added by build_method_type_directly below, so drop it here.  */
  tree arg_types = NULL_TREE;
  tree *last = &arg_types;
  {
    tree p = DECL_ARGUMENTS (fn);
    if (p && DECL_IOBJ_MEMBER_FUNCTION_P (fndecl))
      p = TREE_CHAIN (p);
    for (; p; p = TREE_CHAIN (p))
      {
	*last = build_tree_list (NULL_TREE, TREE_TYPE (p));
	last = &TREE_CHAIN (*last);
      }
  }

  tree orig_fn_value_type = TREE_TYPE (TREE_TYPE (fn));
  if (!pre && !VOID_TYPE_P (orig_fn_value_type))
    {
      /* For post contracts that deal with a non-void function, append a
	 parameter to pass the return value.  By reference, for the same
	 reason the by-value parameters above are: a postcondition that
	 mutates the result binding must be mutating the returned object,
	 not a copy of it, exactly as it does for an inline check.  */
      tree r_type = orig_fn_value_type;
      if (by_ref && !TYPE_REF_P (r_type) && !TREE_ADDRESSABLE (r_type)
	  && r_type != error_mark_node)
	r_type = cp_build_reference_type (r_type, /*rval=*/false);
      tree name = get_identifier ("__r");
      tree parm = build_lang_decl (PARM_DECL, name, r_type);
      DECL_CONTEXT (parm) = fn;
      DECL_ARTIFICIAL (parm) = true;
      suppress_warning (parm);
      DECL_ARGUMENTS (fn) = chainon (DECL_ARGUMENTS (fn), parm);
      *last = build_tree_list (NULL_TREE, r_type);
      last = &TREE_CHAIN (*last);
    }

  *last = void_list_node;

  tree adjusted_type = NULL_TREE;

  /* The handlers are void fns.  */
  if (DECL_IOBJ_MEMBER_FUNCTION_P (fndecl))
    adjusted_type = build_method_type_directly (DECL_CONTEXT (fndecl),
						void_type_node,
						arg_types);
  else
    adjusted_type = build_function_type (void_type_node, arg_types);

  /* If the original function is noexcept, build a noexcept function.  */
  if (flag_exceptions && type_noexcept_p (TREE_TYPE (fndecl)))
    adjusted_type = build_exception_variant (adjusted_type, noexcept_true_spec);

  TREE_TYPE (fn) = adjusted_type;
  DECL_RESULT (fn) = NULL_TREE; /* Let the start function code fill it in.  */

  /* The contract check functions are never a cdtor, nor virtual.  */
  DECL_CXX_DESTRUCTOR_P (fn) = DECL_CXX_CONSTRUCTOR_P (fn) = 0;
  DECL_VIRTUAL_P (fn) = false;

  /* Append .pre / .post to a usable name for the original function.  */
  contracts_fixup_names (fn, fndecl, pre, /*wrapper*/false);

  DECL_INITIAL (fn) = NULL_TREE;
  CONTRACT_HELPER (fn) = pre ? ldf_contract_pre : ldf_contract_post;
  /* We might have a pre/post for a wrapper.  */
  DECL_CONTRACT_WRAPPER (fn) = DECL_CONTRACT_WRAPPER (fndecl);

  /* Make these functions internal if we can, i.e. if the guarded function is
     not vague linkage, or if we can put them in a comdat group with the
     guarded function.  */
  if (!DECL_WEAK (fndecl) || HAVE_COMDAT_GROUP)
    {
      TREE_PUBLIC (fn) = false;
      DECL_EXTERNAL (fn) = false;
      DECL_WEAK (fn) = false;
      DECL_COMDAT (fn) = false;

      /* We may not have set the comdat group on the guarded function yet.
	 If we haven't, we'll add this to the same group in comdat_linkage
	 later.  Otherwise, add it to the same comdat group now.  */
      if (DECL_ONE_ONLY (fndecl))
	{
	  symtab_node *n = symtab_node::get (fndecl);
	  cgraph_node::get_create (fn)->add_to_same_comdat_group (n);
	}

    }

  DECL_INTERFACE_KNOWN (fn) = true;
  DECL_ARTIFICIAL (fn) = true;
  suppress_warning (fn);

  return fn;
}

/* Build the precondition checking function for FNDECL.  */

static tree
build_precondition_function (tree fndecl)
{
  if (!has_active_preconditions (fndecl))
    return NULL_TREE;

  return build_contract_condition_function (fndecl, /*pre=*/true);
}

/* Build the postcondition checking function for FNDECL.  If the return
   type is undeduced, don't build the function yet.  We do that in
   apply_deduced_return_type.  */

static tree
build_postcondition_function (tree fndecl)
{
  if (!has_active_postconditions (fndecl))
    return NULL_TREE;

  tree type = TREE_TYPE (TREE_TYPE (fndecl));
  if (is_auto (type))
    return NULL_TREE;

  return build_contract_condition_function (fndecl, /*pre=*/false);
}

/* If we're outlining the contract, build the functions to do the
   precondition and postcondition checks, and associate them with
   the function decl FNDECL.
 */

static void
build_contract_function_decls (tree fndecl)
{
  /* Build the pre/post functions (or not).  */
  if (!get_precondition_function (fndecl))
    if (tree pre = build_precondition_function (fndecl))
      set_precondition_function (fndecl, pre);

  if (!get_postcondition_function (fndecl))
    if (tree post = build_postcondition_function (fndecl))
      set_postcondition_function (fndecl, post);
}

/* Map from FUNCTION_DECL to a FUNCTION_DECL for contract wrapper.  */

static GTY(()) hash_map<tree, tree> *decl_wrapper_fn = nullptr;

/* Map from the function decl of a wrapper to the function that it wraps.  */

static GTY(()) hash_map<tree, tree, pch_traits> *decl_for_wrapper = nullptr;

/* Makes wrapper the precondition function for FNDECL.  */

static void
static unsigned char
get_wrapper_tuple_at (tree wrapdecl, unsigned position)
{
  tree tuple = get_wrapper_tuple (wrapdecl);
  /* If a tuple is stored, POSITION must be one of its elements: the tuple
     has one entry per contract in the callee's full contract-specifier
     list, and callers only ever query positions from that same list (see
     compute_caller_semantic_tuple, copy_and_remap_contracts, and
     define_one_contract_wrapper_func).  Falling off the end here would
     otherwise silently return CES_IGNORE and mask a future alignment bug.
     A NULL_TREE tuple (no tuple stored for WRAPDECL) is the legitimate
     sentinel case and is not subject to this check.  */
  gcc_checking_assert (!tuple || position < (unsigned) list_length (tuple));
  for (unsigned i = 0; tuple; tuple = TREE_CHAIN (tuple), i++)
    if (i == position)
      return (unsigned char) tree_to_uhwi (TREE_VALUE (tuple));
  return (unsigned char) CES_IGNORE;
}

/* Return the P3595 dynamic-selector descriptor (TREE_PURPOSE) for the contract
   at (full-list) POSITION in WRAPDECL's stored tuple, or NULL_TREE if that
   entry is not dynamic.  The descriptor is a TREE_LIST whose TREE_PURPOSE is
   the selector name IDENTIFIER and whose TREE_VALUE is the packed
   INTEGER_CST -- the same layout the callee-side
   CONTRACT_DYNAMIC cache uses.  */

set_contract_wrapper_function (tree fndecl, tree wrapper)
{
  gcc_checking_assert (wrapper && fndecl);
  hash_map_maybe_create<hm_ggc> (decl_wrapper_fn);
  gcc_checking_assert (decl_wrapper_fn && !decl_wrapper_fn->get (fndecl));
  decl_wrapper_fn->put (fndecl, wrapper);

  /* We need to know the wrapped function when composing the diagnostic.  */
  hash_map_maybe_create<hm_ggc> (decl_for_wrapper);
  gcc_checking_assert (decl_for_wrapper && !decl_for_wrapper->get (wrapper));
  decl_for_wrapper->put (wrapper, fndecl);
}

/* Returns the wrapper function decl for FNDECL, or null if not set.  */

static tree
get_contract_wrapper_function (tree fndecl)
{
  gcc_checking_assert (fndecl);
  tree *result = hash_map_safe_get (decl_wrapper_fn, fndecl);
  return result ? *result : NULL_TREE;
}

/* Given a wrapper function WRAPPER, find the original function decl.  */

static tree
get_orig_func_for_wrapper (tree wrapper)
{
  gcc_checking_assert (wrapper);
  tree *result = hash_map_safe_get (decl_for_wrapper, wrapper);
  return result ? *result : NULL_TREE;
}

/* Build a declaration for the contract wrapper of a caller FNDECL.
   We're making a caller side contract check wrapper. For caller side contract
   checks, postconditions are only checked if check_post is true.
   Defer the attachment of the contracts to this function until the callee
   is non-dependent, or we get cases where the conditions can be non-dependent
   but still need tsubst-ing.  */

static tree
build_contract_wrapper_function (tree fndecl)
{
  if (error_operand_p (fndecl))
    return error_mark_node;

  /* We should not be trying to build wrappers for templates or functions that
     are still dependent.  */
  gcc_checking_assert (!processing_template_decl
		       && !TYPE_DEPENDENT_P (TREE_TYPE (fndecl)));

  location_t loc = DECL_SOURCE_LOCATION (fndecl);

  /* Fill in the names later.  */
  tree wrapdecl
    = build_lang_decl_loc (loc, FUNCTION_DECL, NULL_TREE, TREE_TYPE (fndecl));

  /* Put the wrapper in the same context as the callee.  */
  DECL_CONTEXT (wrapdecl) = DECL_CONTEXT (fndecl);

  /* This declaration is a contract wrapper function.  */
  DECL_CONTRACT_WRAPPER (wrapdecl) = true;

  contracts_fixup_names (wrapdecl, fndecl, /*pre*/false, /*wrapper*/true);

  DECL_SOURCE_LOCATION (wrapdecl) = loc;
  /* The declaration was implicitly generated by the compiler.  */
  DECL_ARTIFICIAL (wrapdecl) = true;
  /* Declaration, no definition yet.  */
  DECL_INITIAL (wrapdecl) = NULL_TREE;

  /* Let the start function code fill in the result decl.  */
  DECL_RESULT (wrapdecl) = NULL_TREE;

  /* Copy the function parameters, if present.  Suppress (e.g. unused)
     warnings on them.  */
  DECL_ARGUMENTS (wrapdecl) = NULL_TREE;
  if (tree p = DECL_ARGUMENTS (fndecl))
    {
      tree *last_a = &DECL_ARGUMENTS (wrapdecl);
      for (; p; p = TREE_CHAIN (p))
	{
	  *last_a = copy_decl (p);
	  suppress_warning (*last_a);
	  DECL_CONTEXT (*last_a) = wrapdecl;
	  last_a = &TREE_CHAIN (*last_a);
	}
    }

  /* Copy selected attributes from the original function.  */
  TREE_USED (wrapdecl) = TREE_USED (fndecl);

  /* Copy any alignment added.  */
  if (DECL_ALIGN (fndecl))
    SET_DECL_ALIGN (wrapdecl, DECL_ALIGN (fndecl));
  DECL_USER_ALIGN (wrapdecl) = DECL_USER_ALIGN (fndecl);

  /* Make this function internal.  */
  TREE_PUBLIC (wrapdecl) = false;
  DECL_EXTERNAL (wrapdecl) = false;
  DECL_WEAK (wrapdecl) = false;

  /* We know this is an internal function.  */
  DECL_INTERFACE_KNOWN (wrapdecl) = true;
  return wrapdecl;
}

static tree
get_or_create_contract_wrapper_function (tree fndecl)
{
  tree wrapdecl = get_contract_wrapper_function (fndecl);
  if (!wrapdecl)
    {
      wrapdecl = build_contract_wrapper_function (fndecl);
      set_contract_wrapper_function (fndecl, wrapdecl);
    }
  return wrapdecl;
}

void
start_function_contracts (tree fndecl)
{
  if (error_operand_p (fndecl))
    return;

  if (!handle_contracts_p (fndecl))
    return;

  /* If this is not a client side check and definition side checks are
     disabled, do nothing.  */
  if (!flag_contracts_definition_check
      && !DECL_CONTRACT_WRAPPER (fndecl))
    return;

  /* Check that the postcondition result name, if any, does not shadow a
     function parameter.  */
  if (tree specs = get_fn_contract_specifiers (fndecl))
    for (tree ca : tree_vec_range (specs))
      if (POSTCONDITION_P (ca)
	  && POSTCONDITION_IDENTIFIER (ca) == error_mark_node)
	CONTRACT_CONDITION (ca) = error_mark_node;

  /* A postcondition check runs after the returned object has been
     initialized, and a violation handler that throws unwinds straight
     through it.  Record that as what it is -- a cleanup that might throw --
     so maybe_set_retval_sentinel builds the sentinel even for a function
     whose body has no throwing cleanup of its own, and so the one cleanup
     that results is spliced around the contracts block rather than the body.
     Without it the returned object leaks (PR c++/127414), and a cleanup
     spliced around both the body and the contracts block destroys it twice
     (PR c++/127281).

     A coroutine needs no special case here even though its ramp cannot use
     the sentinel: the coroutine transform clears throwing_cleanup itself
     (see coroutines.cc) before contracts are applied, so no sentinel is ever
     created and maybe_apply_function_contracts falls back to wrapping the
     checks directly.  */
  if (postconditions_may_throw_p (fndecl))
    {
      cp_function_chain->throwing_cleanup = true;
      cp_function_chain->defer_retval_cleanup = true;
    }

  /* If we are expanding contract assertions inline then no need to declare
     the outline function decls.  */
  if (!flag_contract_checks_outlined)
    return;

  /* Contracts may have just been added without a chance to parse them, though
     we still need the PRE_FN available to generate a call to it.  */
  /* Do we already have declarations generated ? */
  if (!DECL_PRE_FN (fndecl) && !DECL_POST_FN (fndecl))
    build_contract_function_decls (fndecl);
}

void
maybe_update_postconditions (tree fndecl)
{
  /* Update any postconditions and the postcondition checking function
     as needed.  If there are postconditions, we'll use those to rewrite
     return statements to check postconditions.  */
  if (has_active_postconditions (fndecl))
    {
      rebuild_postconditions (fndecl);
      tree post = build_postcondition_function (fndecl);
      set_postcondition_function (fndecl, post);
    }
}

/* Build and return an argument list containing all the parameters of the
   (presumably guarded) function decl FNDECL.  This can be used to forward
   all of FNDECL arguments to a function taking the same list of arguments
   -- namely the unchecked form of FNDECL.

   We use CALL_FROM_THUNK_P instead of forward_parm for forwarding
   semantics.  */

static vec<tree, va_gc> *
build_arg_list (tree fndecl)
{
  vec<tree, va_gc> *args = make_tree_vector ();
  for (tree t = DECL_ARGUMENTS (fndecl); t; t = DECL_CHAIN (t))
    vec_safe_push (args, t);
  return args;
}

/* Adjust ARGS, built from the guarded function's own parameters, for a call
   to one of its outlined checking functions FN.  Those take by-value
   parameters by reference (see build_contract_condition_function), so an
   argument whose corresponding parameter is a reference the original was not
   must have its address taken.  Leaves everything else alone, so this is the
   identity when the checks are not outlined.  */

static void
adjust_args_for_by_ref_params (tree fn, vec<tree, va_gc> *args)
{
  tree parm = DECL_ARGUMENTS (fn);
  unsigned i;
  tree arg;
  FOR_EACH_VEC_SAFE_ELT (args, i, arg)
    {
      if (!parm)
	break;
      if (TYPE_REF_P (TREE_TYPE (parm))
	  && !TYPE_REF_P (TREE_TYPE (arg))
	  && TREE_TYPE (arg) != error_mark_node)
	(*args)[i] = build_address (arg);
      parm = DECL_CHAIN (parm);
    }
}

/* Build and return a thunk like call to FUNC from CALLER using the supplied
   arguments.  The call is like a thunk call in the fact that we do not
   want to create additional copies of the arguments.  We can not simply reuse
   the thunk machinery as it does more than we want.  More specifically, we
   don't want to mark the calling function as `DECL_THUNK_P` for this
   particular purpose, we only want the special treatment for the parameters
   of the call we are about to generate.  We temporarily mark the calling
   function as DECL_THUNK_P so build_call_a does the right thing.  */

static tree
build_thunk_like_call (tree func, int n, tree *argarray)
{
  bool old_decl_thunk_p = DECL_THUNK_P (current_function_decl);
  LANG_DECL_FN_CHECK (current_function_decl)->thunk_p  = true;

  tree call = build_call_a (func, n, argarray);

  /* Revert the `DECL_THUNK_P` flag.  */
  LANG_DECL_FN_CHECK (current_function_decl)->thunk_p = old_decl_thunk_p;

  /* Mark the call as a thunk call to allow for correct gimplification
   of the arguments.  */
  CALL_FROM_THUNK_P (call) = true;

  return call;
}

/* If we have a precondition function and it's valid, call it.  */

static void
add_pre_condition_fn_call (tree fndecl)
{
  /* If we're starting a guarded function with valid contracts, we need to
     insert a call to the pre function.  */
  gcc_checking_assert (DECL_PRE_FN (fndecl)
		       && DECL_PRE_FN (fndecl) != error_mark_node);

  releasing_vec args = build_arg_list (fndecl);
  tree call = build_thunk_like_call (DECL_PRE_FN (fndecl),
				     args->length (), args->address ());

  finish_expr_stmt (call);
}

/* Returns the parameter corresponding to the return value of a guarded
   function FNDECL.  Returns NULL_TREE if FNDECL has no postconditions or
   is void.  */

static tree
get_postcondition_result_parameter (tree fndecl)
{
  if (!fndecl || fndecl == error_mark_node)
    return NULL_TREE;

  if (VOID_TYPE_P (TREE_TYPE (TREE_TYPE (fndecl))))
    return NULL_TREE;

  tree post = DECL_POST_FN (fndecl);
  if (!post || post == error_mark_node)
    return NULL_TREE;

  /* The last param is the return value.  */
  return tree_last (DECL_ARGUMENTS (post));
}

/* Build and add a call to the post-condition checking function, when that
   is in use.  */

static void
add_post_condition_fn_call (tree fndecl)
{
  gcc_checking_assert (DECL_POST_FN (fndecl)
		       && DECL_POST_FN (fndecl) != error_mark_node);

  releasing_vec args = build_arg_list (fndecl);

  /* When the result is passed by reference (outlined checks), a mutation the
     postcondition performs has to reach the object the caller receives.

     How that is arranged depends on where the result lives, and the two
     cases line up with the two rows of [dcl.contract.res] Example 2:

     - Returned in memory: DECL_RESULT is addressable and is the object the
       caller sees, so hand over its address directly.  Example 2 requires
       `&r == ptr' to hold for such a type, and a temporary here would break
       that.

     - Returned in a register: DECL_RESULT is a gimple register, so taking
       its address spills it to a temporary of the gimplifier's choosing and
       the write lands in the spill and is lost.  Spill it ourselves instead,
       pass the address of that, and copy the result back afterwards -- the
       register is updated after the check runs.  Example 2 leaves the
       identity of `r' unspecified for this case, so the temporary is
       permitted; what is not permitted is evaluating the predicate and
       discarding what it did.  */
  tree retval_tmp = NULL_TREE;
  if (get_postcondition_result_parameter (fndecl))
    {
      tree result = DECL_RESULT (fndecl);
      tree restype = TREE_TYPE (TREE_TYPE (fndecl));

      if (flag_contract_checks_outlined
	  && result
	  && !aggregate_value_p (restype, fndecl))
	{
	  retval_tmp = build_decl (DECL_SOURCE_LOCATION (fndecl), VAR_DECL,
				   get_identifier ("__contract_retval"),
				   restype);
	  DECL_ARTIFICIAL (retval_tmp) = 1;
	  DECL_IGNORED_P (retval_tmp) = 1;
	  DECL_CONTEXT (retval_tmp) = fndecl;
	  TREE_ADDRESSABLE (retval_tmp) = 1;
	  layout_decl (retval_tmp, 0);
	  pushdecl (retval_tmp);
	  add_decl_expr (retval_tmp);
	  finish_expr_stmt (cp_build_init_expr (retval_tmp, result));
	  vec_safe_push (args, retval_tmp);
	}
      else
	vec_safe_push (args, result);
    }

  adjust_args_for_by_ref_params (DECL_POST_FN (fndecl), args);
  append_capture_struct_args (fndecl, args);
  tree call = build_thunk_like_call (DECL_POST_FN (fndecl),
				     args->length (), args->address ());
  finish_expr_stmt (call);

  /* Copy back whatever the postcondition did to the spilled result.  */
  if (retval_tmp)
    finish_expr_stmt (build2 (MODIFY_EXPR, TREE_TYPE (retval_tmp),
			      DECL_RESULT (fndecl), retval_tmp));
}

/* Give each temporary in *COND, a predicate copied for emission, a
   variable of its own.  copy_tree_body_r copies a TARGET_EXPR but keeps
   its slot, which is not one of the function's automatic variables, so
   every copy of one predicate would share it.  A function defined in the
   translation unit checks its own precondition, and under caller-side
   checking its wrapper checks a copy of the same predicate (each, with
   -fcontract-checks-outlined, in a check function of its own); the second
   of the two to be gimplified then meets a slot that is already declared,
   and gimple_add_tmp_var fails (GCC-1041).  The closure object of a lambda
   called in the predicate is such a temporary.

   The copy keeps the slot's DECL_CONTEXT: gimplifying the TARGET_EXPR
   places it in the function that emits it.  */

static void
remap_predicate_temporaries (tree *cond)
{
  hash_map<tree, tree> slots;
  auto collect = [] (tree *tp, int *, void *data) -> tree
    {
      if (TREE_CODE (*tp) != TARGET_EXPR || !VAR_P (TARGET_EXPR_SLOT (*tp)))
	return NULL_TREE;
      auto map = static_cast<hash_map<tree, tree> *> (data);
      tree slot = TARGET_EXPR_SLOT (*tp);
      if (!map->get (slot))
	{
	  tree copy = copy_decl (slot);
	  DECL_CHAIN (copy) = NULL_TREE;
	  DECL_SEEN_IN_BIND_EXPR_P (copy) = false;
	  map->put (slot, copy);
	}
      return NULL_TREE;
    };
  walk_tree_without_duplicates (cond, collect, &slots);
  if (slots.is_empty ())
    return;

  /* The copy walk copied every node on the way to a use of a slot, so the
     uses can be replaced in place.  Not walk_tree_without_duplicates: that
     would skip every use of a slot after the first.  */
  auto replace = [] (tree *tp, int *walk_subtrees, void *data) -> tree
    {
      if (TYPE_P (*tp))
	*walk_subtrees = 0;
      else if (VAR_P (*tp))
	if (tree *copy = static_cast<hash_map<tree, tree> *> (data)->get (*tp))
	  *tp = *copy;
      return NULL_TREE;
    };
  walk_tree (cond, replace, &slots, NULL);
}

/* Copy (possibly a sub-set of) contracts from CONTRACTS on FNDECL.  */

static tree
copy_contracts_list (tree contracts, tree fndecl,
		     contract_match_kind remap_kind = cmk_all)
{
  if (!contracts)
    return NULL_TREE;

  auto_vec<tree> copies (TREE_VEC_LENGTH (contracts));
  for (tree contract : tree_vec_range (contracts))
    {
      if ((remap_kind == cmk_pre
	   && TREE_CODE (contract) == POSTCONDITION_STMT)
	  || (remap_kind == cmk_post
	      && TREE_CODE (contract) == PRECONDITION_STMT))
	continue;

      tree c = copy_node (contract);

      /* Parameters, the result binding and captures stay as they are, but a
	 variable the predicate declares itself -- in a statement expression
	 -- gets a copy of its own.  remap_decls rebuilds a BIND_EXPR's
	 variable list from the declarations it newly made, so a retained one
	 would silently drop out of it, and the gimplifier would then meet a
	 variable that no BIND_EXPR declares.  */
      struct predicate_copy_data : copy_body_data
      {
	hash_set<tree> *locals;
      } id;
      hash_map<tree, tree> decl_map;
      hash_set<tree> locals;

      memset (&id, 0, sizeof (id));

      id.src_fn = fndecl;
      id.dst_fn = fndecl;
      id.src_cfun = DECL_STRUCT_FUNCTION (fndecl);
      id.decl_map = &decl_map;

      auto collect_locals = [] (tree *tp, int *, void *data) -> tree
	{
	  if (TREE_CODE (*tp) == BIND_EXPR)
	    for (tree var = BIND_EXPR_VARS (*tp); var; var = DECL_CHAIN (var))
	      static_cast<hash_set<tree> *> (data)->add (var);
	  return NULL_TREE;
	};
      cp_walk_tree_without_duplicates (&CONTRACT_CONDITION (c),
				       collect_locals, &locals);
      id.locals = &locals;
      id.copy_decl = [] (tree decl, copy_body_data *cb) -> tree
	{
	  if (static_cast<predicate_copy_data *> (cb)->locals->contains (decl))
	    return copy_decl_no_change (decl, cb);
	  return decl;
	};

      id.transform_call_graph_edges = CB_CGE_DUPLICATE;
      id.transform_new_cfg = false;
      id.transform_return_to_modify = false;
      id.transform_parameter = true;

      /* Make sure not to unshare trees behind the front-end's back
	 since front-end specific mechanisms may rely on sharing.  */
      id.regimplify = false;
      id.do_not_unshare = true;
      id.do_not_fold = true;

      /* We're not inside any EH region.  */
      id.eh_lp_nr = 0;
      walk_tree (&CONTRACT_CONDITION (c), copy_tree_body_r, &id, NULL);
      remap_predicate_temporaries (&CONTRACT_CONDITION (c));

      /* A contract whose predicate never parsed -- one the shadow check
	 error-marked, say -- has no comment to copy, and copy_node does not
	 take NULL.  */
      if (CONTRACT_COMMENT (c))
	CONTRACT_COMMENT (c) = copy_node (CONTRACT_COMMENT (c));

      copies.quick_push (c);
    }

  if (copies.is_empty ())
    return NULL_TREE;

  tree new_contracts = make_tree_vec (copies.length ());
  for (unsigned ix = 0; ix < copies.length (); ix++)
    TREE_VEC_ELT (new_contracts, ix) = copies[ix];
  return new_contracts;
}

/* Returns a copy of FNDECL contracts. This is used when emitting a contract.
 If we were to emit the original contract tree, any folding of the contract
 condition would affect the original contract too. The original contract
 tree needs to be preserved in case it is used to apply to a different
 function (for inheritance or wrapping reasons). */

static tree
copy_contracts (tree fndecl, contract_match_kind remap_kind = cmk_all)
{
  tree contracts = get_fn_contract_specifiers (fndecl);
  return copy_contracts_list (contracts, fndecl, remap_kind);
}

static void remap_dummy_this (tree, tree *);
static void remap_retval (tree, tree);

/* Add the contract statement CONTRACT to the current block if valid.  */

static bool
emit_contract_statement (tree contract)
{
  /* Only add valid contracts.  */
  if (contract == error_mark_node
      || CONTRACT_CONDITION (contract) == error_mark_node)
    return false;

  if (get_evaluation_semantic (contract) == CES_INVALID)
    return false;

  add_stmt (contract);
  return true;
}

/* Forward declarations.  */
static tree build_quick_enforce_reaction (location_t);
static tree build_contract_data_block_address (tree);
static tree declare_cxa_entry_point (contract_assertion_kind,
				     contract_evaluation_semantic, int);

/* Add a call or a direct evaluation of the pre checks.  */

static void
apply_preconditions (tree fndecl)
{
  if (flag_contract_checks_outlined)
    add_pre_condition_fn_call (fndecl);
  else
  {
    if (tree contract_copy = copy_contracts (fndecl, cmk_pre))
      for (tree contract : tree_vec_range (contract_copy))
	{
	  remap_dummy_this (fndecl, &CONTRACT_CONDITION (contract));
	  emit_contract_statement (contract);
	}
  }
}

static bool
postcondition_needs_retval_temp_p (tree fndecl)
{
  tree restype = TREE_TYPE (TREE_TYPE (fndecl));
  if (VOID_TYPE_P (restype) || !DECL_RESULT (fndecl))
    return false;

  /* Returned in memory: DECL_RESULT is addressable and, per Example 2, is
     the object the caller sees -- do not copy it.  */
  if (aggregate_value_p (restype, fndecl))
    return false;

  /* A scalar result needs a home too, and for a sharper reason than an
     aggregate does.  It is a gimple register, so gimplify_addr_expr spills it
     to a temporary of its own every time a predicate takes its address -- and
     a predicate may do so more than once:

       int f () post (r : rec (&r) && rec2 (addr_via_ref (r))) ...

     gives two spills and therefore two addresses for one result binding,
     inside a single evaluation of a single predicate.  [dcl.contract.res]/1
     binds the result name to one object; nothing permits two, and the
     predicate's value comes out wrong as a result (PR c++/112794).  Give it one
     home so every use in the predicate names the same object.

     This does move a direct `const_cast<int&>(r)++' off DECL_RESULT, which
     g++.dg/contracts/cpp26/expr.prim.id.unqual.p7-4.C pins -- so the caller
     copies the temporary back once the checks are done, keeping the mutation
     observable.  The copy-back is therefore not optional: a stand-in copied
     into but never copied back loses that mutation, which is worse than
     giving the result no home at all.  */

  /* The copy below is a bare INIT_EXPR, so only take this path for a type
     it is a correct initialization for.  Under the Itanium ABI anything
     less is returned in memory and has already been excluded above.  */
  if (!trivially_copyable_p (restype))
    return false;

  tree contracts = get_fn_contract_specifiers (fndecl);
  if (!contracts)
    return false;

  for (tree contract : tree_vec_range (contracts))
    if (POSTCONDITION_P (contract))
      {
	tree result = POSTCONDITION_IDENTIFIER (contract);
	if (result && DECL_P (result) && TREE_ADDRESSABLE (result))
	  return true;
      }

  return false;
}

/* Add a call or a direct evaluation of the post checks.
   For postconditions with captures, gate the predicate check on the
   initialized flag (set by the interleaved emission path).  */
/* Add a call or a direct evaluation of the post checks.  */

static void
apply_postconditions (tree fndecl)
{
  if (flag_contract_checks_outlined && DECL_POST_FN (fndecl))
    {
      add_post_condition_fn_call (fndecl);
      return;
    }

  /* Give the checks an addressable stand-in for the returned object when
     DECL_RESULT cannot supply one; remap_retval picks this up.  */
  if (postcondition_needs_retval_temp_p (fndecl))
    {
      tree restype = TREE_TYPE (TREE_TYPE (fndecl));
      tree tmp = build_decl (DECL_SOURCE_LOCATION (fndecl), VAR_DECL,
			     get_identifier ("__contract_retval"), restype);
      DECL_ARTIFICIAL (tmp) = 1;
      DECL_IGNORED_P (tmp) = 1;
      DECL_CONTEXT (tmp) = fndecl;
      TREE_ADDRESSABLE (tmp) = 1;
      layout_decl (tmp, 0);
      pushdecl (tmp);
      add_decl_expr (tmp);
      finish_expr_stmt (cp_build_init_expr (tmp, DECL_RESULT (fndecl)));
      hash_map_maybe_create<hm_ggc> (postcondition_retval_temps);
      postcondition_retval_temps->put (fndecl, tmp);
    }

  /* Walk original and copy in lockstep so we can look up capture flags
     by original contract tree.  For postconditions with captures, we
     skip copy_contracts (which can remap capture VAR_DECL references)
     and emit the original contract directly.  */
  tree contract_copy = copy_contracts (fndecl, cmk_post);
  if (!contract_copy)
    return;

  tree orig_contracts = get_fn_contract_specifiers (fndecl);
  int orig_ix = 0;
  int orig_len = orig_contracts ? TREE_VEC_LENGTH (orig_contracts) : 0;

  for (tree contract : tree_vec_range (contract_copy))
    {
      /* Advance through the originals to the postcondition this copy came
	 from; CONTRACT_COPY holds only postconditions, in source order.  */
      tree orig_contract = NULL_TREE;
      while (orig_ix < orig_len)
	{
	  tree orig = TREE_VEC_ELT (orig_contracts, orig_ix++);
	  if (POSTCONDITION_P (orig))
	    {
	      orig_contract = orig;
	      break;
	    }
	}

      /* If this postcondition has captures, gate on the initialized flag.  */
      tree *flag_p = NULL;
      if (orig_contract && POSTCONDITION_CAPTURES (orig_contract)
	  && postcondition_capture_flags)
	flag_p = postcondition_capture_flags->get (orig_contract);

      if (flag_p)
	{
	  /* Start from the ORIGINAL contract (not the copy) for postconditions
	     with captures, as copy_contracts can remap capture VAR_DECL refs.
	     But genericization rewrites the check's condition in place, and the
	     original is what a later redeclaration is compared against, so emit
	     a copy with a condition of its own: unshare_expr copies the
	     expression but keeps the capture VAR_DECLs.  A dynamically selected
	     postcondition's check is keyed by that copy, and dispatches on the
	     semantic chosen where its captures were initialized.  */
	  tree check = copy_node (orig_contract);
	  CONTRACT_CONDITION (check)
	    = unshare_expr (CONTRACT_CONDITION (orig_contract));
	  tree cond = *flag_p;
	  if (tree *sel_p = hash_map_safe_get (postcondition_capture_selections,
					       orig_contract))
	    {
	      note_dynamic_selection_site (check, /*select_p=*/false, *sel_p);
	      cond = dynamic_selection_runs_check (cond, *sel_p);
	    }
	  tree if_stmt = begin_if_stmt ();
	  finish_if_stmt_cond (cond, if_stmt);
	  emit_contract_statement (check);
	  finish_then_clause (if_stmt);
	  finish_if_stmt (if_stmt);
	}
      else
	emit_contract_statement (contract);
    }

  /* If the checks ran against a stand-in for the returned object, copy it
     back: having evaluated the predicates we owe their effects to the
     caller, and the stand-in is where those effects landed.  */
  if (postcondition_retval_temps)
    if (tree *tmp = postcondition_retval_temps->get (fndecl))
      finish_expr_stmt (build2 (MODIFY_EXPR, TREE_TYPE (*tmp),
				DECL_RESULT (fndecl), *tmp));
}

/* Wrap STMTS -- the postcondition checks of FNDECL -- in a cleanup that
   destroys the returned object if evaluating them exits via an exception,
   which a violation handler that throws will do.

   By the time the checks run the returned object has been initialized:
   [stmt.return]/5 sequences postcondition evaluation after the copy-
   initialization of the result and after the destruction of local variables.
   Unwinding past it without running its destructor leaks an object the
   program can no longer reach.

   This is the FALLBACK, not the usual path.  An ordinary function gets one
   sentinel-guarded cleanup spliced around the whole contracts block, covering
   the body and the checks together (see maybe_apply_function_contracts and
   maybe_splice_retval_cleanup); this wrapper is for the case that cleanup
   cannot reach -- a coroutine ramp, whose transform clears throwing_cleanup
   because it manages its own cleanups, so no sentinel is ever built.  The
   caller picks between them, and only one of the two is ever emitted, which
   is what keeps the object from being destroyed twice.

   No sentinel guard here, unlike maybe_splice_retval_cleanup: this region is
   reached only on the normal-completion path of the body, where the returned
   object necessarily exists, so there is nothing to test.

   NOTE this is deliberately more than the standard currently requires.
   [except.ctor]/2 destroys the returned object only for an exception thrown
   "during the destruction of temporaries or local variables for a return
   statement", and does not mention contract assertions; [basic.contract.eval]
   says a throwing handler behaves "as if the function body exits via that
   same exception", which describes a state where the result object was never
   initialized -- not the state we are actually in.  So nothing obliges us to
   run the destructor here, but leaking the object is not defensible, and the
   wording alone is no reason to change this back to a leak.  */

static tree
wrap_postconditions_in_retval_cleanup (tree fndecl, tree stmts)
{
  if (!flag_exceptions || !stmts)
    return stmts;

  tree retval = DECL_RESULT (fndecl);
  if (!retval
      || VOID_TYPE_P (TREE_TYPE (retval))
      || !TYPE_HAS_NONTRIVIAL_DESTRUCTOR (TREE_TYPE (retval)))
    return stmts;

  tree dtor = build_cleanup (retval);
  if (!dtor || dtor == error_mark_node)
    return stmts;

  tree cleanup = build_stmt (UNKNOWN_LOCATION, CLEANUP_STMT,
			     stmts, dtor, retval);
  CLEANUP_EH_ONLY (cleanup) = true;

  tree list = NULL_TREE;
  append_to_statement_list_force (cleanup, &list);
  return list;
}

/* Emit the preconditions of FNDECL, by apply_preconditions.  A
   destructor's come before its body and so before begin_destructor_body's
   work: set the vtable pointers first, so that the precondition sees the
   class whose destructor this is ([class.cdtor]), and destroy the bases and
   members if a check exits via an exception, which leaves a destructor
   whose subobjects are still there to destroy ([except.ctor]).  */

static void
apply_preconditions_in_cdtor (tree fndecl)
{
  if (!DECL_DESTRUCTOR_P (fndecl) || !current_class_type
      || !COMPLETE_TYPE_P (current_class_type))
    {
      apply_preconditions (fndecl);
      return;
    }
  tree region = push_stmt_list ();
  initialize_vtbl_ptrs (current_class_ptr);
  if (flag_exceptions && !type_noexcept_p (TREE_TYPE (fndecl)))
    push_base_cleanups (/*eh_only=*/true);
  apply_preconditions (fndecl);
  add_stmt (pop_stmt_list (region));
}

/* Before the postconditions of FNDECL, if it is a constructor whose
   postcondition checks can exit via an exception: push the cleanups that
   destroy its complete subobjects (or, delegating, the object) then
   ([except.ctor]), as an exception from its body would.  */

static void
push_constructor_postcondition_cleanups (tree fndecl)
{
  if (DECL_CONSTRUCTOR_P (fndecl) && flag_exceptions
      && postconditions_may_throw_p (fndecl))
    push_base_cleanups (/*eh_only=*/true);
}

/* Close the statement lists maybe_apply_function_contracts opened inside
   the user's body: the body of a lambda's capture BIND_EXPR, LAMBDA_BIND,
   and the operand of the function's EH spec block, EH_SPEC.  Either may be
   null.  The DECL_SAVED_TREE statement list is left for our caller.  */

}

/* Add contract handling to the function in FNDECL.

   When we have only pre-conditions, this simply prepends a call (or a direct
   evaluation, for cdtors) to the existing function body.

   When we have post conditions we build a try-finally block.
   If the function might throw then the handler in the try-finally is an
   EH_ELSE expression, where the post condition check is applied to the
   non-exceptional path, and an empty statement is added to the EH path.  If
   the function has a non-throwing eh spec, then the handler is simply the
   post-condition checker.  */

void
maybe_apply_function_contracts (tree fndecl)
{
  if (!handle_contracts_p (fndecl))
    /* We did nothing and the original function body statement list will be
       popped by our caller.  */
    return;

  /* If this is not a client side check and definition side checks are
     disabled, do nothing.  */
  if (!flag_contracts_definition_check
      && !DECL_CONTRACT_WRAPPER (fndecl))
    return;

  bool do_pre = has_active_preconditions (fndecl);
  bool do_post = has_active_postconditions (fndecl);
  /* We should not have reached here with nothing to do... */
  gcc_checking_assert (do_pre || do_post);

  /* If the function uses an EH spec block, the user's written body will be
     wrapped in a MUST_NOT_THROW_EXPR or EH_SPEC_BLOCK.  In that case we
     leave it in place and do our replacement inside it.  */
  tree eh_spec = NULL_TREE;
  tree fnbody;
  if (use_eh_spec_block (fndecl))
    {
      eh_spec = current_eh_spec_block;
      gcc_checking_assert (eh_spec
			   && (TREE_CODE (eh_spec) == MUST_NOT_THROW_EXPR
			       || TREE_CODE (eh_spec) == EH_SPEC_BLOCK));
      fnbody = TREE_OPERAND (eh_spec, 0);
      TREE_OPERAND (eh_spec, 0) = push_stmt_list ();
    }
  else
    {
      /* Maintain push/pop parity and strip a STATEMENT_LIST around a BIND_EXPR
	 so lambda handling below works.  We don't need this in the eh_spec
	 block above because we just popped in finish_eh_spec_block.  */
      fnbody = pop_stmt_list (DECL_SAVED_TREE (fndecl));
      DECL_SAVED_TREE (fndecl) = push_stmt_list ();
    }

  /* If we have a lambda with captures, ensure that those captures are in-
     scope for pre and post conditions.  */
  tree lambda_bind = NULL_TREE;
  if (LAMBDA_FUNCTION_P (fndecl)
      && TREE_CODE (fnbody) == BIND_EXPR)
    {
      lambda_bind = fnbody;
      tree extract = BIND_EXPR_BODY (fnbody);
      BIND_EXPR_BODY (fnbody) = NULL_TREE;
      add_stmt (fnbody);
      BIND_EXPR_BODY (fnbody) = push_stmt_list ();
      fnbody = extract;
    }

  /* Now add the pre and post conditions to the existing function body.
     This copies the approach used for function try blocks.  */

  /* We are called from finish_function with the sk_function_parms level
     current, so do_poplevel sees that same level again when it finishes the
     artificial block below -- exactly the test maybe_splice_retval_cleanup
     uses to recognise the function body.  That second visit is not a problem
     to be suppressed but the one we want: start_function_contracts asked for
     the body's splice to be deferred, so the single return-value cleanup is
     spliced here instead, around the body AND the postcondition checks.  A
     check that throws then destroys the returned object exactly once, by the
     same sentinel-guarded cleanup that covers the body.

     UNIFIED_RETVAL_CLEANUP is false when there is no sentinel to splice: a
     coroutine ramp, whose transform clears throwing_cleanup because it
     manages its own cleanups, and any function whose postconditions cannot
     throw.  Those fall back to wrapping the checks directly, below.

     The constructor/destructor exclusions are not redundant:
     current_retval_sentinel is #defined to current_vtt_parm, so for a cdtor
     it reads a genuine VTT parameter and would answer "yes" to a question
     about a sentinel that does not exist.  maybe_splice_retval_cleanup bails
     on cdtors for the same reason, and the two must agree or we would emit
     neither cleanup.

     The throwing_cleanup test is what keeps coroutines on the fallback: the
     coroutine transform runs before us and clears it, so the splice below
     would take its "only using the sentinel for an NRV" exit and emit
     nothing.  Claiming the unified path there would skip the wrapper too and
     leave the ramp's return object with no cleanup at all.  Every condition
     maybe_splice_retval_cleanup will apply has to be mirrored here, or the
     two disagree and we emit either none or both.  */
  const bool unified_retval_cleanup
    = (cp_function_chain->defer_retval_cleanup
       && cp_function_chain->throwing_cleanup
       && !DECL_CONSTRUCTOR_P (fndecl)
       && !DECL_DESTRUCTOR_P (fndecl)
       && current_retval_sentinel);

  /* The fallback, for the cases the unified cleanup does not reach.  Gated on
     the same question the unified path was gated on, so postconditions that
     cannot throw -- every one of them ignore, assume, quick_enforce or a
     P4298 noexcept_ variant -- now carry no cleanup at all, where before they
     carried one that could never run.  */
  const bool wrap_checks_directly
    = !unified_retval_cleanup && postconditions_may_throw_p (fndecl);

  tree compound_stmt = begin_compound_stmt (0);
  current_binding_level->artificial = true;

  /* Do not add locations for the synthesised code.  */
  location_t loc = UNKNOWN_LOCATION;

  /* For other cases, we call a function to process the check.  */

  if (do_pre)
    /* Add a precondition call, if we have one.  */
    apply_preconditions (fndecl);

  /* If there is no postcondition, just emit the body.  */
  if (!do_post)
    add_stmt (fnbody);
  else
    {
      tree try_fin = build_stmt (loc, TRY_FINALLY_EXPR, fnbody, NULL_TREE);
      add_stmt (try_fin);
      TREE_OPERAND (try_fin, 1) = push_stmt_list ();
      /* If we have exceptions, add
	 an EH_ELSE clause that allows the exception to propagate upwards
	 without encountering the post-condition checks.  */
      if (flag_exceptions)
	{
	  tree eh_else = build_stmt (loc, EH_ELSE_EXPR, NULL_TREE, NULL_TREE);
	  add_stmt (eh_else);
	  TREE_OPERAND (eh_else, 0) = push_stmt_list ();
	  apply_postconditions (fndecl);
	  TREE_OPERAND (eh_else, 0) = pop_stmt_list (TREE_OPERAND (eh_else, 0));
	  TREE_OPERAND (eh_else, 1) = void_node;
	}
      else
	apply_postconditions (fndecl);
      TREE_OPERAND (try_fin, 1) = pop_stmt_list (TREE_OPERAND (try_fin, 1));
    }
  TREE_OPERAND (try_fin, 1) = pop_stmt_list (TREE_OPERAND (try_fin, 1));

  /* Hand the splice back to do_poplevel: everything the cleanup must cover is
     now in this block, so closing it is what puts the cleanup in the right
     place.  */
  cp_function_chain->defer_retval_cleanup = false;
  finish_compound_stmt (compound_stmt);
  if (lambda_bind)
    BIND_EXPR_BODY (lambda_bind)
      = pop_stmt_list (BIND_EXPR_BODY (lambda_bind));
  if (eh_spec)
    TREE_OPERAND (eh_spec, 0)
      = pop_stmt_list (TREE_OPERAND (eh_spec, 0));
  /* The DECL_SAVED_TREE stmt list will be popped by our caller.  */
}

/* Rewrite the condition of contract in place, so that references to SRC's
   parameters are updated to refer to DST's parameters. The postcondition
   result variable is left unchanged.

   When declarations are merged, we sometimes need to update contracts to
   refer to new parameters.

   If DUPLICATE_P is true, this is called by duplicate_decls to rewrite
   contracts in terms of a new set of parameters.  This also preserves the
   references to postcondition results, which are not replaced during
   merging.  */

static void
remap_contract (tree src, tree dst, tree contract, bool duplicate_p)
{
  copy_body_data id;
  hash_map<tree, tree> decl_map;

  memset (&id, 0, sizeof (id));
  id.src_fn = src;
  id.dst_fn = dst;
  id.src_cfun = DECL_STRUCT_FUNCTION (src);
  id.decl_map = &decl_map;

  /* If we're merging contracts, don't copy local variables.  */
  id.copy_decl = duplicate_p ? retain_decl : copy_decl_no_change;

  id.transform_call_graph_edges = CB_CGE_DUPLICATE;
  id.transform_new_cfg = false;
  id.transform_return_to_modify = false;
  id.transform_parameter = true;

  /* Make sure not to unshare trees behind the front-end's back
     since front-end specific mechanisms may rely on sharing.  */
  id.regimplify = false;
  id.do_not_unshare = true;
  id.do_not_fold = true;

  /* We're not inside any EH region.  */
  id.eh_lp_nr = 0;

  bool do_remap = false;

  /* Insert parameter remappings.  */
  gcc_checking_assert (TREE_CODE (src) == FUNCTION_DECL);
  gcc_checking_assert (TREE_CODE (dst) == FUNCTION_DECL);

  int src_num_artificial_args = num_artificial_parms_for (src);
  int dst_num_artificial_args = num_artificial_parms_for (dst);

  for (tree sp = DECL_ARGUMENTS (src), dp = DECL_ARGUMENTS (dst);
       sp || dp;
       sp = DECL_CHAIN (sp), dp = DECL_CHAIN (dp))
    {
      if (!sp && dp
	  && TREE_CODE (contract) == POSTCONDITION_STMT
	  && DECL_CHAIN (dp) == NULL_TREE)
	{
	  gcc_assert (!duplicate_p);
	  if (tree result = POSTCONDITION_IDENTIFIER (contract))
	    {
	      gcc_assert (DECL_P (result));
	      insert_decl_map (&id, result, dp);
	      do_remap = true;
	    }
	  break;
	}
      gcc_assert (sp && dp);

      if (sp == dp)
	continue;

      insert_decl_map (&id, sp, dp);
      do_remap = true;

      /* First artificial arg is *this. We want to remap that.  However, we
	 want to skip _in_charge param and __vtt_parm.  Do so now.  */
      if (src_num_artificial_args > 0)
	{
	  while (--src_num_artificial_args,src_num_artificial_args > 0)
	    sp = DECL_CHAIN (sp);
	}
      if (dst_num_artificial_args > 0)
	{
	  while (--dst_num_artificial_args,dst_num_artificial_args > 0)
	    dp = DECL_CHAIN (dp);
	}
    }

  /* An outlined check function gets a copy of the predicate even when no
     parameter needs remapping, so that it owns its temporaries.  */
  if (!do_remap && duplicate_p)
    return;

  /* A lambda's capture proxy is a local whose DECL_VALUE_EXPR reads the
     capture through the closure parameter.  Copying the proxy keeps that
     expression, still naming SRC's parameter; replace the proxy by its
     value expression, remapped like the rest.  */
  if (!duplicate_p && LAMBDA_FUNCTION_P (src))
    {
      hash_set<tree> proxies;
      auto collect = [] (tree *tp, int *, void *data) -> tree
	{
	  if (VAR_P (*tp) && is_capture_proxy (*tp))
	    static_cast<hash_set<tree> *> (data)->add (*tp);
	  return NULL_TREE;
	};
      cp_walk_tree_without_duplicates (&CONTRACT_CONDITION (contract),
				       collect, &proxies);
      for (tree proxy : proxies)
	{
	  tree ve = unshare_expr (DECL_VALUE_EXPR (proxy));
	  walk_tree (&ve, copy_tree_body_r, &id, NULL);
	  insert_decl_map (&id, proxy, ve);
	}
    }

  /* The generic walker does not enter a lambda, but the capture initializers
     of a lambda in the condition name parameters too; remap those
     separately.  (A cp_walk_tree of the whole condition would also remap
     the C++ trees the generic walk deliberately leaves alone, such as pack
     expansions.)  */
  auto_vec<tree> lambdas;
  auto collect_lambdas = [] (tree *tp, int *, void *data) -> tree
    {
      if (TREE_CODE (*tp) == LAMBDA_EXPR)
	static_cast<auto_vec<tree> *> (data)->safe_push (*tp);
      return NULL_TREE;
    };
  cp_walk_tree_without_duplicates (&CONTRACT_CONDITION (contract),
				   collect_lambdas, &lambdas);
  walk_tree (&CONTRACT_CONDITION (contract), copy_tree_body_r, &id, NULL);
  for (tree lambda : lambdas)
    for (tree cap = LAMBDA_EXPR_CAPTURE_LIST (lambda); cap;
	 cap = TREE_CHAIN (cap))
      walk_tree (&TREE_VALUE (cap), copy_tree_body_r, &id, NULL);

  /* A copy for an outlined check function is emitted there (GCC-1041).  */
  if (!duplicate_p)
    remap_predicate_temporaries (&CONTRACT_CONDITION (contract));
}

/* Returns a copy of SOURCE contracts where any references to SOURCE's
   PARM_DECLs have been rewritten to the corresponding PARM_DECL in DEST.  */

tree
copy_and_remap_contracts (tree dest, tree source,
			  contract_match_kind remap_kind)
{
  tree contracts = get_fn_contract_specifiers (source);
  if (!contracts)
    return NULL_TREE;

  auto_vec<tree> copies (TREE_VEC_LENGTH (contracts));
  for (tree contract : tree_vec_range (contracts))
    {
      if ((remap_kind == cmk_pre
	   && TREE_CODE (contract) == POSTCONDITION_STMT)
	  || (remap_kind == cmk_post
	      && TREE_CODE (contract) == PRECONDITION_STMT))
	continue;

      tree stmt = copy_node (contract);

      /* If we have an erroneous postcondition identifier, we also mark the
	 condition as invalid so only need to check that.  */
      if (CONTRACT_CONDITION (stmt) != error_mark_node)
	remap_contract (source, dest, stmt, /*duplicate_p=*/true);

      if (TREE_CODE (stmt) == POSTCONDITION_STMT)
	{
	  /* If we have a postcondition return value placeholder, then
	     ensure the copied one has the correct context.  */
	  tree var = POSTCONDITION_IDENTIFIER (stmt);
	  if (var && var != error_mark_node)
	    DECL_CONTEXT (var) = dest;
	}

      if (CONTRACT_COMMENT (stmt) != error_mark_node)
	CONTRACT_COMMENT (stmt) = copy_node (CONTRACT_COMMENT (stmt));

      copies.quick_push (stmt);
    }

  if (copies.is_empty ())
    return NULL_TREE;

  tree contracts_copy = make_tree_vec (copies.length ());
  for (unsigned ix = 0; ix < copies.length (); ix++)
    TREE_VEC_ELT (contracts_copy, ix) = copies[ix];

  return contracts_copy;
}

/* Set the (maybe) parsed contract specifiers CONTRACTS for DECL.
   CONTRACTS is either  NULL_TREE or a TREE_VEC of contract statements.  */

void
set_fn_contract_specifiers (tree decl, tree contracts)
{
  if (!decl || error_operand_p (decl))
    return;

  gcc_checking_assert (!contracts || TREE_CODE (contracts) == TREE_VEC);

  bool existed = false;
  contract_decl& rd
    = hash_map_safe_get_or_insert<hm_ggc> (contract_decl_map, decl, &existed);
  if (!existed)
    {
      /* This is the first time we encountered this decl, save the location
	 for error messages.  This will ensure all error messages refer to the
	 contracts used for the function.  */
      location_t decl_loc = DECL_SOURCE_LOCATION (decl);
      location_t cont_end = decl_loc;
      if (contracts)
	cont_end = get_contract_end_loc (contracts);
      rd.note_loc = make_location (decl_loc, decl_loc, cont_end);
    }
  rd.contract_specifiers = contracts;
}

/* Update the entry for DECL in the map of contract specifiers with the
  contracts in CONTRACTS.  */

void
update_fn_contract_specifiers (tree decl, tree contracts)
{
  if (!decl || error_operand_p (decl))
    return;

  bool existed = false;
  contract_decl& rd
    = hash_map_safe_get_or_insert<hm_ggc> (contract_decl_map, decl, &existed);
  gcc_checking_assert (existed);

  /* We should only get here when we parse deferred contracts.  */
  gcc_checking_assert (!contract_any_deferred_p (contracts));

  rd.contract_specifiers = contracts;
}

/* When a decl is about to be removed, then we need to release its content and
   then take it out of the map.  */

void
remove_decl_with_fn_contracts_specifiers (tree decl)
{
  if (contract_decl *p = hash_map_safe_get (contract_decl_map, decl))
    {
      p->contract_specifiers = NULL_TREE;
      contract_decl_map->remove (decl);
    }
}

/* If this function has contract specifiers, then remove them, but leave the
   function registered.  */

void
remove_fn_contract_specifiers (tree decl)
{
  if (contract_decl *p = hash_map_safe_get (contract_decl_map, decl))
    {
      p->contract_specifiers = NULL_TREE;
    }
}

/* Get the contract specifier list for this DECL if there is one.  */

tree
get_fn_contract_specifiers (tree decl)
{
  if (contract_decl *p = hash_map_safe_get (contract_decl_map, decl))
    return p->contract_specifiers;
  return NULL_TREE;
}

/* A redeclaration match that could not be performed where redeclarations are
   merged, because one side's predicate had not been parsed yet.

   Every function contract is now token-cached at its declarator and replayed
   once the function's parameters can be put back in scope, so by the time
   duplicate_decls runs the two predicates being compared may still be
   DEFERRED_PARSE.  Comparing them there would compare two unparsed nodes and
   silently accept any mismatch.  The comparison is recorded instead and run
   from flush_deferred_contract_matches, once both sides have been parsed.

   The contract vectors are kept rather than the declarations: duplicate_decls
   merges newdecl into olddecl and the former does not survive, while the
   vectors are the operands match_contract_specifiers actually reads, and the
   late parse updates their conditions in place.  The locations are taken here
   for the same reason -- they must describe where the declarations were
   written, not wherever the parser has reached when the match finally runs.  */

struct GTY(()) deferred_contract_match
{
  tree old_contracts;
  tree new_contracts;
  /* The declaration that survives the merge; it supplies the parameters the
     redeclaration's predicate is parsed against.  */
  tree fndecl;
  /* The redeclaration's parameter names, kept because the declaration itself
     does not survive to be asked.  */
  tree new_parm_names;
  location_t old_loc;
  location_t new_loc;
  /* True when the entry is not a comparison but the check that a
     redeclaration does not ADD contracts to a function first declared
     without them.  OLD_CONTRACTS is null for those, there being none, and
     OLD_LOC is the first declaration rather than a contract on it.  */
  bool adds_p;
};

static GTY(()) vec<deferred_contract_match, va_gc> *deferred_contract_matches;

/* The parameter names of DECL as a TREE_LIST, so that they can be compared
   after DECL has been reclaimed.  */

static tree
contract_parm_name_list (tree decl)
{
  tree names = NULL_TREE;
  for (tree parm = DECL_ARGUMENTS (decl); parm; parm = DECL_CHAIN (parm))
    names = tree_cons (NULL_TREE, DECL_NAME (parm), names);
  return nreverse (names);
}

/* Whether DECL has exactly as many parameters as NAMES lists.  The names
   themselves need not agree: the predicate is parsed with DECL's parameters
   bound under the redeclaration's names, so a renamed parameter resolves to
   the right one positionally.  Only the count has to line up.  */

static bool
contract_parm_count_matches_p (tree decl, tree names)
{
  tree parm = DECL_ARGUMENTS (decl);
  for (; parm && names; parm = DECL_CHAIN (parm), names = TREE_CHAIN (names))
    ;
  return !parm && !names;
}

/* Run every recorded match that can now be run.  Called after each late
   parse.  LATE_PARSE is supplied by the parser, which owns the token caches.

   An entry becomes runnable once the surviving declaration's own predicate
   has been parsed.  The redeclaration's predicate usually has not been and
   never will be: duplicate_decls drops its contract_decl_map entry and frees
   the declaration, so nothing walks it.  It is parsed here instead, against
   the surviving declaration's parameters, bound under the names the
   redeclaration itself used -- the two may spell them differently, and a
   definition in between will have replaced the names with its own.  Only a
   differing parameter COUNT defeats that, and two declarations of one
   function cannot differ there.  */

void
flush_deferred_contract_matches (late_contract_parse_fn late_parse)
{
  static bool flushing = false;

  if (!deferred_contract_matches || flushing)
    return;

  temp_override<bool> guard (flushing, true);

  unsigned ix = 0;
  while (ix < deferred_contract_matches->length ())
    {
      /* By value: the entry is removed while it is still in use below.  */
      deferred_contract_match m = (*deferred_contract_matches)[ix];

      if (m.adds_p)
	{
	  if (contract_any_deferred_p (m.new_contracts))
	    {
	      if (!late_parse
		  || !m.fndecl
		  || !contract_parm_count_matches_p (m.fndecl,
						     m.new_parm_names))
		{
		  deferred_contract_matches->ordered_remove (ix);
		  continue;
		}
	      late_parse (m.fndecl, m.new_contracts, m.new_parm_names);
	      if (contract_any_deferred_p (m.new_contracts))
		{
		  deferred_contract_matches->ordered_remove (ix);
		  continue;
		}
	    }

	  /* A predicate that did not parse has already been reported at the
	     point it was written.  It never became a contract, so it did not
	     add one either.  */
	  if (contract_all_valid_p (m.new_contracts))
	    {
	      auto_diagnostic_group d;
	      error_at (m.new_loc, "declaration adds contracts to %q#D",
			m.fndecl);
	      inform (m.old_loc, "first declared here");
	    }

	  /* Rejected either way, so they are not this function's contracts.
	     Dropping them is what lets a THIRD declaration still be compared
	     with the first, which has none: while they stayed recorded, the
	     next redeclaration was compared against the very contracts that
	     had just been refused, and so was either accepted in silence or
	     reported as a mismatch rather than as another addition.  */
	  remove_fn_contract_specifiers (m.fndecl);
	  deferred_contract_matches->ordered_remove (ix);
	  continue;
	}

      /* Still waiting on the surviving declaration.  */
      if (contract_any_deferred_p (m.old_contracts))
	{
	  ++ix;
	  continue;
	}

      if (contract_any_deferred_p (m.new_contracts))
	{
	  if (!late_parse
	      || !m.fndecl
	      || !contract_parm_count_matches_p (m.fndecl, m.new_parm_names))
	    {
	      deferred_contract_matches->ordered_remove (ix);
	      continue;
	    }

	  late_parse (m.fndecl, m.new_contracts, m.new_parm_names);

	  /* If it still did not parse, there is nothing to compare.  */
	  if (contract_any_deferred_p (m.new_contracts))
	    {
	      deferred_contract_matches->ordered_remove (ix);
	      continue;
	    }
	}

      match_contract_specifiers (m.old_loc, m.old_contracts,
				 m.new_loc, m.new_contracts);
      deferred_contract_matches->ordered_remove (ix);
    }
}

/* A subroutine of duplicate_decls. Diagnose issues in the redeclaration of
   guarded functions.  */

void
check_redecl_contract (tree newdecl, tree olddecl)
{
  if (!flag_contracts)
    return;

  if (TREE_CODE (newdecl) == TEMPLATE_DECL)
    newdecl = DECL_TEMPLATE_RESULT (newdecl);
  if (TREE_CODE (olddecl) == TEMPLATE_DECL)
    olddecl = DECL_TEMPLATE_RESULT (olddecl);

  /* An implicit instantiation is not a declaration anyone wrote: an explicit
     specialization that register_specialization merges with one is the
     first declaration of that specialization, and its contracts are its
     own.  */
  if (DECL_IMPLICIT_INSTANTIATION (olddecl)
      && DECL_TEMPLATE_SPECIALIZATION (newdecl))
    {
      /* OLDDECL is the node that survives the merge.  It has exactly
	 NEWDECL's contracts -- none, if NEWDECL has none: an explicit
	 specialization does not inherit the ones the implicit instantiation
	 was given from the template -- onto its own parameters (the tokens,
	 while deferred), so later redeclarations compare with them.  */
      tree nc = get_fn_contract_specifiers (newdecl);
      if (!nc)
	remove_fn_contract_specifiers (olddecl);
      else if (contract_any_deferred_p (nc))
	{
	  /* The tokens are replayed against OLDDECL's parameters, which
	     still carry the names the template gave them.  OLDDECL is the
	     specialization from here on, so give them the names it wrote:
	     `template<> int g<double> (double a) pre (a > 1);' must find
	     `a'.  A definition replaces the parameters with its own anyway;
	     a declaration keeps OLDDECL's, so this is the only point at
	     which the specialization's names can reach them.  */
	  for (tree op = DECL_ARGUMENTS (olddecl),
		 np = DECL_ARGUMENTS (newdecl);
	       op && np; op = DECL_CHAIN (op), np = DECL_CHAIN (np))
	    DECL_NAME (op) = DECL_NAME (np);
	  set_fn_contract_specifiers (olddecl, nc);
	}
      else
	set_fn_contract_specifiers (olddecl,
				    copy_and_remap_contracts (olddecl,
							      newdecl));
      return;
    }

  tree new_contracts = get_fn_contract_specifiers (newdecl);
  tree old_contracts = get_fn_contract_specifiers (olddecl);

  if (!old_contracts && !new_contracts)
    return;

  /* We should always be comparing with the 'first' declaration which should
   have been recorded already (if it has contract specifiers).  However
   if the new decl is trying to add contracts, that is an error and we do
   not want to create a map entry yet.  */
  contract_decl *rdp = hash_map_safe_get (contract_decl_map, olddecl);
  gcc_checking_assert(rdp || !old_contracts);

  location_t new_loc = DECL_SOURCE_LOCATION (newdecl);
  /* An explicit specialization is a function of its own, so this holds for
     its redeclarations too.  */
  if (new_contracts && !old_contracts)
    {
      /* If a re-declaration has contracts, they must be the same as those
       that appear on the first declaration seen (they cannot be added).  */
      location_t cont_end = get_contract_end_loc (new_contracts);
      cont_end = make_location (new_loc, new_loc, cont_end);

      /* Whether there is anything to complain about is not yet known when
	 the predicate has not been parsed: one that fails to parse never
	 becomes a contract, and is reported where it was written, so
	 "declaration adds contracts" on top of it is noise.  Record the
	 check and run it from flush_deferred_contract_matches, which is
	 also the only point at which the contracts can be dropped again --
	 update_contract_arguments copies them onto the surviving
	 declaration after this runs, whatever is decided here.  */
      if (contract_any_deferred_p (new_contracts))
	{
	  deferred_contract_match m
	    = { NULL_TREE, new_contracts, olddecl,
		contract_parm_name_list (newdecl),
		DECL_SOURCE_LOCATION (olddecl), cont_end, /*adds_p=*/true };
	  vec_safe_push (deferred_contract_matches, m);
	  return;
	}

      auto_diagnostic_group d;
      error_at (cont_end, "declaration adds contracts to %q#D", olddecl);
      inform (DECL_SOURCE_LOCATION (olddecl), "first declared here");
      return;
    }

  if (old_contracts && !new_contracts)
    /* We allow re-declarations to omit contracts declared on the initial decl.
       In fact, this is required if the conditions contain lambdas.  Check if
       all the parameters are correctly const qualified. */
    check_postconditions_in_redecl (olddecl, newdecl);
  /* A friend redeclaration is not special here.  It was, back when a
     friend's were the only deferred contracts and there was nowhere to
     record a comparison that could not yet be made; the queue below is that
     place, and a friend belongs in it like any other redeclaration.  Taking
     the friend out of the queue is what left one accepted however it was
     spelled -- undeclared names and contradictory conditions alike --
     because the queue is also the only thing that parses it.  */
  else if (contract_any_deferred_p (old_contracts)
	   || contract_any_deferred_p (new_contracts))
    {
      /* One side has not been parsed yet, so the two cannot be compared
	 here.  Record the comparison and run it from
	 flush_deferred_contract_matches once both have been.  Every function
	 contract is deferred to its late parse, so doing nothing here would
	 skip redeclaration matching entirely and accept any mismatch in
	 silence.  */
      location_t cont_end = get_contract_end_loc (new_contracts);
      cont_end = make_location (new_loc, new_loc, cont_end);
      deferred_contract_match m
	= { old_contracts, new_contracts, olddecl,
	    contract_parm_name_list (newdecl), rdp->note_loc, cont_end,
	    /*adds_p=*/false };
      vec_safe_push (deferred_contract_matches, m);
    }
  else
    {
      gcc_checking_assert (old_contracts);
      location_t cont_end = get_contract_end_loc (new_contracts);
      cont_end = make_location (new_loc, new_loc, cont_end);
      /* We have two sets - they should match or we issue a diagnostic.  */
      match_contract_specifiers (rdp->note_loc, old_contracts,
				 cont_end, new_contracts);
    }

  return;
}

/* DECL declares an explicit specialization of a member template of a class
   template specialization:

     template<> template<class Q> int A<long>::f (long a, Q) pre (a > 3);

   check_explicit_specialization folds it into RESULT, the pattern of the
   member template A<long> instantiated, rather than having duplicate_decls
   merge the two, so do here what duplicate_decls does for the contracts.
   REDECL_P if RESULT already is that specialization and DECL redeclares it;
   DEFINING_P if DECL is a definition, whose parameters replace RESULT's.
   grokfndecl gives RESULT DECL's contracts afterwards if it has none.  */

void
member_template_spec_contracts (tree decl, tree result, bool redecl_p,
				bool defining_p)
{
  if (!redecl_p)
    {
      /* The first declaration of the specialization.  The contracts the
	 instantiated member was given from the template are not the
	 specialization's.  Its own predicates are replayed against RESULT's
	 parameters, which still carry the names the template gave them, so
	 give them the names DECL wrote, as check_redecl_contract does for an
	 implicit instantiation; a definition replaces them anyway.  */
      remove_fn_contract_specifiers (result);
      if (!defining_p)
	for (tree op = DECL_ARGUMENTS (result), np = DECL_ARGUMENTS (decl);
	     op && np; op = DECL_CHAIN (op), np = DECL_CHAIN (np))
	  DECL_NAME (op) = DECL_NAME (np);
      return;
    }

  /* A redeclaration: compare its contracts with the specialization's.  */
  check_redecl_contract (decl, result);

  if (!defining_p)
    return;

  /* A definition's parameters are about to replace RESULT's.  Its own
     contracts are what its body is checked against, as
     update_contract_arguments has it; without any, RESULT's are rewritten
     in terms of the definition's parameters.  */
  tree contracts = get_fn_contract_specifiers (decl);
  if (contracts)
    set_fn_contract_specifiers (result, contracts);
  else if ((contracts = get_fn_contract_specifiers (result))
	   && !contract_any_deferred_p (contracts))
    {
      contracts = copy_and_remap_contracts (decl, result);
      /* The copies' own decls belong to RESULT, which survives, not to
	 DECL.  */
      for (tree c : tree_vec_range (contracts))
	if (POSTCONDITION_P (c))
	  {
	    tree var = POSTCONDITION_IDENTIFIER (c);
	    if (var && var != error_mark_node)
	      DECL_CONTEXT (var) = result;
	  }
      set_fn_contract_specifiers (result, contracts);
    }
}

/* Update the contracts of DEST to match the argument names from contracts
  of SRC. When we merge two declarations in duplicate_decls, we preserve the
  arguments from the new declaration, if the new declaration is a
  definition. We need to update the contracts accordingly.  */

void
update_contract_arguments (tree srcdecl, tree destdecl)
{
  tree src_contracts = get_fn_contract_specifiers (srcdecl);
  tree dest_contracts = get_fn_contract_specifiers (destdecl);

  if (!src_contracts && !dest_contracts)
    return;

  /* Check if src even has contracts. It is possible that a redeclaration
    does not have contracts. Is this is the case, first apply contracts
    to src.  */
  if (!src_contracts)
    {
      if (contract_any_deferred_p (dest_contracts))
	{
	  set_fn_contract_specifiers (srcdecl, dest_contracts);
	  /* Nothing more to do here.  */
	  return;
	}
      else
	set_fn_contract_specifiers
	  (srcdecl, copy_and_remap_contracts (srcdecl, destdecl));
    }

  /* For deferred contracts, we currently copy the tokens from the redeclaration
    onto the decl that will be preserved. This is not ideal because the
    redeclaration may have erroneous contracts.
    For non deferred contracts we currently do copy and remap, which is doing
    The copy is unconditional on purpose, and it is tempting to think it
    should not be: the first declaration's contracts are the function's, so
    a later declaration's look like they exist only to be compared.  An
    out-of-line DEFINITION also arrives here as SRCDECL, though, and its own
    token cache is what its body has to be checked against -- withhold the
    copy and it is checked against the in-class text instead.  */
    more than we need.  */
  if (contract_any_deferred_p (src_contracts))
    set_fn_contract_specifiers (destdecl, src_contracts);
  else
    {
      /* Temporarily rename the arguments to get the right mapping.  */
      tree tmp_arguments = DECL_ARGUMENTS (destdecl);
      DECL_ARGUMENTS (destdecl) = DECL_ARGUMENTS (srcdecl);
      set_fn_contract_specifiers (destdecl,
				  copy_and_remap_contracts (destdecl, srcdecl));
      DECL_ARGUMENTS (destdecl) = tmp_arguments;
    }
}

/* Checks if a contract check wrapper is needed for fndecl.  */

static bool
should_contract_wrap_call (bool do_pre, bool do_post)
{
  /* Only if the target function actually has any contracts.  */
  if (!do_pre && !do_post)
    return false;


  return ((flag_contract_client_check > 1)
	  || ((flag_contract_client_check > 0)
	      && do_pre));
}

/* Possibly replace call with a call to a wrapper function which
   will do the contracts check required around a CALL to FNDECL.  */

tree
maybe_contract_wrap_call (tree fndecl, tree call)
{
  /* We can be called from build_cxx_call without a known callee.  */
  if (!fndecl)
    return call;

  if (error_operand_p (fndecl) || !call || call == error_mark_node)
    return error_mark_node;

  if (!handle_contracts_p (fndecl))
    return call;

  bool do_pre = has_active_preconditions (fndecl);
  bool do_post = has_active_postconditions (fndecl);

  /* Check if we need a wrapper.  */
  if (!should_contract_wrap_call (do_pre, do_post))
    return call;

  /* Build the declaration of the wrapper, if we need to.  */
  tree wrapdecl = get_or_create_contract_wrapper_function (fndecl);

  unsigned nargs = call_expr_nargs (call);
  vec<tree, va_gc> *argwrap;
  vec_alloc (argwrap, nargs);

  tree arg;
  call_expr_arg_iterator iter;
  FOR_EACH_CALL_EXPR_ARG (arg, iter, call)
    argwrap->quick_push (arg);

  tree wrapcall = build_call_expr_loc_vec (DECL_SOURCE_LOCATION (wrapdecl),
					   wrapdecl, argwrap);

  return wrapcall;
}

/* Map traversal callback to define a wrapper function.
   This generates code for client-side contract check wrappers and the
   noexcept wrapper around the contract violation handler.  */

bool
define_contract_wrapper_func (const tree& fndecl, const tree& wrapdecl, void*)
{
  /* If we already built this function on a previous pass, then do nothing.  */
  if (DECL_INITIAL (wrapdecl) && DECL_INITIAL (wrapdecl) != error_mark_node)
    return true;

  gcc_checking_assert (!DECL_HAS_CONTRACTS_P (wrapdecl));
  /* We check postconditions if postcondition checks are enabled for clients.
    We should not get here unless there are some checks to make.  */
  bool check_post = flag_contract_client_check > 1;
  /* For wrappers on CDTORs we need to refer to the original contracts,
     when the wrapper is around a clone.  */
  set_fn_contract_specifiers ( wrapdecl,
		      copy_and_remap_contracts (wrapdecl, DECL_ORIGIN (fndecl),
						check_post? cmk_all : cmk_pre));

  start_preparsed_function (wrapdecl, /*DECL_ATTRIBUTES*/NULL_TREE,
			    SF_DEFAULT | SF_PRE_PARSED);
  tree body = begin_function_body ();
  tree compound_stmt = begin_compound_stmt (BCS_FN_BODY);

  vec<tree, va_gc> * args = build_arg_list (wrapdecl);

  /* We do not support contracts on virtual functions yet.  */
  gcc_checking_assert (!DECL_IOBJ_MEMBER_FUNCTION_P (fndecl)
		       || !DECL_VIRTUAL_P (fndecl));

  tree call = build_thunk_like_call (fndecl, args->length (), args->address ());

  finish_return_stmt (call);

  finish_compound_stmt (compound_stmt);
  finish_function_body (body);
  expand_or_defer_fn (finish_function (/*inline_p=*/false));
  return true;
}

/* If any wrapper functions have been declared, emit their definition.
   This might be called multiple times, as we instantiate functions. When
   the processing here adds more wrappers, then flag to the caller that
   possible additional instantiations should be considered.
   Once instantiations are complete, this will be called with done == true.  */

bool
emit_contract_wrapper_func (bool done)
{
  if (!decl_wrapper_fn || decl_wrapper_fn->is_empty ())
    return false;
  size_t start_elements = decl_wrapper_fn->elements ();
  decl_wrapper_fn->traverse<void *, define_contract_wrapper_func>(NULL);
  bool more = decl_wrapper_fn->elements () > start_elements;
  if (done)
    decl_wrapper_fn->empty ();
  gcc_checking_assert (!done || !more);
  return more;
}

/* Mark most of a contract as being invalid.  */

tree
invalidate_contract (tree contract)
{
  if (TREE_CODE (contract) == POSTCONDITION_STMT
      && POSTCONDITION_IDENTIFIER (contract))
    POSTCONDITION_IDENTIFIER (contract) = error_mark_node;
  CONTRACT_CONDITION (contract) = error_mark_node;
  CONTRACT_COMMENT (contract) = error_mark_node;
  return contract;
}

/* Returns an invented parameter declaration of the form 'TYPE ID' for the
   purpose of parsing the postcondition.

   We use a PARM_DECL instead of a VAR_DECL so that tsubst forces a lookup
   in local specializations when we instantiate these things later.  */

/* [basic.scope.contract]/2: a result name that is not name-independent
   may not potentially conflict with a declaration whose target scope is the
   function parameter scope of the function, or, for a lambda, the nearest
   enclosing lambda scope.  DECL is the result name, not yet pushed into the
   contract scope.  This holds whatever the evaluation semantic and whether
   or not the declaration is a definition, so it is checked here, where the
   result name is made.  */

/* -Wshadow for the result name DECL, which hides SEEN, a variable,
   parameter or data member of an enclosing scope that it may lawfully
   hide; worded as check_local_shadow words the same cases for a structured
   binding (DECISIONS.md E229).  */

static void
warn_result_name_shadow (tree decl, tree seen)
{
  if (!VAR_P (seen) && TREE_CODE (seen) != PARM_DECL
      && TREE_CODE (seen) != FIELD_DECL)
    return;
  /* Another result name, or something else the compiler made up.  */
  if (DECL_ARTIFICIAL (seen) && !is_capture_proxy (seen))
    return;

  auto_diagnostic_group d;
  bool warned;
  location_t loc = DECL_SOURCE_LOCATION (decl);
  if (DECL_CLASS_SCOPE_P (seen))
    warned = warning_at (loc, OPT_Wshadow,
			 "declaration of %qD shadows a member of %qT",
			 decl, DECL_CONTEXT (seen));
  else if (DECL_NAMESPACE_SCOPE_P (seen))
    warned = warning_at (loc, OPT_Wshadow,
			 "declaration of %qD shadows a global declaration",
			 decl);
  else
    warned = warning_at (loc, OPT_Wshadow_local,
			 "declaration of %qD shadows a previous local", decl);
  if (warned)
    inform (DECL_SOURCE_LOCATION (seen), "shadowed declaration is here");
}

/* -Wunused-variable for a result name RESULT the predicate never uses, as
   for an unused structured binding (DECISIONS.md E229).  [[maybe_unused]]
   marks it used, and the name-independent `_' is exempt.  */

void
check_result_name_unused (tree result)
{
  if (!result || TREE_CODE (result) != PARM_DECL || TREE_USED (result)
      || id_equal (DECL_NAME (result), "_"))
    return;
  warning_at (DECL_SOURCE_LOCATION (result), OPT_Wunused_variable,
	      "unused result name %qD", result);
}

/* Apply the attribute-specifier-seq ATTRS written on a result name to the
   result variable *RESULT.  [[deprecated]] does not apply to a result name,
   which is not a variable ([dcl.attr.deprecated], DECISIONS.md E244), so
   it is ignored with a warning rather than making each use of the name
   deprecated.  */

void
apply_result_name_attributes (tree *result, tree attrs)
{
  if (!attrs || *result == error_mark_node)
    return;
  tree kept = NULL_TREE;
  for (tree a = attrs; a; a = TREE_CHAIN (a))
    if (is_attribute_p ("deprecated", get_attribute_name (a)))
      warning_at (DECL_SOURCE_LOCATION (*result), OPT_Wattributes,
		  "%qE attribute ignored on a result name",
		  get_attribute_name (a));
    else
      kept = tree_cons (TREE_PURPOSE (a), TREE_VALUE (a), kept);
  if (kept)
    cplus_decl_attributes (result, nreverse (kept), 0);
}

static void
check_result_name_conflict (tree decl)
{
  /* A result-name-introducer _ is name-independent ([basic.scope.scope]);
     name_independent_decl_p does not know PARM_DECLs.  */
  if (id_equal (DECL_NAME (decl), "_"))
    return;
  tree seen = lookup_name (DECL_NAME (decl));
  if (!seen)
    return;

  /* The scope the contract's function declares its parameters in is the
     nearest one outside the contract scope.  */
  cp_binding_level *scope = current_binding_level;
  while (scope && scope->kind == sk_contract)
    scope = scope->level_chain;

  bool parm_p = false;
  if (TREE_CODE (seen) == PARM_DECL && !DECL_ARTIFICIAL (seen) && scope)
    {
      if (scope->kind == sk_function_parms)
	{
	  for (cxx_binding *b = IDENTIFIER_BINDING (DECL_NAME (decl)); b;
	       b = b->previous)
	    if (b->value == seen)
	      {
		parm_p = b->scope == scope;
		break;
	      }
	}
      else
	/* A lambda's contracts are parsed once its captures are in scope,
	   inside its body; its parameters are then those of the function
	   being defined.  */
	parm_p = (current_function_decl
		  && LAMBDA_FUNCTION_P (current_function_decl)
		  && DECL_CONTEXT (seen) == current_function_decl);
    }
  /* An init-capture of the lambda whose contract this is.  A simple capture
     declares nothing, so its proxy does not count.  */
  bool init_capture_p
    = (!parm_p && current_function_decl
       && LAMBDA_FUNCTION_P (current_function_decl)
       && is_capture_proxy (seen) && !is_normal_capture_proxy (seen)
       && DECL_CONTEXT (seen) == current_function_decl);
  if (!parm_p && !init_capture_p)
    {
      warn_result_name_shadow (decl, seen);
      return;
    }

  auto_diagnostic_group d;
  error_at (DECL_SOURCE_LOCATION (decl),
	    parm_p
	    ? G_("contract postcondition result name shadows a function "
		 "parameter")
	    : G_("contract postcondition result name shadows a lambda "
		 "capture"));
  inform (DECL_SOURCE_LOCATION (seen),
	  parm_p ? G_("parameter declared here") : G_("capture declared here"));
}

tree
make_postcondition_variable (cp_expr id, tree type)
{
  if (id == error_mark_node)
    return id;
  gcc_checking_assert (scope_chain && scope_chain->bindings
		       && scope_chain->bindings->kind == sk_contract);

  tree decl = build_lang_decl (PARM_DECL, id, type);
  DECL_ARTIFICIAL (decl) = true;
  DECL_SOURCE_LOCATION (decl) = id.get_location ();
  check_result_name_conflict (decl);
  return pushdecl (decl);
}

/* As above, except that the type is unknown.  */

tree
make_postcondition_variable (cp_expr id)
{
  return make_postcondition_variable (id, make_auto ());
}

/* While rebuild_postconditions substitutes a predicate parsed with its
   result's placeholder as a template parameter, the template arguments it
   substitutes (deduced_result_template_args), and otherwise NULL_TREE:
   tsubst_lambda_expr then gives each lambda it instantiates its pattern's
   mangling discriminators.  */

GTY(()) tree deduced_result_rebuild_args;

/* True if the template parameters are those
   cp_parser_begin_deduced_result_predicate gives the predicate of a
   postcondition whose result's type is a placeholder, outside any other
   template: one list, whose only parameter is that placeholder.  */

bool
deduced_result_template_parms_p ()
{
  if (!current_template_parms || TMPL_PARMS_DEPTH (current_template_parms) != 1)
    return false;
  tree parms = INNERMOST_TEMPLATE_PARMS (current_template_parms);
  if (TREE_VEC_LENGTH (parms) != 1)
    return false;
  tree parm = TREE_VEC_ELT (parms, 0);
  return (parm != error_mark_node
	  && TREE_CODE (TREE_VALUE (parm)) == TYPE_DECL
	  && is_auto (TREE_TYPE (TREE_VALUE (parm))));
}

/* The template arguments for the predicate of a postcondition whose result
   name RESULT was parsed with its placeholder type as a template parameter
   (cp_parser_begin_deduced_result_predicate), given the function's deduced
   return type TYPE: the placeholder's argument is TYPE with the declarators
   and qualifiers the result's declared type wraps around the placeholder
   taken off.  For decltype(auto) that is TYPE itself.  */

static tree
deduced_result_template_args (tree result, tree type)
{
  tree pattern = TREE_TYPE (result);
  while (INDIRECT_TYPE_P (pattern) && TREE_CODE (type) == TREE_CODE (pattern))
    {
      pattern = TREE_TYPE (pattern);
      type = TREE_TYPE (type);
    }
  if (TREE_CODE (pattern) == TEMPLATE_TYPE_PARM)
    type = cp_build_qualified_type (type, (cp_type_quals (type)
					   & ~cp_type_quals (pattern)));
  tree args = make_tree_vec (1);
  TREE_VEC_ELT (args, 0) = type;
  return args;
}

/* Check that the TYPE is valid for a named postcondition variable on
   function decl FNDECL. Emit a diagnostic if it is not.  Returns TRUE if
   the result is OK and false otherwise.  */

bool
check_postcondition_result (tree fndecl, tree type, location_t loc)
{
  /* Do not be confused by targetm.cxx.cdtor_return_this ();
     conceptually, cdtors have no return value.  */
  if (VOID_TYPE_P (type)
      || DECL_CONSTRUCTOR_P (fndecl)
      || DECL_DESTRUCTOR_P (fndecl))
    {
      error_at (loc,
		DECL_CONSTRUCTOR_P (fndecl)
		? G_("constructor does not return a value to test")
		: DECL_DESTRUCTOR_P (fndecl)
		? G_("destructor does not return a value to test")
		: G_("function does not return a value to test"));
      return false;
    }

  return true;
}

/* Callback for contract_condition_uses_pack_p.  */

static tree
find_pack_use_r (tree *tp, int *walk_subtrees, void *)
{
  tree t = *tp;

  if (PACK_EXPANSION_P (t)
      || TREE_CODE (t) == NONTYPE_ARGUMENT_PACK
      || TREE_CODE (t) == TYPE_ARGUMENT_PACK
      || (DECL_P (t) && DECL_PACK_P (t))
      || (TREE_CODE (t) == TEMPLATE_TYPE_PARM
	  && TEMPLATE_TYPE_PARAMETER_PACK (t)))
    {
      *walk_subtrees = 0;
      return t;
    }

  /* A declaration's type is not walked by cp_walk_tree, but a reference to
     a pack parameter carries the pack-ness there.  */
  if (DECL_P (t) && TREE_TYPE (t) && PACK_EXPANSION_P (TREE_TYPE (t)))
    {
      *walk_subtrees = 0;
      return t;
    }

  return NULL_TREE;
}

/* True if CONDITION mentions a parameter pack in any form.  Distinct from
   uses_parameter_packs, which reports only packs that are still
   *unexpanded*: a fold-expression expands its pack, so that predicate says
   "no packs" for exactly the conditions that matter here.  */

static bool
contract_condition_uses_pack_p (tree condition)
{
  return cp_walk_tree_without_duplicates (&condition, find_pack_use_r, NULL)
	 != NULL_TREE;
}

/* Instantiate each postcondition with the return type to finalize the
   contract specifiers on a function decl FNDECL.  */

void
rebuild_postconditions (tree fndecl)
{
  if (!fndecl || fndecl == error_mark_node || processing_template_decl)
    return;

  tree type = TREE_TYPE (TREE_TYPE (fndecl));

  /* If the return type is undeduced, defer until later.  */
  if (type_uses_auto (type))
    return;

  tree contract_spec = get_fn_contract_specifiers (fndecl);
  if (!contract_spec)
    return;

  for (tree contract : tree_vec_range (contract_spec))
    {
      if (TREE_CODE (contract) != POSTCONDITION_STMT)
	continue;
      tree condition = CONTRACT_CONDITION (contract);
      if (!condition || condition == error_mark_node)
	continue;

      /* If any conditions are deferred, they're all deferred.  Note that
	 we don't have to instantiate postconditions in that case because
	 the type is available through the declaration.  */
      if (TREE_CODE (condition) == DEFERRED_PARSE)
	return;

      tree oldvar = POSTCONDITION_IDENTIFIER (contract);
      if (!oldvar)
	continue;

      gcc_checking_assert (!DECL_CONTEXT (oldvar)
			   || DECL_CONTEXT (oldvar) == fndecl);
      DECL_CONTEXT (oldvar) = fndecl;

      /* Check the postcondition variable.  */
      location_t loc = DECL_SOURCE_LOCATION (oldvar);
      if (!check_postcondition_result (fndecl, type, loc))
	{
	  invalidate_contract (contract);
	  continue;
	}

      /* A concrete late-parsed result variable still needs validation, but
	 not rebuilding.  Rebuild only one whose type was undeduced.  */
      if (!type_uses_auto (TREE_TYPE (oldvar)))
	continue;

      /* A condition mentioning a parameter pack cannot go through the
	 substitution below.  It is deliberately handed the empty argument
	 vector, relying only on the local identity mappings installed here
	 -- but TMPL_ARGS_DEPTH reports depth 1 for a zero-length TREE_VEC
	 (only NULL_TREE gives 0), so tsubst_pack_expansion believes there
	 is an argument level to read and indexes out of the empty vector.

	 Nothing needs doing here in any case: tsubst_contract rebuilds the
	 result variable against the real return type and substitutes the
	 condition with real arguments at instantiation.  A pack can only
	 appear inside a template, so that path always runs.  */
      if (contract_condition_uses_pack_p (condition))
	continue;

      /* "Instantiate" the result variable using the known type.  */
      tree newvar = copy_node (oldvar);
      TREE_TYPE (newvar) = type;

      /* A predicate parsed with the result's placeholder as a template
	 parameter of its own (cp_parser_begin_deduced_result_predicate) is
	 substituted with the placeholder's deduced type, which instantiates
	 the lambdas in it as instantiating a function template would.  Any
	 other is handed the empty argument vector and relies only on the
	 local identity mappings below.  */
      bool templated = POSTCONDITION_RESULT_TEMPLATED_P (oldvar);
      tree args = (templated ? deduced_result_template_args (oldvar, type)
		   : make_tree_vec (0));
      auto rebuilding = make_temp_override (deduced_result_rebuild_args,
					    templated ? args : NULL_TREE);

      /* Make parameters and result available for substitution.  */
      local_specialization_stack stack (lss_copy);
      for (tree t = DECL_ARGUMENTS (fndecl); t != NULL_TREE; t = TREE_CHAIN (t))
	register_local_identity (t);
      register_local_specialization (newvar, oldvar);

      /* Register captures as identity mappings so tsubst_expr handles
	 capture references correctly (especially pack captures, which
	 remain unexpanded during this substitution).  */
      tree caps = POSTCONDITION_CAPTURES (contract);
      if (caps && TREE_CODE (TREE_VALUE (caps)) == VAR_DECL)
	for (tree cap = caps; cap; cap = TREE_CHAIN (cap))
	  register_local_identity (TREE_VALUE (cap));

      begin_scope (sk_contract, fndecl);
      bool old_pc = processing_postcondition_predicate;
      processing_postcondition_predicate = true;

      /* A local entity declared in the predicate (in a GNU statement
	 expression) is numbered among the specifier's and mangled in its
	 scope, as a closure there is (determine_local_discriminator).  */
      contract_lambda_scope_sentinel
	cls (contract_lambda_scope (fndecl),
	     contract_specifier_position (contract_spec, contract));
      condition = tsubst_expr (condition, args,
			       tf_warning_or_error, fndecl);

      /* Update the contract condition and result.  */
      POSTCONDITION_IDENTIFIER (contract) = newvar;
      CONTRACT_CONDITION (contract) = finish_contract_condition (condition);
      /* [dcl.contract.func]/7 was already applied to this predicate when it
	 was late-parsed (update_late_contract); re-substituting the result
	 variable does not change which parameters it odr-uses.  */
      processing_postcondition_predicate = old_pc;
      gcc_checking_assert (scope_chain && scope_chain->bindings
			   && scope_chain->bindings->kind == sk_contract);
      pop_bindings_and_leave_scope ();
    }
}

/* Make a string of the contract condition, if it is available.  */

static tree
build_comment (cp_expr condition, char *str)
{
  /* -fcontract-comment-from-expression: use the pretty-printed form even
     when the source text is available.  */
  if (str && flag_contract_comment_from_expression)
    {
      free (str);
      str = NULL;
    }
  if (!str)
    {
      const char *str = expr_to_string (condition);
      return build_string_literal (strlen (str) + 1, str);
    }

  tree t = build_string_literal (strlen (str) + 1, str);
  free (str);
  return t;
}

/* Build a contract statement.  */

tree
grok_contract (tree contract_spec, tree mode, tree result, cp_expr condition,
	       location_t loc)
{
  if (condition == error_mark_node)
    {
      free (comment);
      return error_mark_node;
    }

  tree_code code;
  contract_assertion_kind kind = CAK_INVALID;
  if (IDENTIFIER_KEYWORD_P (contract_spec)
      && C_RID_CODE (contract_spec) == RID_CONTASSERT)
    {
      code = ASSERTION_STMT;
      kind = CAK_ASSERT;
    }
  else if (id_equal (contract_spec, "pre"))
    {
      code = PRECONDITION_STMT;
      kind = CAK_PRE;
    }
  else if (id_equal (contract_spec,"post"))
    {
      code = POSTCONDITION_STMT;
      kind = CAK_POST;
    }
  else
    gcc_unreachable ();

  /* Build the contract. The condition is added later.  In the case that
     the contract is deferred, result an plain identifier, not a result
     variable.  */
  tree contract;
  if (code != POSTCONDITION_STMT)
    contract = build5_loc (loc, code, void_type_node, mode,
			   NULL_TREE, NULL_TREE, NULL_TREE, NULL_TREE);
  else
    {
      contract = build_nt (code, mode, NULL_TREE, NULL_TREE,
			   NULL_TREE, NULL_TREE, result);
      TREE_TYPE (contract) = void_type_node;
      SET_EXPR_LOCATION (contract, loc);
    }

  /* Determine the assertion kind.  */
  CONTRACT_ASSERTION_KIND (contract) = build_int_cst (uint16_type_node, kind);

  /* Determine the evaluation semantic.  This is now an override, so that if
     not set we will get the default (currently enforce).  */
  CONTRACT_EVALUATION_SEMANTIC (contract)
    = build_int_cst (uint16_type_node, (uint16_t)
		     flag_contract_evaluation_semantic);

  /* If the contract is deferred, don't do anything with the condition.  */
  if (TREE_CODE (condition) == DEFERRED_PARSE)
    {
      free (comment);
      CONTRACT_CONDITION (contract) = condition;
      return contract;
    }

  /* Generate the comment from the original condition.  */
  CONTRACT_COMMENT (contract) = build_comment (condition, comment);

  /* The condition is converted to bool.  */
  condition = finish_contract_condition (condition);

  if (condition == error_mark_node)
    return error_mark_node;

  CONTRACT_CONDITION (contract) = condition;

  return contract;
}

/* Make CONTRACT a terminating contract assertion (P4451): every evaluation
   of it uses a terminating semantic, enforce or quick_enforce.  No label
   object is involved, so the violation record is that of an unlabelled
   assertion.  */

void
mark_contract_terminating (tree contract)
{
  CONTRACT_TERMINATING_P (contract) = true;

  /* A semantic already chosen for the contract when it was built that is
     not a terminating one -- ignore or observe -- becomes enforce.  This is
     what P4451 needs on P2900 alone, where the semantic is chosen then;
     with P3595 nothing is chosen yet at this point, and the allowed set
     above supersedes it.  */
  tree s = CONTRACT_EVALUATION_SEMANTIC (contract);
  if (s && TREE_CODE (s) == INTEGER_CST
      && (tree_to_uhwi (s) == CES_IGNORE || tree_to_uhwi (s) == CES_OBSERVE))
    CONTRACT_EVALUATION_SEMANTIC (contract)
      = build_int_cst (uint16_type_node, CES_ENFORCE);
}

/* P4451 [basic.contract.control]: check the assertion-control-specifier
   `< id-expression >' of a terminating contract assertion at LOC.  ID is
   the id-expression's unqualified-id, or NULL_TREE if the specifier is not
   an id-expression; SCOPE is its nested-name-specifier's scope, or
   NULL_TREE; DECL is what name lookup for it found, or error_mark_node;
   AMBIGUOUS lists the candidates of an ambiguous lookup.  The id-expression
   shall not be type- or value-dependent, and lookup shall find the standard
   library declaration of std::contracts::controls::enforced -- the
   declaration qualified lookup finds from std (under P4451 alone,
   <contracts> declares it in an inline namespace), never a hard-coded
   namespace.  Called where the predicate is parsed, so that a member
   function's class is complete and a function's parameters are in scope.
   One error per ill-formed specifier, with a note saying why.  Returns false
   if it diagnosed.  */

bool
check_terminating_specifier (location_t loc, tree id, tree scope, tree decl,
			     tree ambiguous)
{
  tree enforced = get_identifier ("enforced");
  tree entity = error_mark_node;
  tree ns = lookup_qualified_name (std_node, get_identifier ("contracts"));
  if (TREE_CODE (ns) == NAMESPACE_DECL)
    ns = lookup_qualified_name (ns, get_identifier ("controls"));
  if (TREE_CODE (ns) == NAMESPACE_DECL)
    entity = strip_using_decl (lookup_qualified_name (ns, enforced));
  if (!VAR_P (entity))
    entity = NULL_TREE;

  if (decl && decl != error_mark_node)
    {
      decl = strip_using_decl (decl);
      if (decl == entity)
	return true;
    }

  auto_diagnostic_group d;
  error_at (loc, "assertion-control-specifier must name "
	    "%<std::contracts::controls::enforced%>");
  if (!entity)
    inform (loc, "no declaration of %<std::contracts::controls::enforced%> "
	    "precedes it; %<<contracts>%> declares it");
  else if (!id)
    inform (loc, "the assertion-control-specifier is not an id-expression "
	    "that names a declaration");
  else if ((decl && TREE_CODE (decl) == SCOPE_REF)
	   || (scope && TYPE_P (scope) && dependent_type_p (scope)))
    inform (loc, "the id-expression is dependent");
  else if (ambiguous)
    {
      inform (loc, "lookup of %qE is ambiguous", id);
      print_candidates (loc, ambiguous);
    }
  else if (!decl || decl == error_mark_node)
    {
      if (!scope)
	inform (loc, "unqualified lookup of %qE finds no declaration", id);
      else if (TYPE_P (scope))
	inform (loc, "lookup of %qE in %qT finds no declaration", id, scope);
      else
	inform (loc, "lookup of %qE in %qD finds no declaration", id, scope);
    }
  else
    {
      tree found = decl;
      if (BASELINK_P (found))
	found = BASELINK_FUNCTIONS (found);
      if (TREE_CODE (found) == OVERLOAD)
	found = OVL_FIRST (found);
      if (DECL_P (found))
	inform (DECL_SOURCE_LOCATION (found), "lookup of %qE finds %q#D",
		id, found);
      else
	inform (loc, "%qE names another entity", id);
    }
  return false;
}

/* Update condition of a late-parsed contract and postcondition variable,
   if any.  */

void
update_late_contract (tree contract, tree fndecl, tree result,
		      cp_expr condition, char *comment)
{
  if (TREE_CODE (contract) == POSTCONDITION_STMT)
    POSTCONDITION_IDENTIFIER (contract) = result;

  /* Generate the comment from the original condition.  */
  CONTRACT_COMMENT (contract) = build_comment (condition, comment);

  /* The condition is converted to bool.  */
  condition = finish_contract_condition (condition);
  CONTRACT_CONDITION (contract) = condition;

  if (condition != error_mark_node)
    check_result_name_unused (result);

  /* The predicate is complete, so [dcl.contract.func]/7 can be applied to it.
     This is the one place every late-parsed function contract passes through,
     which is what makes it the right hook: a postcondition with no
     result-name-introducer never reaches the result-variable rebuild.  */
  if (POSTCONDITION_P (contract))
    {
      bool diagnosed;
      check_postcondition_param_odr_uses (condition, fndecl,
					  EXPR_LOCATION (contract), &diagnosed);
      if (diagnosed)
	CONTRACT_CONDITION (contract) = error_mark_node;
    }
}

/* Returns the precondition function for FNDECL, or null if not set.  */

tree
get_precondition_function (tree fndecl)
{
  gcc_checking_assert (fndecl);
  tree *result = hash_map_safe_get (decl_pre_fn, fndecl);
  return result ? *result : NULL_TREE;
}

/* Returns the postcondition function for FNDECL, or null if not set.  */

tree
get_postcondition_function (tree fndecl)
{
  gcc_checking_assert (fndecl);
  tree *result = hash_map_safe_get (decl_post_fn, fndecl);
  return result ? *result : NULL_TREE;
}

/* Set the PRE and POST functions for FNDECL.  Note that PRE and POST can
   be null in this case.  If so the functions are not recorded.  Used by the
   modules code.  */

void
set_contract_functions (tree fndecl, tree pre, tree post)
{
  if (pre)
    set_precondition_function (fndecl, pre);

  if (post)
    set_postcondition_function (fndecl, post);
}


/* We're compiling the pre/postcondition function CONDFN; remap any FN
   contracts that match CODE and emit them.  */

static void
remap_and_emit_conditions (tree fn, tree condfn, tree_code code)
{
  gcc_assert (code == PRECONDITION_STMT || code == POSTCONDITION_STMT);
  tree contract_spec = get_fn_contract_specifiers (fn);
  if (!contract_spec)
    return;

  for (tree contract : tree_vec_range (contract_spec))
    if (TREE_CODE (contract) == code)
      {
	contract = copy_node (contract);
	if (CONTRACT_CONDITION (contract) != error_mark_node)
	  {
	    remap_contract (fn, condfn, contract, /*duplicate_p=*/false);
	    remap_dummy_this (condfn, &CONTRACT_CONDITION (contract));
	    /* No call to remap_retval, the postcondition identifier is handled
	       in remap_contract; in an outlined condition the return value is
	       a parameter rather than in DECL_RESULT.  But remap_dummy_this
	       works normally, 'this' is still the start of DECL_ARGUMENTS.  */
	  }
	emit_contract_statement (contract);
      }
}

/* Finish up the pre & post function definitions for a guarded FNDECL,
   and compile those functions all the way to assembler language output.  */

void
finish_function_outlined_contracts (tree fndecl)
{
  /* If the guarded func is either already decided to be ill-formed or is
     not yet complete return early.  */
  if (error_operand_p (fndecl)
      || !DECL_INITIAL (fndecl)
      || DECL_INITIAL (fndecl) == error_mark_node)
    return;

  /* If there are no contracts here, or we're building them in-line then we
     do not need to build the outlined functions.  */
  if (!handle_contracts_p (fndecl)
      || !flag_contract_checks_outlined)
    return;

  /* If this is not a client side check and definition side checks are
     disabled, do nothing.  */
  if (!flag_contracts_definition_check
      && !DECL_CONTRACT_WRAPPER (fndecl))
    return;

  /* If either the pre or post functions are bad, don't bother emitting
     any contracts.  The program is already ill-formed.  */
  tree pre = DECL_PRE_FN (fndecl);
  tree post = DECL_POST_FN (fndecl);
  if (pre == error_mark_node || post == error_mark_node)
    return;

  /* We are generating code, deferred parses should be complete.  */
  tree contract_spec = get_fn_contract_specifiers (fndecl);
  gcc_checking_assert (!contract_any_deferred_p (contract_spec));

  int flags = SF_DEFAULT | SF_PRE_PARSED;

  if (pre && !DECL_INITIAL (pre))
    {
      DECL_PENDING_INLINE_P (pre) = false;
      start_preparsed_function (pre, DECL_ATTRIBUTES (pre), flags);
      remap_and_emit_conditions (fndecl, pre, PRECONDITION_STMT);
      finish_return_stmt (NULL_TREE);
      pre = finish_function (false);
      expand_or_defer_fn (pre);
    }

  if (post && !DECL_INITIAL (post))
    {
      DECL_PENDING_INLINE_P (post) = false;
      start_preparsed_function (post, DECL_ATTRIBUTES (post), flags);
      remap_and_emit_conditions (fndecl, post, POSTCONDITION_STMT);
      gcc_checking_assert (VOID_TYPE_P (TREE_TYPE (TREE_TYPE (post))));
      finish_return_stmt (NULL_TREE);
      post = finish_function (false);
      expand_or_defer_fn (post);
    }
}

/* ===== Code generation ===== */

/* Insert a BUILT_IN_OBSERVABLE_CHECKPOINT epoch marker.  */

static void
emit_builtin_observable_checkpoint ()
{
  tree fn = builtin_decl_explicit (BUILT_IN_OBSERVABLE_CHKPT);
  releasing_vec vec;
  fn = finish_call_expr (fn, &vec, false, false, tf_warning_or_error);
  finish_expr_stmt (fn);
}

/* P2900 quick_enforce: terminate the program via __builtin_trap () -- no
   handler is invoked.  The trap is emitted inline: it is noreturn and cold,
   so the code after a failed check relies on its predicate and the failure
   path costs no call.  That another translation unit may evaluate the same
   assertion differently is handled by marking the function as a refinable
   body (cp_genericize_r), not by hiding the trap.  */

static tree
build_quick_enforce_reaction (location_t loc)
{
  return build_call_expr_loc (loc, builtin_decl_explicit (BUILT_IN_TRAP), 0);
}

/* Lookup a name in std::contracts, or inject it.  */

static tree
lookup_std_contracts_type (tree name_id)
{
  tree id_ns = get_identifier ("contracts");
  tree ns = lookup_qualified_name (std_node, id_ns);

  tree res_type = error_mark_node;
  if (TREE_CODE (ns) == NAMESPACE_DECL)
    res_type = lookup_qualified_name
      (ns, name_id, LOOK_want::TYPE | LOOK_want::HIDDEN_FRIEND);

  if (TREE_CODE (res_type) == TYPE_DECL)
    res_type = TREE_TYPE (res_type);
  else
    {
      push_nested_namespace (std_node);
      push_namespace (id_ns, /*inline*/false);
      res_type = make_class_type (RECORD_TYPE);
      create_implicit_typedef (name_id, res_type);
      DECL_SOURCE_LOCATION (TYPE_NAME (res_type)) = BUILTINS_LOCATION;
      DECL_CONTEXT (TYPE_NAME (res_type)) = current_namespace;
      TREE_PUBLIC (TYPE_NAME (res_type)) = true;
      pushdecl_namespace_level (TYPE_NAME (res_type), /*hidden*/true);
      pop_namespace ();
      pop_nested_namespace (std_node);
    }
  return res_type;
}


/* True if FNTYPE has the parameter-type-list of the replaceable
   contract-violation handler, (const std::contracts::contract_violation &)
   ([basic.contract.handler]).  Only a declaration with that list declares
   the replaceable function; a function of the same name with another list
   is a different function, and the name is not reserved (DECISIONS.md
   E239).  Looks std::contracts::contract_violation up without declaring
   it: where it is not declared, nothing can have that list.  */

static bool
replaceable_violation_handler_parms_p (tree fntype)
{
  tree parms = TYPE_ARG_TYPES (fntype);
  if (!parms || parms == void_list_node
      || TREE_CHAIN (parms) != void_list_node)
    return false;
  tree parmtype = TREE_VALUE (parms);
  if (!TYPE_REF_P (parmtype) || TYPE_REF_IS_RVALUE (parmtype))
    return false;
  /* Exactly const: a const volatile reference is another list.  */
  tree reftype = TREE_TYPE (parmtype);
  if (cp_type_quals (reftype) != TYPE_QUAL_CONST)
    return false;
  tree ns = lookup_qualified_name (std_node, get_identifier ("contracts"));
  if (TREE_CODE (ns) != NAMESPACE_DECL)
    return false;
  tree viol = lookup_qualified_name (ns, get_identifier ("contract_violation"),
				     LOOK_want::TYPE
				     | LOOK_want::HIDDEN_FRIEND);
  if (TREE_CODE (viol) != TYPE_DECL)
    return false;
  return same_type_ignoring_top_level_qualifiers_p (reftype,
						    TREE_TYPE (viol));
}

/* Validate a declaration of ::handle_contract_violation per
   [basic.contract.handler] and [dcl.fct.def.replace].  Called from
   grokfndecl when a function with this name is declared at global scope.
   Only a declaration with the replaceable handler's parameter-type-list is
   checked; it may be noexcept or not ([basic.contract.handler]).  */

void
check_handle_contract_violation (tree fndecl)
{
  tree fntype = TREE_TYPE (fndecl);
  if (!replaceable_violation_handler_parms_p (fntype))
    return;

  location_t loc = DECL_SOURCE_LOCATION (fndecl);

  if (DECL_DECLARED_INLINE_P (fndecl))
    error_at (loc, "%<::handle_contract_violation%> must not be"
	      " declared %<inline%>");

  if (module_attach_p ())
    error_at (loc, "%<::handle_contract_violation%> must be attached"
	      " to the global module");

  if (DECL_LANGUAGE (fndecl) != lang_cplusplus)
    error_at (loc, "%<::handle_contract_violation%> must have"
	      " C++ language linkage");

  if (!same_type_p (TREE_TYPE (fntype), void_type_node))
    error_at (loc, "%<::handle_contract_violation%> must return %<void%>");
}

/* Emit a C-linkage alias __handle_contract_violation for the user's
   ::handle_contract_violation, if defined in this TU.  A deleted definition
   is rejected here instead: [dcl.fct.def.replace] lists what a replacement
   function shall not be, and a deleted one replaces nothing (compare
   "::main cannot be deleted").  */

static void
build_contract_handler_call (tree violation)
{
  tree fnname = get_identifier ("handle_contract_violation");
  tree l = lookup_qualified_name (global_namespace, fnname,
				  LOOK_want::HIDDEN_FRIEND);
  tree fndecl = NULL_TREE;
  for (tree f: lkp_range (l))
    if (TREE_CODE (f) != FUNCTION_DECL
	|| !replaceable_violation_handler_parms_p (TREE_TYPE (f)))
      /* Another function of the same name (E239).  */
      continue;
    else if (DECL_DELETED_FN (f))
      {
	error_at (DECL_SOURCE_LOCATION (f),
		  "%<::handle_contract_violation%> cannot be deleted");
	return;
      }
    else if (DECL_INITIAL (f) != NULL_TREE)
      {
	fndecl = f;
	break;
      }

  if (!fndecl || !TARGET_SUPPORTS_ALIASES)
    return;

  tree alias_id = get_identifier ("__handle_contract_violation");
  tree alias_decl = build_lang_decl (FUNCTION_DECL, alias_id,
				     TREE_TYPE (fndecl));
  DECL_SOURCE_LOCATION (alias_decl) = DECL_SOURCE_LOCATION (fndecl);
  TREE_PUBLIC (alias_decl) = true;
  DECL_EXTERNAL (alias_decl) = false;
  SET_DECL_LANGUAGE (alias_decl, lang_c);
  SET_DECL_ASSEMBLER_NAME (alias_decl, alias_id);

  cgraph_node::create_same_body_alias (alias_decl, fndecl);
}

static void emit_pending_weak_selectors ();

/* Emit any TU-level contract infrastructure (descriptor tables, etc.).
   Called at end of translation unit from cp_write_global_declarations.  */

void
maybe_emit_violation_handler_wrappers ()
{
  emit_pending_weak_selectors ();
  maybe_emit_hcv_alias ();
}

/* Early initialisation of types and functions we will use.  */
void
init_contracts ()
{
  init_terminate_fn ();
  init_builtin_contract_violation_type ();
}

static GTY(()) tree contracts_source_location_impl_type;

/* Build a layout-compatible internal version of source location __impl
   type.  */

static tree
get_contracts_source_location_impl_type (tree context = NULL_TREE)
{
  if (contracts_source_location_impl_type)
     return contracts_source_location_impl_type;

  /* First see if we have a declaration that we can use.  */
  tree contracts_source_location_type
    = lookup_std_type (get_identifier ("source_location"));

  if (contracts_source_location_type
      && contracts_source_location_type != error_mark_node
      && TYPE_FIELDS (contracts_source_location_type))
    {
      contracts_source_location_impl_type = get_source_location_impl_type ();
      return contracts_source_location_impl_type;
    }

  /* We do not, so build the __impl layout equivalent type, which must
     match <source_location>:
     struct __impl
      {
	  const char* _M_file_name;
	  const char* _M_function_name;
	  unsigned _M_line;
	  unsigned _M_column;
      }; */
  const tree types[] = { const_string_type_node,
			const_string_type_node,
			uint_least32_type_node,
			uint_least32_type_node };

 const char *names[] = { "_M_file_name",
			 "_M_function_name",
			 "_M_line",
			 "_M_column",
			};
  tree fields = NULL_TREE;
  unsigned n = 0;
  for (tree type : types)
  {
    /* finish_builtin_struct wants fields chained in reverse.  */
    tree next = build_decl (BUILTINS_LOCATION, FIELD_DECL,
			    get_identifier (names[n++]), type);
    DECL_CHAIN (next) = fields;
    fields = next;
  }

  iloc_sentinel ils (input_location);
  input_location = BUILTINS_LOCATION;
  contracts_source_location_impl_type = cxx_make_type (RECORD_TYPE);
  finish_builtin_struct (contracts_source_location_impl_type,
			 "__impl", fields, NULL_TREE);
  DECL_CONTEXT (TYPE_NAME (contracts_source_location_impl_type)) = context;
  DECL_ARTIFICIAL (TYPE_NAME (contracts_source_location_impl_type)) = true;
  TYPE_ARTIFICIAL (contracts_source_location_impl_type) = true;
  contracts_source_location_impl_type
    = cp_build_qualified_type (contracts_source_location_impl_type,
			       TYPE_QUAL_CONST);

  return contracts_source_location_impl_type;
}

static tree
get_src_loc_impl_ptr (location_t loc)
{
  if (!contracts_source_location_impl_type)
    get_contracts_source_location_impl_type ();

  tree fndecl = current_function_decl;
  /* We might be an outlined function.  */
  if (DECL_IS_PRE_FN_P (fndecl) || DECL_IS_POST_FN_P (fndecl))
    fndecl = get_orig_for_outlined (fndecl);
  /* We might be a wrapper.  */
  if (DECL_IS_WRAPPER_FN_P (fndecl))
    fndecl = get_orig_func_for_wrapper (fndecl);

  gcc_checking_assert (fndecl);
  tree impl__
    = build_source_location_impl (loc, fndecl,
				  contracts_source_location_impl_type);
  tree p = build_pointer_type (contracts_source_location_impl_type);
  return build_fold_addr_expr_with_type_loc (loc, impl__, p);
}

/* Build a contract_violation layout compatible object. */

/* Constructor.  At present, this should always be constant. */

static tree
build_contract_violation_ctor (tree contract)
{
  bool can_be_const = true;
  uint16_t version = 1;
  /* Default CDM_PREDICATE_FALSE. */
  uint16_t detection_mode = CDM_PREDICATE_FALSE;

  tree assertion_kind = CONTRACT_ASSERTION_KIND (contract);
  if (!assertion_kind || really_constant_p (assertion_kind))
    {
      contract_assertion_kind kind = get_contract_assertion_kind (contract);
      assertion_kind = build_int_cst (uint16_type_node, kind);
    }
  else
    can_be_const = false;

  tree eval_semantic = CONTRACT_EVALUATION_SEMANTIC (contract);
  gcc_checking_assert (eval_semantic);
  if (!really_constant_p (eval_semantic))
    can_be_const = false;

  tree comment = CONTRACT_COMMENT (contract);
  if (comment && !really_constant_p (comment))
    can_be_const = false;

  tree std_src_loc_impl_ptr = CONTRACT_STD_SOURCE_LOC (contract);
  if (std_src_loc_impl_ptr)
    {
      std_src_loc_impl_ptr = convert_from_reference (std_src_loc_impl_ptr);
      if (!really_constant_p (std_src_loc_impl_ptr))
	can_be_const = false;
    }
  else
    std_src_loc_impl_ptr = get_src_loc_impl_ptr (EXPR_LOCATION (contract));

  /* Must match the type layout in builtin_contract_violation_type.  */
  tree f0 = next_aggregate_field (TYPE_FIELDS (builtin_contract_violation_type));
  tree f1 = next_aggregate_field (DECL_CHAIN (f0));
  tree f2 = next_aggregate_field (DECL_CHAIN (f1));
  tree f3 = next_aggregate_field (DECL_CHAIN (f2));
  tree f4 = next_aggregate_field (DECL_CHAIN (f3));
  tree f5 = next_aggregate_field (DECL_CHAIN (f4));
  tree f6 = next_aggregate_field (DECL_CHAIN (f5));
  tree ctor = build_constructor_va
    (builtin_contract_violation_type, 7,
     f0, build_int_cst (uint16_type_node, version),
     f1, assertion_kind,
     f2, eval_semantic,
     f3, build_int_cst (uint16_type_node, detection_mode),
     f4, comment,
     f5, std_src_loc_impl_ptr,
     f6, build_zero_cst (nullptr_type_node)); // __vendor_ext

  TREE_READONLY (ctor) = true;
  if (can_be_const)
    TREE_CONSTANT (ctor) = true;

  return ctor;
}

/* Build a named TU-local constant of TYPE.  */

static tree
contracts_tu_local_named_var (location_t loc, const char *name, tree type)
{
  tree var_ = build_decl (loc, VAR_DECL, NULL, type);
  DECL_NAME (var_) = generate_internal_label (name);
  TREE_PUBLIC (var_) = false;
  DECL_EXTERNAL (var_) = false;
  TREE_STATIC (var_) = true;
  /* Compiler-generated.  */
  DECL_ARTIFICIAL (var_) = true;
  TREE_CONSTANT (var_) = true;
  layout_decl (var_, 0);
  return var_;
}

/* Create a read-only violation object.  */

static tree
build_contract_violation_constant (tree ctor, tree contract)
{
  tree viol_ = contracts_tu_local_named_var
    (EXPR_LOCATION (contract), "Lcontract_violation",
     builtin_contract_violation_type);

  TREE_CONSTANT (viol_) = true;
  DECL_INITIAL (viol_) = ctor;
  varpool_node::finalize_decl (viol_);

  return viol_;
}

/* Helper to replace references to dummy this parameters with references to
   the first argument of the FUNCTION_DECL DATA.  */

static tree
remap_dummy_this_1 (tree *tp, int *, void *data)
{
  if (!is_this_parameter (*tp))
    return NULL_TREE;

  /* is_this_parameter is true for a lambda's captured-'this' proxy as well
     as for a real 'this' PARM_DECL: the proxy is a VAR_DECL named 'this'
     whose DECL_VALUE_EXPR is already '__closure->__this'.  Rewriting that to
     DECL_ARGUMENTS -- which in a lambda's operator() is __closure, not an
     object of the enclosing class -- made a predicate read the closure as if
     it were that class.  The proxy needs no remapping; only the dummy 'this'
     of a contract parsed on a declaration does.  */
  if (TREE_CODE (*tp) != PARM_DECL)
    return NULL_TREE;

  tree fn = (tree)data;
  *tp = DECL_ARGUMENTS (fn);
  return NULL_TREE;
}

/* Replace all references to dummy this parameters in EXPR with references to
   the first argument of the FUNCTION_DECL FNDECL.  */

static void
remap_dummy_this (tree fndecl, tree *expr)
{
  if (!DECL_IOBJ_MEMBER_FUNCTION_P (fndecl))
    return;
  cp_walk_tree (expr, remap_dummy_this_1, fndecl, NULL);
}

/* Replace uses of user's placeholder var with the actual return value.  */

struct replace_tree
{
  tree from, to;
};

static tree
remap_retval_1 (tree *here, int *do_subtree, void *d)
{
  replace_tree *data = (replace_tree *) d;

  if (*here == data->from)
    {
      *here = data->to;
      *do_subtree = 0;
    }
  else
    *do_subtree = 1;
  return NULL_TREE;
}

static void
remap_retval (tree fndecl, tree contract)
{
  tree var = POSTCONDITION_IDENTIFIER (contract);
  if (!var || var == error_mark_node)
    return;
  if (CONTRACT_CONDITION (contract) == error_mark_node)
    return;
  struct replace_tree data;
  data.from = var;
  gcc_checking_assert (DECL_RESULT (fndecl));
  /* Read the returned object through the temporary apply_postconditions set
     up, when it decided one was needed; otherwise straight off DECL_RESULT.  */
  tree *temp = postcondition_retval_temps
	       ? postcondition_retval_temps->get (fndecl) : NULL;
  data.to = temp ? *temp : DECL_RESULT (fndecl);
  cp_walk_tree (&CONTRACT_CONDITION (contract), remap_retval_1, &data, NULL);
  /* POSTCONDITION_IDENTIFIER stays: apply_postconditions hands us the
     original contract, not a copy, for a postcondition with captures, and
     the copies made from it later still read the result name.  */
}


/* === Contract violation data blocks ===

   The compiler emits __cxa_contract_data_block structs in .rodata and calls
   __cxa_contract_violation_* entry points defined in the contracts runtime
   (libcontracts, and libstdc++exp for C++).  See bits/contracts_abi.h for
   the ABI specification.  */

/* The data block variants.  Every block starts with the eight basic fields
   (descriptor, next, file, function, line, column, comment, message).  A
   "label" block adds a local handler, a "query" block a query function, and
   a "full" block both, the local handler first; each of those then ends with
   the label pointer.  Each variant has its own descriptor table, listing
   the IDs and offsets of the fields it carries.  */

enum contract_data_block_kind
{
  CDBK_BASIC,
  CDBK_LABEL,
  CDBK_QUERY,
  CDBK_FULL,
  CDBK_COUNT
};

static const struct contract_data_block_layout
{
  const char *block_type_name;
  const char *desc_type_name;
  const char *desc_var_name;
  bool local_handler;
  bool query_function;
} contract_data_block_layouts[CDBK_COUNT] = {
  { "__contract_data_block_basic", "__contract_desc_basic",
    "Lcontract_desc_basic", false, false },
  { "__contract_data_block_label", "__contract_desc_label",
    "Lcontract_desc_label", true, false },
  { "__contract_data_block_query", "__contract_desc_query",
    "Lcontract_desc_query", false, true },
  { "__contract_data_block_full", "__contract_desc_full",
    "Lcontract_desc_full", true, true },
};

/* The number of basic fields.  */
#define CONTRACT_DATA_BLOCK_BASIC_FIELDS 8

/* The data block RECORD_TYPE of each variant.  */
static GTY(()) tree contract_data_block_types[CDBK_COUNT];

/* The descriptor table static const instance of each variant (one per
   TU).  */
static GTY(()) tree contract_desc_vars[CDBK_COUNT];

/* Build a RECORD_TYPE from parallel arrays of types and names.  */

static tree
build_record_type_from_arrays (const char *struct_name,
			       const tree *types, const char **names,
			       unsigned count)
{
  tree fields = NULL_TREE;
  for (unsigned i = 0; i < count; i++)
    {
      tree next = build_decl (BUILTINS_LOCATION, FIELD_DECL,
			      get_identifier (names[i]), types[i]);
      DECL_CHAIN (next) = fields;
      fields = next;
    }

  iloc_sentinel ils (input_location);
  input_location = BUILTINS_LOCATION;
  tree type = cxx_make_type (RECORD_TYPE);
  finish_builtin_struct (type, struct_name, fields, NULL_TREE);
  DECL_ARTIFICIAL (TYPE_NAME (type)) = true;
  TYPE_ARTIFICIAL (type) = true;
  type = cp_build_qualified_type (type, TYPE_QUAL_CONST);
  return type;
}

/* Initialize the data block RECORD_TYPEs.  */

static void
init_contract_data_block_types ()
{
  if (contract_data_block_types[CDBK_BASIC])
    return;

  for (unsigned k = 0; k < CDBK_COUNT; k++)
    {
      const contract_data_block_layout &layout
	= contract_data_block_layouts[k];
      auto_vec<tree, 11> types;
      auto_vec<const char *, 11> names;
      auto add = [&] (tree type, const char *name)
	{
	  types.safe_push (type);
	  names.safe_push (name);
	};
      add (ptr_type_node, "_descriptor");
      add (ptr_type_node, "_next");
      add (const_string_type_node, "_file");
      add (const_string_type_node, "_function");
      add (unsigned_type_node, "_line");
      add (unsigned_type_node, "_column");
      add (const_string_type_node, "_comment");
      add (const_string_type_node, "_message");
      gcc_checking_assert (types.length ()
			   == CONTRACT_DATA_BLOCK_BASIC_FIELDS);
      if (layout.local_handler)
	add (ptr_type_node, "_local_handler");
      if (layout.query_function)
	add (ptr_type_node, "_query_function");
      if (layout.local_handler || layout.query_function)
	add (ptr_type_node, "_label_ptr");
      contract_data_block_types[k]
	= build_record_type_from_arrays (layout.block_type_name,
					 types.address (), names.address (),
					 types.length ());
    }
}

/* Build a descriptor table RECORD_TYPE with NUM_ENTRIES entries.  Layout:
   header (u8), num_entries (u8), fid[N] (u8 each), pad, off[N] (uintptr
   each).  */

static tree
build_descriptor_table_type (const char *name, unsigned num_entries)
{
  unsigned num_fields = 2 + num_entries + num_entries;
  auto_vec<tree> types (num_fields);
  auto_vec<const char *> names (num_fields);

  /* header and num_entries.  */
  types.safe_push (unsigned_char_type_node);
  names.safe_push ("_header");
  types.safe_push (unsigned_char_type_node);
  names.safe_push ("_num_entries");

  /* Field IDs.  */
  char fid_name[32];
  for (unsigned i = 0; i < num_entries; i++)
    {
      snprintf (fid_name, sizeof (fid_name), "_fid_%u", i);
      types.safe_push (unsigned_char_type_node);
      names.safe_push (IDENTIFIER_POINTER (get_identifier (fid_name)));
    }

  /* Offset values (uintptr_t).  GCC may add padding before these.  */
  char off_name[32];
  for (unsigned i = 0; i < num_entries; i++)
    {
      snprintf (off_name, sizeof (off_name), "_off_%u", i);
      types.safe_push (size_type_node);
      names.safe_push (IDENTIFIER_POINTER (get_identifier (off_name)));
    }

  return build_record_type_from_arrays (name, types.address (),
					names.address (), num_fields);
}

/* Append VAL to ELTS as the initializer of *FIELD, and advance *FIELD to the
   next aggregate field.  */

static void
append_field_init (vec<constructor_elt, va_gc> *&elts, tree *field, tree val)
{
  CONSTRUCTOR_APPEND_ELT (elts, *field, val);
  *field = next_aggregate_field (DECL_CHAIN (*field));
}

/* Get the Nth field of a RECORD_TYPE, walking DECL_CHAIN.  */

static tree
get_nth_field (tree record_type, unsigned n)
{
  tree f = next_aggregate_field (TYPE_FIELDS (record_type));
  for (unsigned i = 0; f && i < n; i++)
    f = next_aggregate_field (DECL_CHAIN (f));
  return f;
}

/* The field IDs the descriptor of the data block variant KIND lists, in
   FIDS, and the index of each one's field in the data block, in FIELDS.
   Return the count.  */

static unsigned
contract_data_block_entries (contract_data_block_kind kind,
			     unsigned char fids[6], unsigned fields[6])
{
  const contract_data_block_layout &layout = contract_data_block_layouts[kind];
  unsigned n = 0;
  auto add = [&] (unsigned char fid, unsigned field)
    {
      fids[n] = fid;
      fields[n] = field;
      n++;
    };
  add (CXA_FIELD_SOURCE_LOCATION, 2);	/* _file */
  add (CXA_FIELD_COMMENT, 6);		/* _comment */
  add (CXA_FIELD_MESSAGE, 7);		/* _message */
  unsigned next = CONTRACT_DATA_BLOCK_BASIC_FIELDS;
  if (layout.local_handler)
    add (CXA_FIELD_LOCAL_HANDLER, next++);
  if (layout.query_function)
    add (CXA_FIELD_QUERY_FUNCTION, next++);
  if (layout.local_handler || layout.query_function)
    add (CXA_FIELD_LABEL_PTR, next++);
  return n;
}

/* Initialize and emit descriptor table constants for this TU.
   Call once per TU, when contracts are first seen.  */

static void
init_contract_descriptor_tables ()
{
  if (contract_desc_vars[CDBK_BASIC])
    return;

  init_contract_data_block_types ();
  tree uchar = unsigned_char_type_node;

  for (unsigned k = 0; k < CDBK_COUNT; k++)
    {
      contract_data_block_kind kind = (contract_data_block_kind) k;
      const contract_data_block_layout &layout
	= contract_data_block_layouts[k];
      unsigned char fids[6];
      unsigned fields[6];
      unsigned n = contract_data_block_entries (kind, fids, fields);
      tree desc_type = build_descriptor_table_type (layout.desc_type_name, n);

      /* Fields: header, num_entries, fid[N], off[N].  */
      vec<constructor_elt, va_gc> *elts = NULL;
      tree f = next_aggregate_field (TYPE_FIELDS (desc_type));
      append_field_init (elts, &f, build_int_cst (uchar, CXA_DESC_HEADER_BYTE));
      append_field_init (elts, &f, build_int_cst (uchar, n));
      for (unsigned i = 0; i < n; i++)
	append_field_init (elts, &f, build_int_cst (uchar, fids[i]));
      for (unsigned i = 0; i < n; i++)
	append_field_init (elts, &f,
			   byte_position (get_nth_field
					    (contract_data_block_types[k],
					     fields[i])));
      tree ctor = build_constructor (desc_type, elts);
      TREE_CONSTANT (ctor) = true;
      TREE_READONLY (ctor) = true;

      tree var = contracts_tu_local_named_var (BUILTINS_LOCATION,
					       layout.desc_var_name,
					       desc_type);
      DECL_INITIAL (var) = ctor;
      varpool_node::finalize_decl (var);
      /* These descriptor tables are shared TU-local statics, finalized lazily
	 when the first contract data block in the TU is built.  That first
	 block may belong to an inline/COMDAT library function (e.g. under a
	 catch-all "kind: implicit" configuration that matches implicit
	 assertions in <contracts>' own inline code); if all such early
	 referrers are later reclaimed by symtab_remove_unreachable_nodes, the
	 descriptor would be removed too -- yet a middle-end check instrumented
	 later in pass_ubsan can still reference it, leaving a dangling
	 reference at link time.  Force the descriptors to be emitted so a late
	 referrer always resolves.  */
      varpool_node::get (var)->force_output = true;
      contract_desc_vars[k] = var;
    }
}

/* Build a data block constructor for CONTRACT.
   Returns a tree for the constructor and sets *out_type to the type used.  */

static tree
build_contract_data_block_ctor (tree contract, tree *out_type)
{
  init_contract_descriptor_tables ();

  location_t loc = EXPR_LOCATION (contract);

  /* Determine if this assertion has a label with facets needing runtime
     data.  */
  tree label = CONTRACT_LABEL (contract);
  bool has_label = (label && label != error_mark_node
		    && TREE_TYPE (label)
		    && !type_dependent_expression_p (label));
  bool has_handler = false;
  bool has_query = false;
  tree label_ptr_val = build_zero_cst (ptr_type_node);
  tree local_handler_val = build_zero_cst (ptr_type_node);
  tree query_function_val = build_zero_cst (ptr_type_node);

  if (has_label)
    {
      /* Must match the key resolve_contract_label used.  */
      tree label_type = TYPE_MAIN_VARIANT (TREE_TYPE (label));
      if (local_violation_trampoline_map && VAR_P (label))
	{
	  tree *trampoline_p = local_violation_trampoline_map->get (label_type);
	  if (trampoline_p)
	    {
	      has_handler = true;
	      label_ptr_val = build_address (label);
	      local_handler_val = build_address (*trampoline_p);
	    }
	}
      if (query_trampoline_map && VAR_P (label))
	{
	  tree *trampoline_p = query_trampoline_map->get (label_type);
	  if (trampoline_p)
	    {
	      has_query = true;
	      if (!has_handler)
		label_ptr_val = build_address (label);
	      query_function_val = build_address (*trampoline_p);
	    }
	}
    }

  /* Select the block variant.  */
  contract_data_block_kind kind
    = (has_handler ? (has_query ? CDBK_FULL : CDBK_LABEL)
       : has_query ? CDBK_QUERY : CDBK_BASIC);
  tree block_type = contract_data_block_types[kind];

  /* Get source location components.  */
  /* No function for a P3100 check in a namespace-scope or default member
     initializer: the function name is then empty.  */
  tree fndecl = current_function_decl;
  if (fndecl && (DECL_IS_PRE_FN_P (fndecl) || DECL_IS_POST_FN_P (fndecl)))
    fndecl = get_orig_for_outlined (fndecl);
  if (fndecl && DECL_IS_WRAPPER_FN_P (fndecl))
    fndecl = get_orig_func_for_wrapper (fndecl);

  /* Remapped by -fmacro-prefix-map (and -ffile-prefix-map), as the file name
     of a std::source_location is.  */
  const char *file = LOCATION_FILE (loc);
  file = file ? remap_macro_filename (file) : "";
  tree file_str = build_string_literal (file);

  const char *funcname = "";
  if (fndecl)
    funcname = cxx_printable_name (fndecl, 2);
  tree func_str = build_string_literal (funcname);

  tree line_val = build_int_cst (unsigned_type_node, LOCATION_LINE (loc));
  tree col_val = build_int_cst (unsigned_type_node, LOCATION_COLUMN (loc));

  tree comment = CONTRACT_COMMENT (contract);
  if (!comment)
    comment = build_string_literal ("");

  tree message = CONTRACT_MESSAGE (contract);
  if (message)
    message = build_string_literal (TREE_STRING_LENGTH (message),
				    TREE_STRING_POINTER (message));
  else
    message = build_zero_cst (const_string_type_node);

  /* Build the constructor.  */
  vec<constructor_elt, va_gc> *elts = NULL;
  tree f = next_aggregate_field (TYPE_FIELDS (block_type));
  append_field_init (elts, &f, build_address (contract_desc_vars[kind]));
  append_field_init (elts, &f, build_zero_cst (ptr_type_node));  /* next */
  append_field_init (elts, &f, file_str);
  append_field_init (elts, &f, func_str);
  append_field_init (elts, &f, line_val);
  append_field_init (elts, &f, col_val);
  append_field_init (elts, &f, comment);
  append_field_init (elts, &f, message);
  if (has_handler)
    append_field_init (elts, &f, local_handler_val);
  if (has_query)
    append_field_init (elts, &f, query_function_val);
  if (has_handler || has_query)
    append_field_init (elts, &f, label_ptr_val);
  gcc_checking_assert (!f);
  tree ctor = build_constructor (block_type, elts);

  TREE_READONLY (ctor) = true;
  TREE_CONSTANT (ctor) = true;

  *out_type = block_type;
  return ctor;
}

/* Create the read-only data block constant for CONTRACT and return its
   address.  */

static tree
build_contract_data_block_address (tree contract)
{
  tree block_type;
  tree ctor = build_contract_data_block_ctor (contract, &block_type);
  tree var = contracts_tu_local_named_var (EXPR_LOCATION (contract),
					  "Lcontract_data", block_type);
  DECL_INITIAL (var) = ctor;
  varpool_node::finalize_decl (var);
  return build_address (var);
}

/* Return the entry point name for the given combination.  The noexcept
   semantics have the _noexcept-suffixed entry points.  */

static tree
get_cxa_entry_point_name (contract_assertion_kind kind,
			  contract_evaluation_semantic semantic,
			  int mode)
{
  const char *kind_str;
  switch (kind)
    {
    case CAK_PRE: kind_str = "pre"; break;
    case CAK_POST: kind_str = "post"; break;
    case CAK_ASSERT: kind_str = "assert"; break;
    case CAK_POST_CAPTURE: kind_str = "post_capture"; break;
    case CAK_IMPLICIT: kind_str = "implicit"; break;
    default: gcc_unreachable ();
    }

  const char *sem_str;
  switch (semantic)
    {
    case CES_ENFORCE: sem_str = "enforce"; break;
    case CES_OBSERVE: sem_str = "observe"; break;
    case CES_NOEXCEPT_ENFORCE: sem_str = "noexcept_enforce"; break;
    case CES_NOEXCEPT_OBSERVE: sem_str = "noexcept_observe"; break;
    default: gcc_unreachable ();
    }

  const char *mode_str;
  switch (mode)
    {
    case CDM_PREDICATE_FALSE: mode_str = "pf"; break;
    case CDM_EVAL_EXCEPTION: mode_str = "ex"; break;
    default: gcc_unreachable ();
    }

  char buf[128];
  if (contract_semantic_noexcept_p (semantic))
    snprintf (buf, sizeof (buf),
	      "__cxa_contract_violation_%s_%s_%s_noexcept",
	      kind_str, sem_str, mode_str);
  else
    snprintf (buf, sizeof (buf),
	      "__cxa_contract_violation_%s_%s_%s",
	      kind_str, sem_str, mode_str);

  return get_identifier (buf);
}

/* Cached entry point declarations, keyed by name.  Keyed on the identifier,
   not the string: a GTY string key is a pointer the PCH writer cannot
   relocate.  */
static GTY(()) hash_map<tree, tree, pch_traits> *cxa_entry_point_cache;

/* Declare (or return cached) a __cxa_contract_violation_* entry point.  */

static tree
declare_cxa_entry_point (contract_assertion_kind kind,
			 contract_evaluation_semantic semantic,
			 int mode)
{
  tree name = get_cxa_entry_point_name (kind, semantic, mode);

  hash_map_maybe_create<hm_ggc> (cxa_entry_point_cache, 16);

  tree *cached = cxa_entry_point_cache->get (name);
  if (cached)
    return *cached;

  bool is_noreturn = (semantic == CES_ENFORCE
		      || semantic == CES_NOEXCEPT_ENFORCE);
  tree fntype = build_function_type_list (void_type_node,
					  ptr_type_node, NULL_TREE);
  if (contract_semantic_noexcept_p (semantic))
    fntype = build_exception_variant (fntype, NULL_TREE);
  tree fndecl = build_lang_decl (FUNCTION_DECL, name, fntype);
  /* A namespace-scope entity like any other, so that a module streaming a
     body that calls it can name it.  */
  DECL_CONTEXT (fndecl) = FROB_CONTEXT (global_namespace);
  SET_DECL_LANGUAGE (fndecl, lang_c);
  TREE_PUBLIC (fndecl) = true;
  DECL_EXTERNAL (fndecl) = true;
  DECL_ARTIFICIAL (fndecl) = true;
  if (is_noreturn)
    TREE_THIS_VOLATILE (fndecl) = true;

  tree parms = build_decl (BUILTINS_LOCATION, PARM_DECL,
			   NULL_TREE, ptr_type_node);
  DECL_CONTEXT (parms) = fndecl;
  DECL_ARGUMENTS (fndecl) = parms;

  cxa_entry_point_cache->put (name, fndecl);
  return fndecl;
}

/* ------------------------------------------------------------------------
   Bypassing a rethrowing local violation handler (quality of
   implementation, -fcontract-bypass-rethrowing-local-handler).

   A P3400 local violation handler that responds to an evaluation_exception
   detection by rethrowing the in-flight exception makes the try/catch we wrap
   around a possibly-throwing predicate pure overhead: the exception is caught
   only to be handed to a handler that throws it straight back out.  This
   analysis recognizes that shape so the caller can skip emitting the
   try/catch and let the predicate's exception propagate on its own.

   Equivalence rests on the local handler running before the global one and
   short-circuiting it (libcontracts/dispatch.c): if the local handler
   rethrows, nothing else observable happens between the catch and the
   rethrow, and no violation is ever reported.  It holds only for the enforce
   and observe semantics -- quick_enforce calls no handler, and the P4298
   noexcept_* semantics exist precisely to guarantee nothing propagates.

   The walk follows calls, which is what lets it see through delegation: a
   handler that calls a helper whose body is just `throw;', and the
   __combined_label handler that forwards to the component labels, both come
   out of the same mechanism rather than being special-cased.  Following a
   call needs both possible answers -- the callee always rethrows, or it
   always returns having done nothing -- because in the second case the walk
   has to carry on in the caller.  For a combined label that means the
   optimization applies when the rethrowing component is reached without any
   earlier component doing anything at all, and not otherwise, which is
   exactly the condition under which skipping the handler is sound.

   Everything here is conservative: any construct the walk does not model
   makes it answer "no", leaving the try/catch in place.  Keeping the whole
   analysis behind one predicate lets it grow more capable without spreading
   through the emitter.
   ------------------------------------------------------------------------ */


tree
build_contract_check (tree contract)
{
  contract_evaluation_semantic semantic = get_evaluation_semantic (contract);
  bool quick = false;
  bool calls_handler = false;
  switch (semantic)
    {
    case CES_IGNORE:
      return void_node;
    case CES_ENFORCE:
    case CES_OBSERVE:
      calls_handler = true;
      break;
    case CES_QUICK:
      quick = true;
      break;
    default:
      gcc_unreachable ();
    }

  location_t loc = EXPR_LOCATION (contract);

  remap_dummy_this (current_function_decl, &CONTRACT_CONDITION (contract));
  tree condition = CONTRACT_CONDITION (contract);
  if (condition == error_mark_node)
    return NULL_TREE;

  if (!flag_contract_checks_outlined && POSTCONDITION_P (contract))
    {
      remap_retval (current_function_decl, contract);
      condition = CONTRACT_CONDITION (contract);
      if (condition == error_mark_node)
	return NULL_TREE;
    }

  /* Determine the assertion kind for entry point selection.  */
  contract_assertion_kind kind = get_contract_assertion_kind (contract);

  bool check_might_throw = (flag_exceptions
			    && !expr_noexcept_p (condition, tf_none));

  /* Build a statement expression to hold a contract check, with the check
     potentially wrapped in a try-catch expr.  */
  tree cc_bind = build3 (BIND_EXPR, void_type_node, NULL, NULL, NULL);
  BIND_EXPR_BODY (cc_bind) = push_stmt_list ();

  if (TREE_CODE (contract) == ASSERTION_STMT)
    emit_builtin_observable_checkpoint ();
  tree cond = build_x_unary_op (loc, TRUTH_NOT_EXPR, condition, NULL_TREE,
				tf_warning_or_error);

  tree data_addr = NULL_TREE;
  if (calls_handler)
    {
	  /* Build a data block for the violation.  */
	  data_addr = build_contract_data_block_address (contract);
    }

  /* Get the entry points we will call.  */
  tree entry_pf = NULL_TREE;
  tree entry_ex = NULL_TREE;
  if (calls_handler)
    {
      entry_pf = declare_cxa_entry_point (kind, semantic,
					  CDM_PREDICATE_FALSE);
      if (check_might_throw)
	entry_ex = declare_cxa_entry_point (kind, semantic,
					    CDM_EVAL_EXCEPTION);
    }

  if (check_might_throw)
    {
      tree check_failed = build_decl (loc, VAR_DECL, NULL, boolean_type_node);
      DECL_ARTIFICIAL (check_failed) = true;
      DECL_IGNORED_P (check_failed) = true;
      DECL_CONTEXT (check_failed) = current_function_decl;
      layout_decl (check_failed, 0);
      add_decl_expr (check_failed);
      DECL_CHAIN (check_failed) = BIND_EXPR_VARS (cc_bind);
      BIND_EXPR_VARS (cc_bind) = check_failed;
      tree check_try = begin_try_block ();
      finish_expr_stmt (cp_build_init_expr (check_failed, cond));
      finish_try_block (check_try);

      tree handler = begin_handler ();
      finish_handler_parms (NULL_TREE, handler); /* catch (...) */
      if (quick)
	finish_expr_stmt (build_quick_enforce_reaction (loc));
      else
	/* Call the _ex variant with the same data block.
	   Detection mode (evaluation_exception) is encoded in the entry
	   point name, not the data.  */
	finish_expr_stmt (build_call_n (entry_ex, 1, data_addr));
      /* The exception has been handled; the check below must not fire too.
	 The quick_enforce reaction does not return.  */
      if (!quick)
	finish_expr_stmt (cp_build_modify_expr (loc, check_failed, NOP_EXPR,
						boolean_false_node,
						tf_warning_or_error));
      finish_handler (handler);
      finish_handler_sequence (check_try);
      cond = check_failed;
      BIND_EXPR_VARS (cc_bind) = nreverse (BIND_EXPR_VARS (cc_bind));
    }

  tree do_check = begin_if_stmt ();
  finish_if_stmt_cond (cond, do_check);
  /* The violation arm is unlikely, as [[unlikely]] would mark it: whatever
     the semantic, the success branch is the likely one.  */
  add_stmt (build_predict_expr (PRED_COLD_LABEL, NOT_TAKEN));
  if (quick)
    finish_expr_stmt (build_quick_enforce_reaction (loc));
  else
    {
      finish_expr_stmt (build_call_n (entry_pf, 1, data_addr));
      if (semantic == CES_OBSERVE)
	emit_builtin_observable_checkpoint ();
    }
  finish_then_clause (do_check);
  finish_if_stmt (do_check);

  TREE_SIDE_EFFECTS (cc_bind) = true;
  BIND_EXPR_BODY (cc_bind) = pop_stmt_list (BIND_EXPR_BODY (cc_bind));
  return cc_bind;
}

static const char *
contract_dynamic_name (const_tree contract)
{
  tree d = CONTRACT_DYNAMIC (contract);
  if (!d)
    return NULL;
  return IDENTIFIER_POINTER (TREE_PURPOSE (d));
}

static unsigned char
contract_dynamic_linkage (const_tree contract)
{
  tree d = CONTRACT_DYNAMIC (contract);
  gcc_checking_assert (d);
  return (unsigned char) ((tree_to_uhwi (TREE_VALUE (d)) >> 1) & 0x7f);
}

/* The semantic the configuration entry that selected CONTRACT's dynamic
   selector specifies, before it is adjusted to the allowed set or passed
   through the label's compute_semantic: what the selector's weak default
   returns (D3595R1).  */

#include "gt-cp-contracts.h"
