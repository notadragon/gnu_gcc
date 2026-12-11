// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fno-contracts" }

// { dg-error "language dialect differs" "" { target *-*-* } 0 }

import contract_on;

// { dg-error "failed to read" "" { target *-*-* } 0 }
// { dg-prune-output "compilation terminated" }
// { dg-prune-output "fatal error" }
