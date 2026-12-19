#include "shohin/vehicle_state.hpp"

#include <algorithm>
#include <cmath>

namespace shohin {
namespace {
constexpr float kMaxDelta = 0.05F;
constexpr float kWheelbaseMetres = 3.0F;
constexpr float kMaxSteerRadians = 0.48F;
constexpr float kMaxSpeedMetresPerSecond = 55.0F;
constexpr float kPi = 3.14159265358979323846F;

float clamp(float value, float low, float high) noexcept {
    return std::clamp(value, low, high);
}
} // namespace

void VehicleModel::reset() noexcept {
    state_ = VehicleState{};
}

void VehicleModel::step(const VehicleInput& rawInput, float deltaSeconds) noexcept {
    if (state_.crashed) return;

    const float dt = clamp(deltaSeconds, 0.0F, kMaxDelta);
    if (dt <= 0.0F) return;

    const float throttle = clamp(rawInput.throttle, 0.0F, 1.0F);
    const float brake = clamp(rawInput.brake, 0.0F, 1.0F);
    const float steer = clamp(rawInput.steering, -1.0F, 1.0F);
    const float handbrake = clamp(rawInput.handbrake, 0.0F, 1.0F);

    const float forwardSpeed = std::sqrt(
        state_.velocity[0] * state_.velocity[0] +
        state_.velocity[2] * state_.velocity[2]);

    // Initial longitudinal model. Tire forces, load transfer, suspension and
    // drivetrain coupling are intentionally separate follow-up physics tasks.
    const float engineAcceleration = throttle * 6.8F;
    const float aerodynamicDrag = 0.0009F * forwardSpeed * forwardSpeed;
    const float rollingResistance = forwardSpeed > 0.1F ? 0.16F : 0.0F;
    const float deceleration = brake * 13.5F;
    const float acceleration = engineAcceleration - aerodynamicDrag -
                               rollingResistance - deceleration;
    const float nextSpeed = clamp(forwardSpeed + acceleration * dt,
                                  0.0F, kMaxSpeedMetresPerSecond);

    const float steeringAngle = steer * kMaxSteerRadians /
                                (1.0F + forwardSpeed * 0.035F);
    const float gripScale = handbrake > 0.5F ? 0.72F : 1.0F;
    const float targetYawRate = -(nextSpeed / kWheelbaseMetres) *
                                std::tan(steeringAngle) * gripScale;

    state_.yawRate += (targetYawRate - state_.yawRate) *
                      (1.0F - std::exp(-dt * 5.5F));
    state_.headingRadians += state_.yawRate * dt;

    const float targetSlip = handbrake > 0.5F
        ? -steer * 0.28F * clamp(nextSpeed / 8.0F, 0.0F, 1.0F)
        : -steer * 0.025F * clamp(nextSpeed / 8.0F, 0.0F, 1.0F);
    state_.slipAngleRadians += (targetSlip - state_.slipAngleRadians) *
                               (1.0F - std::exp(-dt * 3.8F));

    const float travelHeading = state_.headingRadians + state_.slipAngleRadians;
    state_.velocity[0] = -std::sin(travelHeading) * nextSpeed;
    state_.velocity[2] = -std::cos(travelHeading) * nextSpeed;
    state_.position[0] += state_.velocity[0] * dt;
    state_.position[2] += state_.velocity[2] * dt;

    // Temporary RPM estimate; a torque curve and transmission model will replace it.
    state_.engineRpm = 850.0F + throttle * (5600.0F * clamp(nextSpeed / 45.0F, 0.0F, 1.0F));
    state_.wheelSpeedRadiansPerSecond = nextSpeed / 0.38F;
    (void)kPi;
}

} // namespace shohin
