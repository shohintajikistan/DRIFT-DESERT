#include "shohin/drift_simulation.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    shohin::DriftSimulation sim;
    assert(sim.traffic()[0].active);
    assert(sim.telemetry().trafficCount == 10);

    shohin::InputState throttle;
    throttle.throttle = 1.0F;
    for (int i = 0; i < 240; ++i) sim.step(throttle, 1.0F / 60.0F);
    assert(sim.vehicle().speedKph > 5.0F);
    assert(sim.vehicle().engineRpm >= 850.0F);
    assert(sim.vehicle().wheels[0].rotationRadians > 0.0F);

    shohin::InputState drift;
    drift.steering = 0.8F;
    drift.throttle = 0.7F;
    drift.handbrake = 1.0F;
    for (int i = 0; i < 120; ++i) sim.step(drift, 1.0F / 60.0F);
    assert(std::isfinite(sim.vehicle().headingRadians));
    assert(std::isfinite(sim.vehicle().wheels[2].suspensionLength));
    assert(sim.vehicle().steeringWheelRadians < 0.0F);

    shohin::DriftSimulation crash;
    shohin::TrafficVehicle obstacle;
    obstacle.active = true;
    obstacle.x = 0.0F;
    obstacle.z = 0.0F;
    crash.setTraffic(0, obstacle);
    crash.step({}, 1.0F / 60.0F);
    assert(crash.vehicle().crashed);
    assert(crash.telemetry().collision);
    crash.reset();
    assert(!crash.vehicle().crashed);
    std::cout << "SHOHIN DRIFT simulation tests passed\n";
}
