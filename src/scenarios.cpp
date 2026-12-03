#include "buildingParams.hpp"
#include "request.hpp"
#include "tripRecord.hpp"
#include "simulator.hpp"
#include "brains/nearestBrain.hpp"
#include <iostream>
#include <string>
#include <vector>

struct Scenario{
    std::string name;
    BuildingParams building;
    std::vector<Request> requests;
    std::vector<TripRecord> expected;
};

bool runScenario(const Scenario &scenario){

}



int main(){

}