#include "brains/nearestBrain.hpp"
#include "buildingParams.hpp"
#include "request.hpp"
#include "simulator.hpp"
#include "tripRecord.hpp"
#include <iostream>
#include <string>
#include <vector>

struct Scenario {
        std::string name;
        BuildingParams building;
        std::vector<Request> requests;
        std::vector<TripRecord> expected;
};

bool runScenario(const Scenario &scenario) {}

int main() {}