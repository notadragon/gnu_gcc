// Importer of contract-p4451-impl_a.C, whose import of std is not
// exported: no declaration of std::contracts::controls::enforced precedes
// the assertion-control-specifier.
// { dg-additional-options "-fmodules -fcontracts-p4451" }

import p4451m;

void h (int x) pre<std::contracts::controls::enforced> (x > 0);	// { dg-error "assertion-control-specifier must name .std::contracts::controls::enforced." }
