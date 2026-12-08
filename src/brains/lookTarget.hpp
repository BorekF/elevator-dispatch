#pragma once
#include "elevatorState.hpp"
#include <optional>

std::optional<int> lookTarget(const ElevatorState &elevator, int capacity);