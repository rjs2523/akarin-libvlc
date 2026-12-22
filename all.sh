#!/bin/bash
# 세 아키텍처를 차례로 빌드해 out/ 에 모으고 GPL 이 섞였는지 검사한다.
cd "$(dirname "$0")"
b() { NDK=$4 ./build.sh $1 && cp libvlcjni/libvlc/jni/libs/$2/libvlc.so out/$2/ && python3 audit.py $3 out/$2/libvlc.so; }
b arm64 arm64-v8a aarch64-linux-android android-ndk-r28c
b x86_64 x86_64 x86_64-linux-android android-ndk-r28c
b arm armeabi-v7a arm-linux-androideabi android-ndk-r21e
