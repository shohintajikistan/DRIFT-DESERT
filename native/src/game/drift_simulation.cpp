#include "shohin/drift_simulation.hpp"

#include <algorithm>
#include <cmath>

namespace shohin {
namespace {
constexpr float kPi = 3.14159265358979323846F;
constexpr float kMaxDt = 1.0F / 30.0F;
constexpr float kMassKg = 2880.0F;          // RAM 1500 TRX class, loaded mass estimate
constexpr float kWheelRadius = 0.405F;
constexpr float kWheelbase = 3.685F;
constexpr float kTrackWidth = 1.74F;
constexpr float kMaxSteer = 0.52F;
constexpr float kFinalDrive = 3.55F;
constexpr float kGearRatios[8] = {4.71F, 3.14F, 2.10F, 1.67F, 1.29F, 1.00F, 0.84F, 0.67F};
constexpr float kGravity = 9.81F;
constexpr float kSuspensionRest = 0.22F;
constexpr float kSuspensionMin = 0.10F;
constexpr float kSuspensionMax = 0.34F;
constexpr float kSpringRate = 47000.0F;
constexpr float kDamperRate = 5200.0F;

float clamp(float v, float lo, float hi) noexcept { return std::clamp(v, lo, hi); }
float approach(float current, float target, float rate, float dt) noexcept {
    const float amount = rate * dt;
    return current < target ? std::min(current + amount, target) : std::max(current - amount, target);
}
float wrapAngle(float a) noexcept {
    while (a > kPi) a -= 2.0F * kPi;
    while (a < -kPi) a += 2.0F * kPi;
    return a;
}
} // namespace

DriftSimulation::DriftSimulation() noexcept { reset(); }

void DriftSimulation::reset() noexcept {
    vehicle_ = VehicleState{};
    vehicle_.position = {0.0F, 0.0F, 0.0F};
    for (auto& wheel : vehicle_.wheels) {
        wheel.suspensionLength = kSuspensionRest;
        wheel.normalLoadNewtons = kMassKg * kGravity / 4.0F;
    }
    traffic_ = {};
    driftScore_ = 0.0F;
    nextTrafficId_ = 1;
    spawnTraffic();
}

float DriftSimulation::engineTorque(float rpm) const noexcept {
    // Approximation of the 6.2L supercharged HEMI V8 torque curve.
    // Peak output is deliberately capped to a plausible stock TRX envelope.
    const float x = clamp(rpm, 800.0F, 6200.0F);
    const float lowRise = clamp((x - 800.0F) / 1500.0F, 0.0F, 1.0F);
    const float highFall = clamp((6200.0F - x) / 1700.0F, 0.0F, 1.0F);
    return 420.0F + 430.0F * lowRise * highFall;
}

void DriftSimulation::shiftTransmission(float wheelSpeed) noexcept {
    const float rpm = vehicle_.engineRpm;
    if (rpm > 5900.0F && vehicle_.gear < 8) ++vehicle_.gear;
    else if (rpm < 1750.0F && vehicle_.gear > 1 && wheelSpeed > 3.0F) --vehicle_.gear;
}

void DriftSimulation::updateSuspension(float dt, float speed, float steering) noexcept {
    const float lateralAccel = std::min(speed * speed * std::abs(std::tan(steering)) / kWheelbase, 9.0F);
    const float transfer = kMassKg * lateralAccel * 0.48F / kTrackWidth;
    const float staticLoad = kMassKg * kGravity / 4.0F;
    for (std::size_t i = 0; i < kWheelCount; ++i) {
        auto& w = vehicle_.wheels[i];
        const bool left = (i == 0 || i == 2);
        const float sideLoad = (left ? -1.0F : 1.0F) * (steering >= 0.0F ? -1.0F : 1.0F) * transfer;
        const float targetLoad = std::max(800.0F, staticLoad + sideLoad);
        w.normalLoadNewtons += (targetLoad - w.normalLoadNewtons) * clamp(dt * 8.0F, 0.0F, 1.0F);
        const float springForce = (kSuspensionRest - w.suspensionLength) * kSpringRate;
        const float damperForce = -w.suspensionVelocity * kDamperRate;
        const float unsprungMass = 62.0F;
        const float acceleration = (springForce + damperForce + w.normalLoadNewtons - unsprungMass * kGravity) / unsprungMass;
        w.suspensionVelocity += acceleration * dt;
        w.suspensionLength += w.suspensionVelocity * dt;
        if (w.suspensionLength < kSuspensionMin) {
            w.suspensionLength = kSuspensionMin;
            w.suspensionVelocity = std::max(0.0F, w.suspensionVelocity);
        } else if (w.suspensionLength > kSuspensionMax) {
            w.suspensionLength = kSuspensionMax;
            w.suspensionVelocity = std::min(0.0F, w.suspensionVelocity);
        }
        w.steerRadians = i < 2 ? steering : 0.0F;
    }
    vehicle_.suspensionHeave = 0.0F;
    for (const auto& w : vehicle_.wheels) vehicle_.suspensionHeave += (kSuspensionRest - w.suspensionLength) * 0.25F;
}

void DriftSimulation::step(const InputState& raw, float deltaSeconds) noexcept {
    if (vehicle_.crashed) return;
    const float dt = clamp(deltaSeconds, 0.0F, kMaxDt);
    if (dt <= 0.0F) return;
    const float throttle = clamp(raw.throttle, 0.0F, 1.0F);
    const float brake = clamp(raw.brake, 0.0F, 1.0F);
    const float handbrake = clamp(raw.handbrake, 0.0F, 1.0F);
    const float steering = clamp(raw.steering, -1.0F, 1.0F);
    const float vx = vehicle_.velocity[0], vz = vehicle_.velocity[2];
    const float speed = std::sqrt(vx * vx + vz * vz);
    const float steerAngle = steering * kMaxSteer / (1.0F + speed * 0.025F);
    updateSuspension(dt, speed, steerAngle);

    const float wheelAngular = speed / kWheelRadius;
    const float ratio = kGearRatios[static_cast<std::size_t>(clamp(static_cast<float>(vehicle_.gear - 1), 0.0F, 7.0F))] * kFinalDrive;
    const float coupledRpm = std::max(850.0F, wheelAngular * ratio * 60.0F / (2.0F * kPi));
    vehicle_.engineRpm += (std::max(850.0F, coupledRpm + throttle * 900.0F) - vehicle_.engineRpm) * clamp(dt * 4.5F, 0.0F, 1.0F);
    vehicle_.engineTorqueNm = engineTorque(vehicle_.engineRpm) * throttle;

    const float drivetrainEfficiency = 0.86F;
    const float driveForce = vehicle_.engineTorqueNm * ratio * drivetrainEfficiency / kWheelRadius;
    const float brakeForce = brake * 18000.0F;
    const float drag = 0.5F * 1.225F * 0.42F * 3.2F * speed * speed;
    const float rolling = speed > 0.1F ? 0.015F * kMassKg * kGravity : 0.0F;
    const float tractionLimit = 1.05F * kMassKg * kGravity;
    const float longitudinalForce = clamp(driveForce - brakeForce - drag - rolling, -tractionLimit, tractionLimit);
    const float acceleration = longitudinalForce / kMassKg;
    const float nextSpeed = clamp(speed + acceleration * dt, 0.0F, 58.0F);

    const float grip = handbrake > 0.25F ? 0.48F : 0.92F;
    const float yawTarget = -(nextSpeed / kWheelbase) * std::tan(steerAngle) * grip;
    vehicle_.yawRate += (yawTarget - vehicle_.yawRate) * (1.0F - std::exp(-dt * (handbrake > 0.25F ? 2.8F : 6.0F)));
    vehicle_.headingRadians = wrapAngle(vehicle_.headingRadians + vehicle_.yawRate * dt);

    const float targetSlip = -steering * (handbrake > 0.25F ? 0.42F : 0.055F) * clamp(nextSpeed / 12.0F, 0.0F, 1.0F);
    vehicle_.slipAngleRadians += (targetSlip - vehicle_.slipAngleRadians) * (1.0F - std::exp(-dt * 3.2F));
    const float travelHeading = vehicle_.headingRadians + vehicle_.slipAngleRadians;
    vehicle_.velocity[0] = -std::sin(travelHeading) * nextSpeed;
    vehicle_.velocity[2] = -std::cos(travelHeading) * nextSpeed;
    vehicle_.position[0] += vehicle_.velocity[0] * dt;
    vehicle_.position[2] += vehicle_.velocity[2] * dt;

    for (auto& wheel : vehicle_.wheels) {
        const float wheelTorque = driveForce * 0.25F * kWheelRadius;
        const float wheelBrake = brake * 420.0F + (handbrake > 0.25F ? 900.0F : 0.0F);
        const float angularAcceleration = (wheelTorque - wheelBrake * (wheel.angularSpeed > 0.0F ? 1.0F : -1.0F)) / 2.8F;
        wheel.angularSpeed = std::max(0.0F, wheel.angularSpeed + angularAcceleration * dt);
        const float rollingAngular = nextSpeed / kWheelRadius;
        wheel.angularSpeed += (rollingAngular - wheel.angularSpeed) * clamp(dt * (handbrake > 0.25F ? 1.0F : 4.0F), 0.0F, 1.0F);
        wheel.rotationRadians = std::fmod(wheel.rotationRadians + wheel.angularSpeed * dt, 2.0F * kPi);
        wheel.longitudinalSlip = (wheel.angularSpeed * kWheelRadius - nextSpeed) / std::max(nextSpeed, 1.0F);
    }

    vehicle_.steeringWheelRadians = -steering * 2.6F;
    vehicle_.speedKph = nextSpeed * 3.6F;
    shiftTransmission(wheelAngular);
    vehicle_.engineRpm = clamp(vehicle_.engineRpm, 850.0F, 6200.0F);

    const float driftAngle = std::abs(vehicle_.slipAngleRadians) * 180.0F / kPi;
    if (nextSpeed > 8.0F && driftAngle > 8.0F) driftScore_ += driftAngle * nextSpeed * dt * 0.08F;
    updateTraffic(dt);
    resolveCollisions();

    const float roadHalf = road_.widthMetres * 0.5F;
    if (std::abs(vehicle_.position[0]) > roadHalf + road_.shoulderWidthMetres) {
        vehicle_.crashed = true;
        vehicle_.damage = std::min(1.0F, vehicle_.damage + 0.65F);
    }
}

void DriftSimulation::updateTraffic(float dt) noexcept {
    for (auto& car : traffic_) {
        if (!car.active) continue;
        car.z += car.speed * dt;
        if (car.z > vehicle_.position[2] + 110.0F) {
            car.z = vehicle_.position[2] - 260.0F - static_cast<float>(car.id % 5) * 18.0F;
            car.x = (static_cast<float>(car.id % 4) - 1.5F) * road_.laneWidthMetres;
        }
    }
}

void DriftSimulation::resolveCollisions() noexcept {
    for (const auto& car : traffic_) {
        if (!car.active) continue;
        const float dx = vehicle_.position[0] - car.x;
        const float dz = vehicle_.position[2] - car.z;
        if (std::abs(dx) < car.halfWidth + 1.12F && std::abs(dz) < car.halfLength + 2.75F) {
            vehicle_.crashed = true;
            vehicle_.damage = std::min(1.0F, vehicle_.damage + 0.45F);
            vehicle_.velocity = {0.0F, 0.0F, 0.0F};
            vehicle_.speedKph = 0.0F;
            return;
        }
    }
}

void DriftSimulation::setTraffic(std::size_t index, const TrafficVehicle& vehicle) noexcept {
    if (index < traffic_.size()) traffic_[index] = vehicle;
}

void DriftSimulation::spawnTraffic() noexcept {
    for (std::size_t i = 0; i < 10; ++i) {
        auto& car = traffic_[i];
        car.id = nextTrafficId_++;
        car.active = true;
        car.x = (static_cast<float>(i % 4) - 1.5F) * road_.laneWidthMetres;
        car.z = -90.0F - static_cast<float>(i) * 65.0F;
        car.speed = 9.0F + static_cast<float>(i % 5) * 2.4F;
    }
}

SimulationTelemetry DriftSimulation::telemetry() const noexcept {
    SimulationTelemetry t;
    t.speedKph = vehicle_.speedKph;
    t.rpm = vehicle_.engineRpm;
    t.gear = vehicle_.gear;
    t.driftAngleDegrees = std::abs(vehicle_.slipAngleRadians) * 180.0F / kPi;
    t.driftScore = driftScore_;
    t.collision = vehicle_.crashed;
    t.rearViewPosition = {vehicle_.position[0], vehicle_.position[1] + 1.25F, vehicle_.position[2] + 0.8F};
    t.rearViewHeading = wrapAngle(vehicle_.headingRadians + kPi);
    t.minimapPlayer = {vehicle_.position[0], vehicle_.position[2]};
    for (const auto& car : traffic_) {
        if (!car.active || t.trafficCount >= kTrafficCapacity) continue;
        t.minimapTraffic[t.trafficCount++] = {car.x, car.z};
    }
    return t;
}

} // namespace shohin
