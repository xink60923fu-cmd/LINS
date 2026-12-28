from pathlib import Path
out=Path('out')
out.mkdir(exist_ok=True)
with (out/'assets.inc').open('w',encoding='ascii') as f:
    for sym,name in [('studioHTML','studio.html'),('paletteHTML','配色方案生成器最终版.html'),('workHTML','工作量计算器.html'),('originalBAT','达芬奇补丁还原.bat')]:
        data=Path(name).read_bytes()
        print('static const unsigned char '+sym+'[]={',file=f)
        for k in range(0,len(data),32):
            print(','.join(map(str,data[k:k+32]))+',',file=f)
        print('};',file=f)
