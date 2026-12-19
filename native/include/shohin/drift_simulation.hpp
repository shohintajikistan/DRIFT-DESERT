#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace shohin {

constexpr std::size_t kWheelCount = 4;
constexpr std::size_t kTrafficCapacity = 24;

struct InputState {
    float steering = 0.0F;   // -1..1, left..right
    float throttle = 0.0F;   // 0..1
    float brake = 0.0F;      // 0..1
    float handbrake = 0.0F;  // 0..1
};

struct WheelState {
    float angularSpeed = 0.0F;
    float rotationRadians = 0.0F;
    float suspensionLength = 0.22F;
    float suspensionVelocity = 0.0F;
    float steerRadians = 0.0F;
    float normalLoadNewtons = 0.0F;
    float longitudinalSlip = 0.0F;
};

struct VehicleState {
    std::array<float, 3> position{0.0F, 0.0F, 0.0F};
    std::array<float, 3> velocity{0.0F, 0.0F, 0.0F};
    std::array<WheelState, kWheelCount> wheels{};
    float headingRadians = 0.0F;
    float yawRate = 0.0F;
    float slipAngleRadians = 0.0F;
    float engineRpm = 850.0F;
    float engineTorqueNm = 0.0F;
    float speedKph = 0.0F;
    float steeringWheelRadians = 0.0F;
    float suspensionHeave = 0.0F;
    float damage = 0.0F;
    std::uint8_t gear = 1;
    bool crashed = false;
};

struct TrafficVehicle {
    std::uint32_t id = 0;
    float x = 0.0F;
    float z = -80.0F;
    float speed = 12.0F;
    float headingRadians = 0.0F;
    float halfWidth = 0.95F;
    float halfLength = 2.3F;
    bool active = false;
};

struct RoadState {
    float widthMetres = 18.0F;
    float lengthMetres = 12000.0F;
    float shoulderWidthMetres = 3.0F;
    float laneWidthMetres = 3.6F;
};

struct SimulationTelemetry {
    float speedKph = 0.0F;
    float rpm = 850.0F;
    std::uint8_t gear = 1;
    float driftAngleDegrees = 0.0F;
    float driftScore = 0.0F;
    bool collision = false;
    std::array<float, 3> rearViewPosition{};
    float rearViewHeading = 0.0F;
    std::array<float, 2> minimapPlayer{};
    std::array<std::array<float, 2>, kTrafficCapacity> minimapTraffic{};
    std::size_t trafficCount = 0;
};

class DriftSimulation {
public:
    DriftSimulation() noexcept;
    void reset() noexcept;
    void step(const InputState& input, float deltaSeconds) noexcept;
    void setTraffic(std::size_t index, const TrafficVehicle& vehicle) noexcept;
    void spawnTraffic() noexcept;
    [[nodiscard]] const VehicleState& vehicle() const noexcept { return vehicle_; }
    [[nodiscard]] const RoadState& road() const noexcept { return road_; }
    [[nodiscard]] const std::array<TrafficVehicle, kTrafficCapacity>& traffic() const noexcept { return traffic_; }
    [[nodiscard]] SimulationTelemetry telemetry() const noexcept;

private:
    void updateTraffic(float dt) noexcept;
    void resolveCollisions() noexcept;
    void updateSuspension(float dt, float speed, float steering) noexcept;
    [[nodiscard]] float engineTorque(float rpm) const noexcept;
    void shiftTransmission(float wheelSpeed) noexcept;

    VehicleState vehicle_{};
    RoadState road_{};
    std::array<TrafficVehicle, kTrafficCapacity> traffic_{};
    float driftScore_ = 0.0F;
    std::uint32_t nextTrafficId_ = 1;
};

} // namespace shohin
