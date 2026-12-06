#pragma once
#include "tripRecord.hpp"
#include <vector>

enum class SimulationStatus { OK, STARVATION, TIME_LIMIT };

struct SimulationResult {
        SimulationStatus status = SimulationStatus::OK;
        std::vector<TripRecord> records;

        bool operator==(const SimulationResult &other) const = default;
};