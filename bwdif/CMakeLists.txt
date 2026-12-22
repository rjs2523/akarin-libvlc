cmake_minimum_required(VERSION 3.22.1)
project(akarin_bwdif C)

# bwdif_gl.c holds the GLSL ports of FFmpeg libavfilter/vf_bwdif.c and vf_yadif.c (LGPL 2.1+) —
# the original copyright and license notices are kept verbatim in that file.
add_library(akarin_bwdif SHARED bwdif_gl.c)

target_compile_options(akarin_bwdif PRIVATE -O3)
# Android 15/16 16KB 페이지 크기 기기 호환을 위해 ELF LOAD 세그먼트를 16KB로 정렬한다.
target_link_options(akarin_bwdif PRIVATE "-Wl,-z,max-page-size=16384")
