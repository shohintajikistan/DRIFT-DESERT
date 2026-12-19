#include "shohin/filament_renderer.hpp"
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <cstdint>
#include <memory>
#include <vector>
namespace {
struct AndroidRenderer {
 ANativeWindow* window=nullptr;
 shohin::FilamentRenderer renderer;
};
}
extern "C" JNIEXPORT jlong JNICALL
Java_com_shohin_drift_MainActivity_nativeCreate(JNIEnv* env,jobject,jobject surface,jobject assetManager){
 auto app=std::make_unique<AndroidRenderer>();
 app->window=ANativeWindow_fromSurface(env,surface);
 if(!app->window)return 0;
 AAssetManager* assets=AAssetManager_fromJava(env,assetManager);
 if(!assets){ANativeWindow_release(app->window);return 0;}
 AAsset* asset=AAssetManager_open(assets,"test_scene.filamat",AASSET_MODE_BUFFER);
 if(!asset){ANativeWindow_release(app->window);return 0;}
 const auto length=AAsset_getLength(asset);
 std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
 const int read=AAsset_read(asset,bytes.data(),bytes.size());
 AAsset_close(asset);
 if(read<=0||!app->renderer.initialize(app->window,bytes.data(),bytes.size())){
  ANativeWindow_release(app->window);return 0;
 }
 return reinterpret_cast<jlong>(app.release());
}
extern "C" JNIEXPORT void JNICALL
Java_com_shohin_drift_MainActivity_nativeResize(JNIEnv*,jobject,jlong handle,jint width,jint height){
 auto* app=reinterpret_cast<AndroidRenderer*>(handle);
 if(app)app->renderer.resize(static_cast<std::uint32_t>(width),static_cast<std::uint32_t>(height));
}
extern "C" JNIEXPORT void JNICALL
Java_com_shohin_drift_MainActivity_nativeFrame(JNIEnv*,jobject,jlong handle){
 auto* app=reinterpret_cast<AndroidRenderer*>(handle);if(app)app->renderer.renderFrame();
}
extern "C" JNIEXPORT void JNICALL
Java_com_shohin_drift_MainActivity_nativeDestroy(JNIEnv*,jobject,jlong handle){
 auto* app=reinterpret_cast<AndroidRenderer*>(handle);if(!app)return;
 app->renderer.shutdown();if(app->window)ANativeWindow_release(app->window);delete app;
}
