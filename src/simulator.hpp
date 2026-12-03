#pragma once
#include "brain.hpp"
#include "request.hpp"
#include "simulationState.hpp"
#include "tripRecord.hpp"
#include <vector>

class Simulator {
    public:
        Simulator(const BuildingParams &buildingParams, Brain &brain,
                  const std::vector<Request> &requests);
        std::vector<TripRecord> run();

    private:
        SimulationState simulationState;
        Brain &brain;
        std::vector<Request> requests;
        size_t nextRequestIndex = 0;
        std::vector<TripRecord> tripRecords;
        void applyTarget(int elevatorIndex, std::optional<int> targetFloor);
        void exchangePassengers(int elevatorIndex);
};