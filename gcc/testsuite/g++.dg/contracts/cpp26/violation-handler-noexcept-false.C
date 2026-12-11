// The replaceable violation handler may be declared noexcept(false) as well
// as noexcept (notadragon_wg21 DECISIONS.md E239); noexcept-violation-handler.C
// covers noexcept.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }
// { dg-skip-if "requires hosted libstdc++" { ! hostedlib } }

#include <contracts>

void handle_contract_violation (const std::contracts::contract_violation &) noexcept (false)
{
  throw 1;
}

static_assert (!noexcept (handle_contract_violation (
  *static_cast<const std::contracts::contract_violation *> (nullptr))));
