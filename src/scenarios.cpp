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

void printRecords(const std::vector<TripRecord> &records) {
    for (const TripRecord &record : records) {
        std::cerr << "id=" << record.id << " boardingTime=" << record.boardingTime
                  << " exitTime=" << record.exitTime << " elevatorId=" << record.elevatorId << "\n";
    }
}

bool runScenario(const Scenario &scenario) {
    NearestBrain brain;
    Simulator simulator(scenario.building, brain, scenario.requests);
    std::vector<TripRecord> actual = simulator.run();
    if (actual != scenario.expected) {
        std::cerr << "Scenario " << scenario.name << " failed\n";
        std::cerr << "Expected:\n";
        printRecords(scenario.expected);
        std::cerr << "\n";
        std::cerr << "Actual:\n";
        printRecords(actual);
        std::cerr << "\n";
        return false;
    }
    return true;
}

int main() {
    // default times: floorTime = 1500 ms, openDoorsTime = 5000 ms
    std::vector<Scenario> scenarios = {
        {.name = "single person, elevator already on the floor",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 0, .endFloor = 2}},
         .expected = {{.id = 0, .boardingTime = 0, .exitTime = 8000, .elevatorId = 0}}},
        {.name = "elevator comes to pick up the person",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 3, .endFloor = 0}},
         .expected = {{.id = 0, .boardingTime = 4500, .exitTime = 14000, .elevatorId = 0}}},
        {.name = "no requests",
         .building = {.floors = 5, .elevators = 1},
         .requests = {},
         .expected = {}},
    };

    int failed = 0;
    for (const Scenario &scenario : scenarios) {
        bool passed = runScenario(scenario);
        std::cout << (passed ? "PASS  " : "FAIL  ") << scenario.name << "\n";
        if (!passed) {
            failed++;
        }
    }

    int total = static_cast<int>(scenarios.size());
    std::cout << "\n" << total - failed << "/" << total << " passed\n";
    return failed == 0 ? 0 : 1;
}
