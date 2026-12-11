// Importer of contract-p4451-gmf_a.C: the declaration in that module's
// global module fragment does not precede the assertion-control-specifier.
// { dg-additional-options "-fmodules -fcontracts-p4451" }

import p4451g;

void h (int x) pre<std::contracts::controls::enforced> (x > 0);	// { dg-error "assertion-control-specifier must name .std::contracts::controls::enforced." }
