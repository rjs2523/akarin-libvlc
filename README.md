# libVLC for Android without GPL components

This repository holds the source changes and build scripts for the `libvlc.so` used by the AKARIN app for Android.
It is libVLC 3.0.x for Android (`org.videolan.android:libvlc-all:3.6.5`) rebuilt without GPL components.
It is not an official VideoLAN project. VLC is a trademark of VideoLAN.

[한국어](#한국어)

## Source code

| Part | Source |
| --- | --- |
| libvlcjni | <https://code.videolan.org/videolan/libvlcjni>, commit `965e8648717076654f463ae64ee1d008d7ff282d` + `patches/libvlcjni.patch` |
| VLC | <https://code.videolan.org/videolan/vlc>, commit `c9dde25a62c4612d71250c4eb845154e0ea9e13e` + the patches in `libvlcjni/libvlc/patches` + `patches/vlc.patch` |
| FFmpeg 4.4.5, GnuTLS, live555 and other libraries | Downloaded and checksum-verified by VLC's `contrib` system during the build. Versions and URLs are in `vlc/contrib/src` |

`libvlcjni.so`, `libc++_shared.so` and the Java classes come unchanged from the official AAR.

## Changes

- FFmpeg is configured with `--disable-gpl`. x264, x265 and postproc are not included.
- GPL-licensed VLC modules, lua, realrtsp and zvbi are left out (see `patches/libvlcjni.patch`).
- `yadif.h` is replaced with a version based on FFmpeg's LGPL `vf_yadif.c`.
- A new LGPL module, `mediacodec_enc`, encodes H.264 with the device's hardware encoder. The Chromecast output uses it.

## Build (Linux, tested on Ubuntu 24.04)

The scripts use the fixed folder `~/akarin-libvlc`.

```sh
mkdir -p ~/akarin-libvlc && cd ~/akarin-libvlc
# Unpack android-ndk-r28c (64-bit) and android-ndk-r21e (32-bit) here, and copy this repository's files here.
git clone https://code.videolan.org/videolan/libvlcjni.git
cd libvlcjni && git checkout 965e8648717076654f463ae64ee1d008d7ff282d && git apply ../patches/libvlcjni.patch
git clone https://code.videolan.org/videolan/vlc.git
cd vlc && git checkout c9dde25a62c4612d71250c4eb845154e0ea9e13e
for p in ../libvlc/patches/*.patch; do git apply --index "$p"; done
git apply --index ../../patches/vlc.patch
git -c user.name=build -c user.email=build@localhost commit -qm "AKARIN patches"
cd ../.. && mkdir -p out/arm64-v8a out/x86_64 out/armeabi-v7a && chmod +x *.sh && ./all.sh
```

The results are `out/<abi>/libvlc.so`. `audit.py` checks the license headers of the sources that were linked in.
`make-aar.py <official AAR> out <version>` puts them into an AAR.

To use a modified `libvlc.so` in the app, replace `lib/<abi>/libvlc.so` in the APK, then align and sign the APK again with your own key.

## bwdif deinterlacer (`libakarin_bwdif.so`)

`bwdif/` holds the complete source of the app's separate `libakarin_bwdif.so`: GLSL ports of FFmpeg's `vf_bwdif.c` and `vf_yadif.c`.
It is under the GNU LGPL version 2.1 or later (`COPYING.LGPL-2.1.txt`), and the original copyright notices are kept in the file. It is not part of libVLC.

```sh
cmake -S bwdif -B out/bwdif -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DCMAKE_BUILD_TYPE=Release
cmake --build out/bwdif
```

The app uses NDK 27.3.13750724.

## License

The library as a whole is under the GNU LGPL version 3 (it includes GMP, Nettle and live555).
The changes to VLC and FFmpeg-derived code are under the LGPL version 2.1 or later, like the original files.
See `COPYING.LGPL-3.0.txt`, `COPYING.GPL-3.0.txt` (referenced by LGPLv3) and `COPYING.LGPL-2.1.txt`.

---

## 한국어

AKARIN 안드로이드 앱이 쓰는 `libvlc.so`의 수정 소스와 빌드 스크립트입니다.
공식 `libvlc-all` 3.6.5와 같은 소스를 GPL 구성 요소 없이 다시 빌드했습니다. VideoLAN의 공식 프로젝트가 아닙니다.

- FFmpeg를 `--disable-gpl`로 빌드했고 x264, x265, postproc은 들어 있지 않습니다.
- GPL인 VLC 모듈과 lua, realrtsp, zvbi를 뺐습니다.
- `yadif.h`를 FFmpeg의 LGPL 코드를 바탕으로 바꿨습니다.
- 기기의 하드웨어 H.264 인코더를 쓰는 LGPL 모듈 `mediacodec_enc`를 추가했습니다.

`bwdif/`에는 앱의 별도 라이브러리 `libakarin_bwdif.so`(디인터레이스 셰이더)의 전체 소스가 있습니다. FFmpeg `vf_bwdif.c`와 `vf_yadif.c`의 파생물이며 LGPL 2.1 이상을 적용합니다.

빌드 방법과 원본 커밋은 위 영어 설명과 같습니다. 라이브러리 전체에는 LGPL 3.0을 적용합니다.
