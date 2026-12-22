#!/bin/bash
# 사용: build.sh <abi>   (GPL 구성요소 없이 libvlc 빌드)
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
export ANDROID_NDK=$HOME/akarin-libvlc/${NDK:-android-ndk-r28c}
export MAKEFLAGS=-j28
cd $HOME/akarin-libvlc/libvlcjni
nice -n 10 ./buildsystem/compile-libvlc.sh -a "$1" --license l --release > $HOME/akarin-libvlc/build-$1.log 2>&1
echo "exit $?"
