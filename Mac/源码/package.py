import os,plistlib,struct,zipfile
from pathlib import Path
src=Path(__file__).resolve().parent
win=src.parent/'v53'
bundle='AI聚合工作台.app/Contents/'
dst=src.parent/'AI聚合工作台-0.5.4-Mac.zip'
info=dict(CFBundleName='AI聚合工作台',CFBundleDisplayName='AI聚合工作台',CFBundleIdentifier='local.aihub.macstudio',CFBundleVersion='54',CFBundleShortVersionString='0.5.4',CFBundlePackageType='APPL',CFBundleExecutable='AIHub',CFBundleIconFile='AIHub.icns',LSMinimumSystemVersion='14.0',NSHighResolutionCapable=True,LSMultipleInstancesProhibited=True)
ico=(win/'AIHub.ico').read_bytes()
chunks=b''
for i in range(struct.unpack_from('<H',ico,4)[0]):
    k=6+i*16
    n,x=struct.unpack_from('<II',ico,k+8)
    data=ico[x:x+n]
    name={0:b'ic08',128:b'ic07',64:b'ic12',32:b'icp5',16:b'icp4'}.get(ico[k])
    if name and data.startswith(b'\x89PNG'):chunks+=name+struct.pack('>I',n+8)+data
assert b'ic08' in chunks
with zipfile.ZipFile(dst,'w',zipfile.ZIP_DEFLATED) as z:
    z.writestr(bundle+'Info.plist',plistlib.dumps(info))
    z.writestr(bundle+'Resources/AIHub.icns',b'icns'+struct.pack('>I',8+len(chunks))+chunks)
    z.write(src/'launch',bundle+'MacOS/AIHub')
    z.write(src/'main.swift',bundle+'Resources/main.swift')
    z.write(win/'studio.html',bundle+'Resources/studio.html')
    z.write(win/'studio.html','studio.html')
    z.write(win/'工作量计算器.html',bundle+'Resources/workload.html')
    z.write(win/'工作量计算器.html','工作量计算器.html')
    z.write(win/'配色方案生成器最终版.html',bundle+'Resources/palette.html')
    z.write(win/'配色方案生成器最终版.html','配色方案生成器最终版.html')
    z.write(src/'说明.txt','说明.txt')
with zipfile.ZipFile(dst) as z:
    assert not z.testzip()
    assert z.read(bundle+'Resources/palette.html')==z.read('配色方案生成器最终版.html')
    assert z.read(bundle+'Resources/workload.html')==z.read('工作量计算器.html')
    assert plistlib.loads(z.read(bundle+'Info.plist'))==info
    assert z.getinfo(bundle+'MacOS/AIHub').external_attr>>16 & 0o111 == 0o111
    assert z.read(bundle+'Resources/studio.html')==z.read('studio.html')
print('macOS bundle structure and executable mode OK')
