// Importer of contract-p4451-impl-p3400_a.C, whose import of std is not
// exported: no declaration of std::contracts::controls::enforced precedes
// the assertion-control-specifier.
// { dg-additional-options "-fmodules -fcontracts-p3400" }

import p4451m_p3400;

void h (int x) pre<std::contracts::controls::enforced> (x > 0);	// { dg-error "(has not been declared|was not declared|is not a member)" }
