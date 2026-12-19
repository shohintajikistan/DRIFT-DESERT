#include <cmath>
#include <algorithm>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
#else
#define API
#endif

namespace {
float speed = 0.0f;
float yaw = 0.0f;
float slip = 0.0f;
float lateral = 0.0f;
float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
float lerpf(float a, float b, float t) { return a + (b-a)*clampf(t,0.0f,1.0f); }
}

extern "C" {
API void shohin_reset() { speed=0.0f; yaw=0.0f; slip=0.0f; lateral=0.0f; }

API float shohin_step(float dt, float throttle, float brake, float steer,
                      float handbrake, float boost) {
    dt = clampf(dt, 0.0f, 0.05f);
    throttle = clampf(throttle,0.0f,1.0f);
    brake = clampf(brake,0.0f,1.0f);
    steer = clampf(steer,-1.0f,1.0f);
    const float accel = throttle * (boost > 0.5f ? 34.0f : 24.0f) - (speed > 0.0f ? 3.8f : 0.0f);
    speed = clampf(speed + accel*dt, 0.0f, 82.0f);
    if (brake > 0.0f) speed = std::max(0.0f, speed - 48.0f*brake*dt);
    if (throttle < 0.01f && brake < 0.01f) speed *= std::pow(0.985f,dt*60.0f);

    const float hand = handbrake > 0.5f ? 1.0f : 0.0f;
    yaw += steer * (0.10f + std::fabs(speed)*0.0032f) * (hand > 0.5f ? 1.8f : 1.0f) * dt;
    const float driftTarget = (hand > 0.5f && speed > 10.0f ? steer*0.78f : steer*0.10f)
                              * std::min(1.0f,speed/24.0f);
    slip = lerpf(slip,driftTarget,1.0f-std::exp(-dt*(hand > 0.5f ? 3.8f : 6.5f)));
    const float lateralTarget = (hand > 0.5f && speed > 12.0f ? steer*speed*0.58f : steer*speed*0.10f);
    lateral = lerpf(lateral,lateralTarget,1.0f-std::exp(-dt*(hand > 0.5f ? 2.8f : 4.8f)));
    lateral *= std::pow(0.985f,dt*60.0f);
    return speed;
}
API float shohin_speed() { return speed; }
API float shohin_yaw() { return yaw; }
API float shohin_slip() { return slip; }
API float shohin_lateral() { return lateral; }
}
