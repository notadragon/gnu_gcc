---
id: 1430-cdtor-check-subobject-cleanups
subject: 'c++: contracts: destroy subobjects when a constructor or destructor check exits via an exception'
depends: []
regenerates: []
fixes: [gcc-1020]
---

## Rationale

A violation handler that throws out of a constructor's postcondition
leaves a constructor whose subobjects are complete, and one that throws out
of a destructor's precondition a destructor whose subobjects have not yet
been destroyed; both are destroyed then ([except.ctor]), as when the body
throws.  Neither was.

A constructor's postcondition checks now run inside EH-only cleanups that
destroy its members (an array member's elements too), its bases and, when
it is in charge, its virtual bases; in a delegating constructor, which
completes the object, the cleanup destroys the object through its
destructor, as `perform_target_ctor` arranges for the body (recorded in
`language_function::delegating_ctor`).  `push_base_cleanups` builds them,
taught to push EH-only cleanups and the constructor's in-charge test.

A destructor's preconditions come before its body, and so before
`begin_destructor_body`.  They now first set the vtable pointers, so that
the precondition sees the class whose destructor this is ([class.cdtor]),
and run inside the same EH-only cleanups.  A function-try-block covers
neither check, which stay outside it.

## Compile gap

None.

## Contents

- gcc/cp/contracts.cc : @apply_preconditions_in_cdtor, @push_constructor_postcondition_cleanups
- gcc/cp/cp-tree.h : /^extern void push_base_cleanups\t\t\t\(bool = false\);$/
- gcc/cp/init.cc : /^  cp_function_chain->delegating_ctor = true;$/, @push_base_cleanups, /Called from begin_destructor_body\.  With EH_ONLY, push them as cleanups$/, /^push_base_cleanups \(bool eh_only\)$/
- gcc/testsuite/g++.dg/contracts/cpp26/contract-throw-subobjects.C : *
- gcc/testsuite/g++.dg/contracts/cpp26/dtor-pre-vptr.C : *
