---
id: 0110-analyzer-bit-negation-instantiation
subject: 'analyzer: instantiate scalar_manager<bit>::get_negation explicitly'
depends: []
regenerates: []
fixes: []
---

## Rationale

Not a contracts change.  `call-summary.cc` calls
`scalar_manager<integer_with_unit<units::bit>>::get_negation`, whose
definition is a template in `symbolic-scalars.cc`.  That file
instantiates `get_difference` for bit offsets explicitly, and
`get_difference` calls `get_negation`, but nothing instantiates
`get_negation` itself: whether an out-of-line copy is emitted depends on
whether the host compiler inlines it.  Built with GCC 8.5 at `-O2`, it is
inlined, and `cc1`, `cc1plus`, `lto1` and `lto-dump` fail to link with an
undefined reference.  Instantiate it explicitly, as the file already does
for `get_difference`.

## Compile gap

None.

## Contents

- gcc/analyzer/symbolic-scalars.cc : *
