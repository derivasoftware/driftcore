// Slots: one fixed slot per index of a phase (PAR P1).
#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "drift/core/exec/SequentialExecutor.hpp"
#include "drift/core/exec/Slots.hpp"

using drift::core::exec::IUnit;
using drift::core::exec::SequentialExecutor;
using drift::core::exec::Slots;

// writes a text made from its index into its slot
class NameUnit : public IUnit {
 public:
  explicit NameUnit(Slots<std::string>& names) : names_(names) {}
  void run(std::size_t i, std::size_t /*worker*/) const override { names_.at(i) = "unit-" + std::to_string(i); }

 private:
  Slots<std::string>& names_;
};

TEST(TestSlots, HoldEachUnitsResultAtItsIndex) {
  Slots<std::string> names(3);
  SequentialExecutor().forEach(names.size(), NameUnit(names));
  EXPECT_EQ(names.all(), (std::vector<std::string>{"unit-0", "unit-1", "unit-2"}));
}

TEST(TestSlots, RejectAnIndexPastTheLast) {
  Slots<int> slots(2);
  EXPECT_THROW(slots.at(2), std::out_of_range);
}
