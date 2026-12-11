# Cleanup Owed on This Branch

Code that works but should be tidied: style, comments, naming, dead code,
duplication, organization.  Nothing here changes behaviour.  Once an item
turns out to be wrong behaviour it stops being a cleanup: record it as a
defect in [`README.md`](README.md) (with a writeup and a watch test) and
delete it here.

IDs come from the same sequence as `README.md` and `../bug-reports/`, and are
never reused.  A row is deleted when the cleanup lands; git history is the
record.  **Where** gives the file and, where one was recorded, a line number
as of the `69d6f3cc0cc` head -- lines drift, so search by content.  Rows marked
"(unverified)" were recorded by a review that could not confirm the
observation still holds; check before acting.

| ID | Cleanup | Where |
|----|---------|-------|
| GCC-1013 | `check_for_failed_contracts`'s cross-evaluation report key (`reported_contract_problems`): was it still reachable once GCC-1011's fix stopped the narrowing check diagnosing?  Answered 2026-11-25 (N1-GCC): the narrowing check diagnoses again for a conversion that can narrow, and a file-writing probe with a positive control (every report logged) showed the key suppressing a second report of an array bound (the narrowing check of its conversion to `size_t`, then its value's evaluation), of a functional cast `char{...}` (narrowing-checked twice) and of a template argument `X<char{...}>`.  It stays; close this row | `gcc/cp/constexpr.cc`, `check_for_failed_contracts` |
