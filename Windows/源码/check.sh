#!/bin/sh
set -eu
mkdir -p out
python3 embed.py
gcc -std=c11 -O2 -ffreestanding -fshort-wchar -ffunction-sections -fdata-sections tests.c -Wl,--gc-sections -o out/tests
out/tests
echo "Core tests passed"
python3 build.py
python3 - <<'PY'
from pathlib import Path
import struct
app,setup=[Path(p).read_bytes() for p in ['AIHub-054.exe','AIHub-054-Setup.exe']]
assert app in setup
for d in app,setup:
 offset=struct.unpack_from('<I',d,60)[0]
 assert d[offset:offset+6]==b'PE\0\0\x64\x86'
 assert struct.unpack_from('<H',d,offset+24+68)[0]==2
 assert struct.unpack_from('<H',d,offset+24+70)[0]&0x160==0x160
 assert b'kernel32.dll' in d and b'user32.dll' in d
 assert 'deepseek'.encode('utf-16le') not in d.lower()
print('Both Windows x64 GUI binaries verified, installer payload matches')
PY
python3 - <<'PY'
from pathlib import Path
import struct
ico=Path('AIHub.ico').read_bytes()
for name in ('AIHub-054.exe','AIHub-054-Setup.exe'):
    data=Path(name).read_bytes()
    pe=struct.unpack_from('<I',data,60)[0]
    assert struct.unpack_from('<I',data,pe+24+112+16)[0]
    assert b'SHBrowseForFolderW' in data
    for i in range(9):
        n,k=struct.unpack_from('<II',ico,6+i*16+8)
        assert ico[k:k+n] in data
print('9 icon sizes, PE resources and folder picker imports OK')
PY
python3 - <<'PY'
from pathlib import Path
src=Path('preview.inc').read_text().replace(' ','')
assert 'GetDC(0)' not in src and 'GetDC(win)' in src and 'PrintWindow(win,dest,2)' in src
assert 'PrintWindow(child,d,2)' in src and '0x40cc0020' not in src
assert 'PrintWindow'.encode() in Path('AIHub-054.exe').read_bytes()
print("App-only screenshot source checks OK")
PY
python3 - <<'PY'
from pathlib import Path
app=Path('AIHub-054.exe').read_bytes()
for p in ('studio.html','配色方案生成器最终版.html','工作量计算器.html','达芬奇补丁还原.bat'):
    assert Path(p).read_bytes() in app
assert 'AI聚合工作台'.encode('utf-16le') in app
print('Embedded tool assets verified')
PY
python3 - <<'PY'
from pathlib import Path
app=Path('AIHub-054.exe').read_bytes()
for symbol in (b'SHGetKnownFolderPath',b'ImmAssociateContextEx',b'SetWindowLongPtrW',b'SetDefaultDllDirectories',b'GetKeyboardLayout',b'GetSystemDirectoryW'):
    assert symbol in app
assert 'Chrome 固定分屏'.encode('utf-16le') in app
print('Input mode and Windows imports verified')
PY
python3 - <<'PY'
from pathlib import Path
s=Path('preview.inc').read_text().split('static void capturePane')[1].split('static void capture(void)')[0]
assert 'captureChild(dest,ref,hw[i],a,-a.x,36-a.y,i)' in s and 'PrintWindow(win' not in s and 'GetDC(0)' not in s
assert 'nativeInput' not in Path('main.c').read_text()
assert 'SetParent(h,parent)' in Path('dock.inc').read_text()
print("Single-pane capture and child containment source checks passed")
PY
python3 - <<'PY'
from pathlib import Path
import hashlib,base64,re
for name in ('studio.html','工作量计算器.html','配色方案生成器最终版.html'):
    data=Path(name).read_text(encoding='utf-8')
    m=re.search(r'http-equiv="Content-Security-Policy" content="([^"]+)"',data)
    assert m, f'{name}: missing CSP'
    scripts=re.findall(r'<script>(.*?)</script>',data,re.S)
    assert scripts, f'{name}: no inline script'
    for script in scripts:
        h=base64.b64encode(hashlib.sha256(script.encode()).digest()).decode()
        assert "'sha256-"+h+"'" in m.group(1), f'{name}: CSP hash mismatch'
    assert "connect-src 'none'" in m.group(1) and "object-src 'none'" in m.group(1)
print('Tool page CSP directives and inline script hashes verified')
PY
cd ..; python3 -m py_compile audit_scan.py; python3 audit_scan.py;
