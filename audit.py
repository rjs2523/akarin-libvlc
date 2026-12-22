#!/usr/bin/env python3
"""libvlc.so 에 실제로 들어간 소스의 라이선스 머리말을 검사한다. 사용: audit.py <tuple> <libvlc.so>"""
import sys,re,os,glob,subprocess
tup,so=sys.argv[1:3]
vlc=os.path.expanduser('~/akarin-libvlc/libvlcjni/vlc'); b=f'{vlc}/build-android-{tup}'
mods=set(re.findall(r'int vlc_entry__(\w+) ',open(f'{b}/ndk/libvlcjni-modules.c').read()))
print('모듈',len(mods))
def gpl(path):
    try: t=open(path,errors='replace').read(6000)
    except OSError: return False
    return 'General Public License' in t and not re.search(r'Lesser\s+(\*\s*)?General|Library General',t)
bad={}
nofind=[]
for m in sorted(mods):
    las=glob.glob(f'{b}/modules/**/.libs/lib{m}_plugin.a',recursive=True)
    if not las: nofind.append(m); continue
    objs=subprocess.run(['ar','t',las[0]],capture_output=True,text=True).stdout.split()
    for o in objs:
        base=o[:-2]
        for dep in glob.glob(f'{b}/modules/**/.deps/{glob.escape(base)}.Plo',recursive=True):
            for f in re.findall(r'(\S+\.(?:c|h|cpp|hpp|S))\b',open(dep).read()):
                p=os.path.normpath(os.path.join(b,'modules',f)) if not f.startswith('/') else f
                if '/contrib/aarch64' in p or '/contrib/x86' in p or 'android-ndk' in p: continue
                if gpl(p): bad.setdefault(m,set()).add(os.path.relpath(p,vlc))
for d in ('src','lib','compat'):
    for dep in glob.glob(f'{b}/{d}/**/.deps/*.Plo',recursive=True):
        for f in re.findall(r'(\S+\.(?:c|h|cpp))\b',open(dep).read()):
            p=os.path.normpath(os.path.join(b,d,f))
            if gpl(p): bad.setdefault(d,set()).add(os.path.relpath(p,vlc))
print('GPL 소스:',{k:sorted(v) for k,v in bad.items()} or '없음','/ 못 찾은 모듈',nofind)
data=open(so,'rb').read()
for k in (b'x264 - core',b'x265 [info]',b'--enable-gpl',b'license: GPL',b'libpostproc',b'libdvdcss',b'dvdnav'):
    print(f'{k.decode():16}',data.count(k))
print(set(re.findall(rb'lib\w+ license: [ -~]+',data)))
