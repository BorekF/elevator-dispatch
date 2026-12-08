#pragma once
#include "brain.hpp"

class CollectiveBrain : public Brain {
    public:
        int assignElevator(const Request &request, const SimulationState &simulationState) override;
        std::optional<int> chooseTarget(int elevatorIndex,
                                        const SimulationState &simulationState) override;
};