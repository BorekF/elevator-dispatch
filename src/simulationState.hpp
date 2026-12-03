#pragma once
#include "buildingParams.hpp"
#include "elevatorState.hpp"
#include "types.hpp"
#include <vector>

struct SimulationState {
        TimeMs currentTime = 0;
        BuildingParams buildingParams;
        std::vector<ElevatorState> elevators;
};
