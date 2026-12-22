/*
 * BobWeaver / YADIF deinterlacing — OpenGL ES 3.0 fragment shader version for AKARIN Android
 *
 * GLSL port of the bwdif filter (same computation as the iOS bwdif.c tsp_bwdif_rows) and of the
 * yadif filter_line, both derived from FFmpeg libavfilter:
 *   vf_bwdif.c  Copyright (C) 2016 Thomas Mundt
 *     Based on YADIF (Yet Another Deinterlacing Filter)
 *       Copyright (C) 2006-2011 Michael Niedermayer, 2010 James Darnley
 *     With use of Weston 3 Field Deinterlacing Filter algorithm
 *       Copyright (C) 2012 British Broadcasting Corporation, All Rights Reserved
 *       Author of de-interlace algorithm: Jim Easterbrook for BBC R&D
 *       Based on the process described by Martin Weston for BBC R&D
 *   vf_yadif.c  Copyright (C) 2006-2011 Michael Niedermayer, 2010 James Darnley
 *
 * This file is free software; you can redistribute it and/or modify it under the terms of
 * the GNU Lesser General Public License as published by the Free Software Foundation;
 * either version 2.1 of the License, or (at your option) any later version.
 *
 * This file is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * 셰이더 원문은 LGPL 파생물이라 이 별도 동적 라이브러리(libakarin_bwdif.so) 안에만 두고,
 * 앱은 JNI 로 문자열을 받아 실행 중에 컴파일한다 (iOS bwdif_metal.mm 과 같은 방식).
 *
 * 입력: 위·지금·다음 프레임 RGBA8 텍스처 (텍스처 0번 줄 = 영상 맨 위 줄). 출력: 한 필드를 채운 프레임.
 * uParity 와 같은 홀짝의 줄은 지금 프레임을 그대로 쓰고, 나머지 줄을 보간한다.
 * uFieldParity = parity ^ tff (FFmpeg bwdif 와 같다).
 */

#include <jni.h>

#define GLSL_HEADER                                                                                 \
    "#version 300 es\n"                                                                             \
    "precision highp float;\n"                                                                      \
    "precision highp int;\n"                                                                        \
    "precision highp sampler2D;\n"                                                                  \
    "uniform sampler2D uPrev;\n"                                                                    \
    "uniform sampler2D uCur;\n"                                                                     \
    "uniform sampler2D uNext;\n"                                                                    \
    "uniform int uRows;\n"                                                                          \
    "uniform int uParity;\n"                                                                        \
    "uniform int uFieldParity;\n"                                                                   \
    "out vec4 oColor;\n"                                                                            \
    "ivec3 ld(sampler2D t, int x, int y) { return ivec3(texelFetch(t, ivec2(x, y), 0).rgb * 255.0 + 0.5); }\n" \
    "ivec3 sel(ivec3 a, ivec3 b, bvec3 c) { return ivec3(c.x ? b.x : a.x, c.y ? b.y : a.y, c.z ? b.z : a.z); }\n" \
    "vec4 outc(ivec3 v) { return vec4(vec3(clamp(v, 0, 255)) / 255.0, 1.0); }\n"

static const char *kBwdifShader =
    GLSL_HEADER
    "void main() {\n"
    "    int x = int(gl_FragCoord.x), y = int(gl_FragCoord.y), h = uRows;\n"
    "    if (y >= h || ((y ^ uParity) & 1) == 0) { oColor = texelFetch(uCur, ivec2(x, y), 0); return; }\n"
    "    bool par = uFieldParity != 0;\n"
    "    ivec3 result;\n"
    "    if (y < 4 || y + 5 > h) {\n"
    "        int ym = y > 0 ? y - 1 : y + 1;\n"
    "        int yp = (y + 1) < h ? y + 1 : y - 1;\n"
    "        bool spat = !(y < 2 || y + 3 > h);\n"
    "        ivec3 c = ld(uCur, x, ym), e = ld(uCur, x, yp);\n"
    "        ivec3 p2 = par ? ld(uPrev, x, y) : ld(uCur, x, y);\n"
    "        ivec3 n2 = par ? ld(uCur, x, y) : ld(uNext, x, y);\n"
    "        ivec3 d = (p2 + n2) >> 1;\n"
    "        ivec3 td0 = abs(p2 - n2);\n"
    "        ivec3 td1 = (abs(ld(uPrev, x, ym) - c) + abs(ld(uPrev, x, yp) - e)) >> 1;\n"
    "        ivec3 td2 = (abs(ld(uNext, x, ym) - c) + abs(ld(uNext, x, yp) - e)) >> 1;\n"
    "        ivec3 diff = max(max(td0 >> 1, td1), td2);\n"
    "        bvec3 still = equal(diff, ivec3(0));\n"
    "        if (spat) {\n"
    "            ivec3 b = (((par ? ld(uPrev, x, y - 2) : ld(uCur, x, y - 2))\n"
    "                      + (par ? ld(uCur, x, y - 2) : ld(uNext, x, y - 2))) >> 1) - c;\n"
    "            ivec3 f = (((par ? ld(uPrev, x, y + 2) : ld(uCur, x, y + 2))\n"
    "                      + (par ? ld(uCur, x, y + 2) : ld(uNext, x, y + 2))) >> 1) - e;\n"
    "            ivec3 dc = d - c, de = d - e;\n"
    "            ivec3 mx = max(max(de, dc), min(b, f));\n"
    "            ivec3 mn = min(min(de, dc), max(b, f));\n"
    "            diff = max(max(diff, mn), -mx);\n"
    "        }\n"
    "        ivec3 interpol = (c + e) >> 1;\n"
    "        interpol = min(interpol, d + diff);\n"
    "        interpol = max(interpol, d - diff);\n"
    "        result = sel(clamp(interpol, 0, 255), d, still);\n"
    "    } else {\n"
    "        ivec3 c = ld(uCur, x, y - 1), e = ld(uCur, x, y + 1);\n"
    "        ivec3 p2 = par ? ld(uPrev, x, y) : ld(uCur, x, y);\n"
    "        ivec3 n2 = par ? ld(uCur, x, y) : ld(uNext, x, y);\n"
    "        ivec3 d = (p2 + n2) >> 1;\n"
    "        ivec3 td0 = abs(p2 - n2);\n"
    "        ivec3 td1 = (abs(ld(uPrev, x, y - 1) - c) + abs(ld(uPrev, x, y + 1) - e)) >> 1;\n"
    "        ivec3 td2 = (abs(ld(uNext, x, y - 1) - c) + abs(ld(uNext, x, y + 1) - e)) >> 1;\n"
    "        ivec3 diff0 = max(max(td0 >> 1, td1), td2);\n"
    "        bvec3 still = equal(diff0, ivec3(0));\n"
    "        if (all(still)) { oColor = outc(d); return; }\n"
    "        ivec3 a2p = par ? ld(uPrev, x, y - 2) : ld(uCur, x, y - 2);\n"
    "        ivec3 a2n = par ? ld(uCur, x, y - 2) : ld(uNext, x, y - 2);\n"
    "        ivec3 b2p = par ? ld(uPrev, x, y + 2) : ld(uCur, x, y + 2);\n"
    "        ivec3 b2n = par ? ld(uCur, x, y + 2) : ld(uNext, x, y + 2);\n"
    "        ivec3 above2 = a2p + a2n, below2 = b2p + b2n;\n"
    "        ivec3 b = (above2 >> 1) - c, f = (below2 >> 1) - e;\n"
    "        ivec3 dc = d - c, de = d - e;\n"
    "        ivec3 mx = max(max(de, dc), min(b, f));\n"
    "        ivec3 mn = min(min(de, dc), max(b, f));\n"
    "        ivec3 diff = max(max(diff0, mn), -mx);\n"
    "        ivec3 cur3 = ld(uCur, x, y - 3) + ld(uCur, x, y + 3);\n"
    "        ivec3 far4 = (par ? ld(uPrev, x, y - 4) : ld(uCur, x, y - 4))\n"
    "                   + (par ? ld(uCur, x, y - 4) : ld(uNext, x, y - 4))\n"
    "                   + (par ? ld(uPrev, x, y + 4) : ld(uCur, x, y + 4))\n"
    "                   + (par ? ld(uCur, x, y + 4) : ld(uNext, x, y + 4));\n"
    "        ivec3 high = (((5570 * (p2 + n2) - 3801 * (above2 + below2) + 1016 * far4) >> 2)\n"
    "                     + 4309 * (c + e) - 213 * cur3) >> 13;\n"
    "        ivec3 spatial = (5077 * (c + e) - 981 * cur3) >> 13;\n"
    "        ivec3 interpol = sel(spatial, high, greaterThan(abs(c - e), td0));\n"
    "        interpol = min(interpol, d + diff);\n"
    "        interpol = max(interpol, d - diff);\n"
    "        result = sel(clamp(interpol, 0, 255), d, still);\n"
    "    }\n"
    "    oColor = outc(result);\n"
    "}\n";

/* yadif filter_line (mode 0: 시간·공간 점검 모두). 위아래 가장자리 줄은 같은 필드의 줄로 되접는다. */
static const char *kYadifShader =
    GLSL_HEADER
    "int W;\n"
    "ivec3 at(sampler2D t, int x, int y) { return ld(t, clamp(x, 0, W - 1), y); }\n"
    "void main() {\n"
    "    W = textureSize(uCur, 0).x;\n"
    "    int x = int(gl_FragCoord.x), y = int(gl_FragCoord.y), h = uRows;\n"
    "    if (y >= h || ((y ^ uParity) & 1) == 0) { oColor = texelFetch(uCur, ivec2(x, y), 0); return; }\n"
    "    bool par = uFieldParity != 0;\n"
    "    int ym = y > 0 ? y - 1 : y + 1;\n"
    "    int yp = (y + 1) < h ? y + 1 : y - 1;\n"
    "    int ym2 = y - 2 >= 0 ? y - 2 : y;\n"
    "    int yp2 = y + 2 < h ? y + 2 : y;\n"
    "    ivec3 c = at(uCur, x, ym), e = at(uCur, x, yp);\n"
    "    ivec3 p2 = par ? at(uPrev, x, y) : at(uCur, x, y);\n"
    "    ivec3 n2 = par ? at(uCur, x, y) : at(uNext, x, y);\n"
    "    ivec3 d = (p2 + n2) >> 1;\n"
    "    ivec3 td0 = abs(p2 - n2);\n"
    "    ivec3 td1 = (abs(at(uPrev, x, ym) - c) + abs(at(uPrev, x, yp) - e)) >> 1;\n"
    "    ivec3 td2 = (abs(at(uNext, x, ym) - c) + abs(at(uNext, x, yp) - e)) >> 1;\n"
    "    ivec3 diff = max(max(td0 >> 1, td1), td2);\n"
    "    ivec3 pred = (c + e) >> 1;\n"
    "    ivec3 score = abs(at(uCur, x - 1, ym) - at(uCur, x - 1, yp)) + abs(c - e)\n"
    "                + abs(at(uCur, x + 1, ym) - at(uCur, x + 1, yp)) - 1;\n"
    "    for (int side = -1; side <= 1; side += 2) {\n"
    "        for (int k = 1; k <= 2; k++) {\n"
    "            int j = side * k;\n"
    "            ivec3 s = abs(at(uCur, x - 1 + j, ym) - at(uCur, x - 1 - j, yp))\n"
    "                    + abs(at(uCur, x + j, ym) - at(uCur, x - j, yp))\n"
    "                    + abs(at(uCur, x + 1 + j, ym) - at(uCur, x + 1 - j, yp));\n"
    "            bvec3 better = lessThan(s, score);\n"
    "            score = sel(score, s, better);\n"
    "            pred = sel(pred, (at(uCur, x + j, ym) + at(uCur, x - j, yp)) >> 1, better);\n"
    "            if (!any(better)) break;\n"
    "        }\n"
    "    }\n"
    "    ivec3 b = (((par ? at(uPrev, x, ym2) : at(uCur, x, ym2)) + (par ? at(uCur, x, ym2) : at(uNext, x, ym2))) >> 1);\n"
    "    ivec3 f = (((par ? at(uPrev, x, yp2) : at(uCur, x, yp2)) + (par ? at(uCur, x, yp2) : at(uNext, x, yp2))) >> 1);\n"
    "    ivec3 mx = max(max(d - e, d - c), min(b - c, f - e));\n"
    "    ivec3 mn = min(min(d - e, d - c), max(b - c, f - e));\n"
    "    diff = max(max(diff, mn), -mx);\n"
    "    pred = min(pred, d + diff);\n"
    "    pred = max(pred, d - diff);\n"
    "    oColor = outc(pred);\n"
    "}\n";

/** which: 0 = bwdif, 1 = yadif. 그 밖은 null. */
JNIEXPORT jstring JNICALL
Java_io_github_rjs2523_akarin_core_player_BwdifNative_nativeGlShader(JNIEnv *env, jobject thiz, jint which) {
    (void) thiz;
    switch (which) {
        case 0: return (*env)->NewStringUTF(env, kBwdifShader);
        case 1: return (*env)->NewStringUTF(env, kYadifShader);
        default: return NULL;
    }
}
