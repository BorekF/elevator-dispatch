#include "brains/nearestBrain.hpp"
#include "buildingParams.hpp"
#include "request.hpp"
#include "simulationResult.hpp"
#include "simulator.hpp"
#include "tripRecord.hpp"
#include <iostream>
#include <string>
#include <vector>

struct Scenario {
        std::string name;
        BuildingParams building;
        std::vector<Request> requests;
        SimulationResult expected;
};

void printSimulationResult(const SimulationResult &result, std::ostream &os) {
    os << "status=" << static_cast<int>(result.status) << "\n";
    for (const TripRecord &record : result.records) {
        os << "id=" << record.id << " boardingTime=" << record.boardingTime
           << " exitTime=" << record.exitTime << " elevatorId=" << record.elevatorId << "\n";
    }
}

bool runScenario(const Scenario &scenario) {
    NearestBrain brain;
    Simulator simulator(scenario.building, brain, scenario.requests);
    SimulationResult actual = simulator.run();
    if (actual != scenario.expected) {
        std::cerr << "Scenario " << scenario.name << " failed\n";
        std::cerr << "Expected:\n";
        printSimulationResult(scenario.expected, std::cerr);
        std::cerr << "\n";
        std::cerr << "Actual:\n";
        printSimulationResult(actual, std::cerr);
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
         .expected =
             {.records = {{.id = 0, .boardingTime = 0, .exitTime = 8000, .elevatorId = 0}}}},
        {.name = "elevator comes to pick up the person",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 3, .endFloor = 0}},
         .expected =
             {.records = {{.id = 0, .boardingTime = 4500, .exitTime = 14000, .elevatorId = 0}}}},
        {.name = "no requests",
         .building = {.floors = 5, .elevators = 1},
         .requests = {},
         .expected = {.records = {}}},
        // B shows up while the doors are open on its floor: boards at once,
        // doors are not extended (still close at 5000)
        {.name = "person boards through open doors",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 0, .endFloor = 2},
                      {.id = 1, .showUpTime = 2000, .startFloor = 0, .endFloor = 3}},
         .expected =
             {.records = {{.id = 0, .boardingTime = 0, .exitTime = 8000, .elevatorId = 0},
                          {.id = 1, .boardingTime = 2000, .exitTime = 14500, .elevatorId = 0}}}},
        // B shows up in the same ms the doors close: people go first, so B boards
        // before the doors close; otherwise B would wait for the next trip
        {.name = "tie: person shows up when doors close",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 0, .endFloor = 2},
                      {.id = 1, .showUpTime = 5000, .startFloor = 0, .endFloor = 2}},
         .expected =
             {.records = {{.id = 0, .boardingTime = 0, .exitTime = 8000, .elevatorId = 0},
                          {.id = 1, .boardingTime = 5000, .exitTime = 8000, .elevatorId = 0}}}},
        // capacity 1: A must get out on floor 2 before B can get in, same ms
        {.name = "exit before boarding",
         .building = {.floors = 5, .elevators = 1, .capacity = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 0, .endFloor = 2},
                      {.id = 1, .showUpTime = 1000, .startFloor = 2, .endFloor = 0}},
         .expected = {.records =
                          {{.id = 0, .boardingTime = 0, .exitTime = 8000, .elevatorId = 0},
                           {.id = 1, .boardingTime = 8000, .exitTime = 16000, .elevatorId = 0}}}},
        // capacity 1, both wait on floor 2 when the doors open: lower id boards,
        // B waits for the next trip (no deadlock with a full cabin)
        {.name = "full cabin: lower id boards first",
         .building = {.floors = 5, .elevators = 1, .capacity = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 2, .endFloor = 0},
                      {.id = 1, .showUpTime = 1000, .startFloor = 2, .endFloor = 0}},
         .expected = {.records =
                          {{.id = 0, .boardingTime = 3000, .exitTime = 11000, .elevatorId = 0},
                           {.id = 1, .boardingTime = 19000, .exitTime = 27000, .elevatorId = 0}}}},
        // NearestBrain: both elevators at distance 0, lower index wins
        {.name = "brain tie: lower elevator index",
         .building = {.floors = 5, .elevators = 2},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 0, .endFloor = 1}},
         .expected =
             {.records = {{.id = 0, .boardingTime = 0, .exitTime = 6500, .elevatorId = 0}}}},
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
