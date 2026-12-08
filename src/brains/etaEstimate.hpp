#pragma once
#include "buildingParams.hpp"
#include "elevatorState.hpp"
#include "request.hpp"
#include "types.hpp"
TimeMs estimatePickupTime(const ElevatorState &elevator, const Request &request,
                          const BuildingParams &buildingParams, TimeMs currentTime);