#!/usr/bin/env python3
"""공식 libvlc-all AAR 에서 libvlc.so 만 GPL 없는 빌드로 바꿔 maven/ 에 넣는다.

사용: make-aar.py <공식 libvlc-all-3.6.5.aar> <새 libvlc.so 폴더(<abi>/libvlc.so)> <버전>
"""
import hashlib
import pathlib
import sys
import zipfile

src, libs, version = sys.argv[1], pathlib.Path(sys.argv[2]), sys.argv[3]
GROUP, NAME = "io.github.rjs2523.akarin", "libvlc-lgpl"
out = pathlib.Path(__file__).resolve().parent / "maven" / GROUP.replace(".", "/") / NAME / version
out.mkdir(parents=True, exist_ok=True)
abis = sorted(p.parent.name for p in libs.glob("*/libvlc.so"))
FORBIDDEN = (b"license: GPL", b"--enable-gpl", b"libx264 buffer")

aar = out / f"{NAME}-{version}.aar"
with zipfile.ZipFile(src) as zin, zipfile.ZipFile(aar, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as zout:
    for item in zin.infolist():
        name = item.filename
        # lua 스크립트(GPL)는 lua 모듈을 뺐으므로 쓰지 않는다.
        if name.endswith("/") or name.startswith("assets/lua/"):
            continue
        if name.startswith("jni/") and name.split("/")[1] not in abis:
            continue
        data = zin.read(item)
        if name.endswith("/libvlc.so"):
            data = (libs / name.split("/")[1] / "libvlc.so").read_bytes()
            for word in FORBIDDEN:
                assert word not in data, f"{name}: {word!r}"
        info = zipfile.ZipInfo(name, (1980, 2, 1, 0, 0, 0))
        info.compress_type = zipfile.ZIP_DEFLATED
        zout.writestr(info, data)

(out / f"{NAME}-{version}.pom").write_text(f"""<?xml version="1.0" encoding="UTF-8"?>
<project xmlns="http://maven.apache.org/POM/4.0.0">
  <modelVersion>4.0.0</modelVersion>
  <groupId>{GROUP}</groupId>
  <artifactId>{NAME}</artifactId>
  <version>{version}</version>
  <packaging>aar</packaging>
  <licenses><license><name>GNU Lesser General Public License, version 3</name></license></licenses>
  <dependencies>
    <dependency><groupId>androidx.annotation</groupId><artifactId>annotation</artifactId><version>1.7.1</version><scope>compile</scope></dependency>
    <dependency><groupId>androidx.legacy</groupId><artifactId>legacy-support-v4</artifactId><version>1.0.0</version><scope>compile</scope></dependency>
  </dependencies>
</project>
""", encoding="utf-8", newline="\n")
print(abis, aar.stat().st_size, hashlib.sha256(aar.read_bytes()).hexdigest())
