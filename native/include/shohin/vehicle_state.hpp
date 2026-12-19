#pragma once

#include <array>
#include <cstdint>

namespace shohin {

enum class Gear : std::uint8_t { Reverse, Neutral, First, Second, Third, Fourth, Fifth, Sixth };

struct VehicleInput {
    float steering = 0.0F;   // -1..1
    float throttle = 0.0F;   // 0..1
    float brake = 0.0F;      // 0..1
    float handbrake = 0.0F;  // 0..1
};

struct VehicleState {
    std::array<float, 3> position{0.0F, 0.0F, 0.0F};
    std::array<float, 3> velocity{0.0F, 0.0F, 0.0F};
    float headingRadians = 0.0F;
    float yawRate = 0.0F;
    float slipAngleRadians = 0.0F;
    float engineRpm = 850.0F;
    float wheelSpeedRadiansPerSecond = 0.0F;
    Gear gear = Gear::First;
    bool crashed = false;
};

class VehicleModel {
public:
    void reset() noexcept;
    void step(const VehicleInput& input, float deltaSeconds) noexcept;
    [[nodiscard]] const VehicleState& state() const noexcept { return state_; }

private:
    VehicleState state_{};
};

} // namespace shohin
