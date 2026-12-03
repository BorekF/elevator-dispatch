#pragma once
#include "request.hpp"
#include "types.hpp"
#include <optional>
#include <vector>

struct ElevatorState {
        int currentFloor = 0; // floor that this elevator last passed
        TimeMs nextEventMs = INF_TIME;
        Direction direction = Direction::NONE; // last direction of the elevator
        ElevatorPhase phase = ElevatorPhase::IDLE;

        std::vector<Request> passengersInside;
        std::vector<Request> passengersWaiting;

        std::optional<int> targetFloor;
};
