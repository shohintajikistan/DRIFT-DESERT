plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}
val filamentDist = providers.gradleProperty("filamentDistDir")
    .orElse(providers.environmentVariable("FILAMENT_DIST_DIR")).getOrElse("")
android {
    namespace = "com.shohin.drift"
    compileSdk = 37
    ndkVersion = "30.0.16248370"
    defaultConfig {
        applicationId = "com.shohin.drift"
        minSdk = 24
        targetSdk = 37
        versionCode = 1
        versionName = "0.1.0"
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                cppFlags += "-std=c++20"
                arguments += listOf("-DSHOHIN_ENABLE_FILAMENT=ON", "-DFILAMENT_DIST_DIR=$filamentDist", "-DBUILD_TESTING=OFF")
            }
        }
    }
    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.31.6"
        }
    }
}
