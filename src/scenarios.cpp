#include "brains/nearestBrain.hpp"
#include "buildingParams.hpp"
#include "metrics.hpp"
#include "request.hpp"
#include "simulationResult.hpp"
#include "simulator.hpp"
#include "tripRecord.hpp"
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

struct Scenario {
        std::string name;
        BuildingParams building;
        std::vector<Request> requests;
        SimulationResult expected;
        std::function<std::unique_ptr<Brain>()> makeBrain = [] {
            return std::make_unique<NearestBrain>();
        };
};

// brain that never assigns destination to elevators - should lead to starvation
class IdleBrain : public Brain {
    public:
        int assignElevator(const Request &, const SimulationState &) override {
            return 0;
        }
        std::optional<int> chooseTarget(int, const SimulationState &) override {
            return std::nullopt;
        }
};

// brain that assigns elevators to the current floor and never moves them - should lead to time
// limit
class StuckBrain : public Brain {
    public:
        int assignElevator(const Request &, const SimulationState &) override {
            return 0;
        }
        std::optional<int> chooseTarget(int elevatorIndex,
                                        const SimulationState &simulationState) override {
            return simulationState.elevators[elevatorIndex].currentFloor;
        }
};

// brain that patrols between floor 0 and 1 when there are no requests, to avoid starvation
class PatrolBrain : public NearestBrain {
    public:
        std::optional<int> chooseTarget(int elevatorIndex,
                                        const SimulationState &simulationState) override {
            std::optional<int> targetFloor =
                NearestBrain::chooseTarget(elevatorIndex, simulationState);
            if (targetFloor != std::nullopt) {
                return targetFloor;
            }
            const ElevatorState &elevator = simulationState.elevators[elevatorIndex];
            if (elevator.currentFloor == 0) {
                return 1;
            }
            return 0;
        }
};

void printSimulationResult(const SimulationResult &result, std::ostream &os) {
    os << "status=" << toString(result.status) << "\n";
    for (const TripRecord &record : result.records) {
        os << "id=" << record.id << " boardingTime=" << record.boardingTime
           << " exitTime=" << record.exitTime << " elevatorId=" << record.elevatorId << "\n";
    }
}

bool runScenario(const Scenario &scenario) {
    std::unique_ptr<Brain> brain = scenario.makeBrain();
    Simulator simulator(scenario.building, *brain, scenario.requests);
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

void printStats(const Stats &stats, std::ostream &os) {
    os << "mean=" << stats.mean << " p95=" << stats.p95 << " max=" << stats.max << "\n";
}

struct StatsCase {
        std::string name;
        std::vector<TimeMs> values;
        Stats expected;
};

bool runStatsCase(const StatsCase &statsCase) {
    Stats actual = computeStats(statsCase.values);
    if (actual != statsCase.expected) {
        std::cerr << "Stats case " << statsCase.name << " failed\n";
        std::cerr << "Expected:\n";
        printStats(statsCase.expected, std::cerr);
        std::cerr << "\n";
        std::cerr << "Actual:\n";
        printStats(actual, std::cerr);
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
        // elevator never moves, nothing else happens: the loop ends on its own
        // with the person still waiting
        {.name = "idle brain: starvation",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 0, .endFloor = 2}},
         .expected = {.status = SimulationStatus::STARVATION,
                      .records = {{.id = 0, .elevatorId = 0}}},
         .makeBrain = [] { return std::make_unique<IdleBrain>(); }},
        // doors open and close on floor 0 forever, the person waits on floor 2:
        // the loop would never end without the time limit
        {.name = "stuck brain: time limit",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 2, .endFloor = 0}},
         .expected = {.status = SimulationStatus::TIME_LIMIT,
                      .records = {{.id = 0, .elevatorId = 0}}},
         .makeBrain = [] { return std::make_unique<StuckBrain>(); }},
        // everyone is delivered at 8000, then the elevator keeps moving forever:
        // the simulation must end with OK, not hit the time limit
        {.name = "patrol brain: ends when everyone is delivered",
         .building = {.floors = 5, .elevators = 1},
         .requests = {{.id = 0, .showUpTime = 0, .startFloor = 0, .endFloor = 2}},
         .expected = {.records = {{.id = 0, .boardingTime = 0, .exitTime = 8000, .elevatorId = 0}}},
         .makeBrain = [] { return std::make_unique<PatrolBrain>(); }},
    };

    std::vector<StatsCase> statsCases = {
        {.name = "stats: no values", .values = {}, .expected = {.mean = 0.0, .p95 = 0, .max = 0}},
        {.name = "stats: single value",
         .values = {5},
         .expected = {.mean = 5.0, .p95 = 5, .max = 5}},
        {.name = "stats: unsorted input",
         .values = {30, 10, 20},
         .expected = {.mean = 20.0, .p95 = 30, .max = 30}},
    };

    int failed = 0;
    for (const Scenario &scenario : scenarios) {
        bool passed = runScenario(scenario);
        std::cout << (passed ? "PASS  " : "FAIL  ") << scenario.name << "\n";
        if (!passed) {
            failed++;
        }
    }
    for (const StatsCase &statsCase : statsCases) {
        bool passed = runStatsCase(statsCase);
        std::cout << (passed ? "PASS  " : "FAIL  ") << statsCase.name << "\n";
        if (!passed) {
            failed++;
        }
    }

    int total = static_cast<int>(scenarios.size() + statsCases.size());
    std::cout << "\n" << total - failed << "/" << total << " passed\n";
    return failed == 0 ? 0 : 1;
}
