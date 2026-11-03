#pragma once
#include "types.hpp"
#include "elevatorState.hpp"
#include "buildingParams.hpp"
#include <vector>

struct SimulationState{
    TimeMs currentTime = 0;
    BuildingParams buildingParams;
    std::vector<ElevatorState> elevators;
};
