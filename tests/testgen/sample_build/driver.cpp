// Sample for testgen (tests/testgen/run_testgen.sh): uses Engine, whose
// constructor, destructor and Impl live in a unit that is not linked.
#include "engine.hpp"

int gear_for(int speed)
{
    return speed > 50 ? 3 : (speed > 20 ? 2 : 1);
}

int drive(int speed)
{
    Engine engine;
    return engine.start(speed) + gear_for(speed);
}
