#pragma once
#include "tripRecord.hpp"
#include <string_view>
#include <vector>

enum class SimulationStatus { OK, STARVATION, TIME_LIMIT };

inline std::string_view toString(SimulationStatus status) {
    switch (status) {
    case SimulationStatus::OK:
        return "OK";
    case SimulationStatus::STARVATION:
        return "STARVATION";
    case SimulationStatus::TIME_LIMIT:
        return "TIME_LIMIT";
    }
    return "UNKNOWN";
}

struct SimulationResult {
        SimulationStatus status = SimulationStatus::OK;
        std::vector<TripRecord> records;

        bool operator==(const SimulationResult &other) const = default;
};