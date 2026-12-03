#pragma once
#include "buildingParams.hpp"
#include "request.hpp"
#include <cstdint>
#include <vector>

struct GeneratorParams {
        double peoplePerMinute = 4;
        TimeMs simulationLength = 120000;
};

std::vector<Request> generateRequests(uint32_t seed, const GeneratorParams &params,
                                      const BuildingParams &buildingParams);
