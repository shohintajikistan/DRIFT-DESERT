#include <algorithm>
#include <cmath>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
#else
#define API
#endif
namespace {
float speed=0.0f,yaw=0.0f,slip=0.0f,lateral=0.0f,yawRate=0.0f;
constexpr float wheelbase=2.65f,maxSteerAngle=0.48f;
float clampf(float v,float lo,float hi){return std::max(lo,std::min(hi,v));}
float lerpf(float a,float b,float t){return a+(b-a)*clampf(t,0.0f,1.0f);}
}
extern "C" {
API void shohin_reset(){speed=0;yaw=0;slip=0;lateral=0;yawRate=0;}
API float shohin_step(float dt,float throttle,float brake,float steer,float handbrake,float boost){
 dt=clampf(dt,0,.05f);throttle=clampf(throttle,0,1);brake=clampf(brake,0,1);steer=clampf(steer,-1,1);
 const bool hand=handbrake>.5f;
 const float engineForce=throttle*(boost>.5f?11.0f:8.0f);
 const float drag=.0015f*speed*speed,rolling=speed>.15f?.18f:0.0f;
 float acceleration=engineForce-drag-rolling-16.0f*brake;
 speed=clampf(speed+acceleration*dt,0,72);
 if(speed<.025f&&throttle<.01f)speed=0;
 const float steerAngle=steer*maxSteerAngle/(1.0f+speed*0.035f);
 const float speedFactor=clampf(speed/7.0f,0,1);
 const float rearGrip=hand?.38f:1.0f;
 const float yawLimit=9.81f*(hand?1.65f:1.15f)/std::max(speed,4.0f);\n const float yawTarget=clampf(-(speed/wheelbase)*std::tan(steerAngle)*(hand?1.30f:1.0f),-yawLimit,yawLimit);
 yawRate=lerpf(yawRate,yawTarget,1.0f-std::exp(-dt*(hand?5.0f:8.5f)));
 yaw+=yawRate*dt;
 const float betaTarget=(hand&&speed>7.0f)?-steer*.40f*speedFactor:-steer*.045f*speedFactor*rearGrip;
 slip=lerpf(slip,betaTarget,1.0f-std::exp(-dt*(hand?2.7f:4.2f)));
 const float lateralTarget=speed*std::sin(slip);
 lateral=lerpf(lateral,lateralTarget,1.0f-std::exp(-dt*(hand?3.0f:5.5f)));
 if(speed<.5f){slip=lerpf(slip,0,dt*4);lateral=lerpf(lateral,0,dt*5);yawRate=lerpf(yawRate,0,dt*5);}
 return speed;
}
API float shohin_speed(){return speed;}
API float shohin_yaw(){return yaw;}
API float shohin_slip(){return slip;}
API float shohin_lateral(){return lateral;}
}