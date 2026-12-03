#pragma once
#include "request.hpp"
#include "simulationState.hpp"
#include "types.hpp"
#include <optional>

class Brain {
    public:
        virtual ~Brain() = default;

        // assigns elevator to the new person, only one time per person
        virtual int assignElevator(const Request &request, const SimulationState &state) = 0;

        // chooses the next target floor for the elevator, called at every floor, after closing
        // doors and when elevator is idle
        virtual std::optional<int> chooseTarget(int elevatorIndex,
                                                const SimulationState &state) = 0;
};