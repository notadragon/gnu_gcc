// sfinae-contract-report-run.C under the ignore semantic: nothing is
// evaluated or reported, and the same candidates run.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=ignore -O0" }

#include "sfinae-contract-report-run.C"

// { dg-output "brace first\[\n\r\]+bound first\[\n\r\]+targ first\[\n\r\]+targ_fits first\[\n\r\]+dflt_value first\[\n\r\]+enable_if first\[\n\r\]+atomic first\[\n\r\]+req first\[\n\r\]+partial first\[\n\r\]+not_chosen second" }
