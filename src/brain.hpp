#pragma once
#include "types.hpp"
#include "simulationState.hpp"
#include "request.hpp"
#include <optional>

class Brain{    
    public:
        virtual ~Brain() = default;
        
        // assignes elevator to the new person, only one time per person
        virtual int assignElevator(const Request &request, const SimulationState &state) = 0;

        // chooses the next target floor for the elevator, called at every floor, after closing doors and on when elevator is idle
        virtual std::optional<int> chooseTarget(int elevatorIndex, const SimulationState &state) = 0;
};