import embed
"""Build on Debian with gcc x86-64, GNU ld and Python 3."""
import re,subprocess as sp,pathlib as p
def run(*a):sp.run(a,check=True)
d=p.Path('out');d.mkdir(exist_ok=True)
def compile_c(source):run('gcc','-std=c11','-Os','-Wall','-Werror','-Wno-misleading-indentation','-Wframe-larger-than=3000','-mabi=ms','-mno-red-zone','-fshort-wchar','-fno-asynchronous-unwind-tables','-fno-ident','-ffreestanding','-fno-stack-protector','-fno-jump-tables','-fpie','-mcmodel=small','-c',source,'-o',d/'app.o')
libs=[];dlls={}
for line in open('win.h'):
 if line.startswith('// '):dll=line.strip()[3:];continue
 if line.startswith(('typedef','#')):continue
 for name in re.findall(r'\b(\w+)\(',line):dlls.setdefault(dll,[]).append(name)
for dll,names in dlls.items():
 f=d/dll
 f.with_suffix('.def').write_text('LIBRARY '+dll+'.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
 a=f.with_suffix('.a');libs.append(a)
 f.with_suffix('.s').write_text('.text\n'+''.join('.globl '+n+'\n'+n+': ret\n' for n in names))
 run('as',f.with_suffix('.s'),'-o',f.with_suffix('.o'))
 run('ld','-mi386pep','--dll','--out-implib',a,'-o',f.with_suffix('.tmp'),f.with_suffix('.o'),f.with_suffix('.def'))
from resource import resource
def link(output):
 (d/'icon.s').write_text('.section .rsrc,"a"\n.incbin "out/resources.bin"\n')
 base=0
 for step in range(2):
  resource(base)
  run('as',d/'icon.s','-o',d/'icon.o')
  run('ld','-mi386pep','--no-insert-timestamp','--image-base','0x400000','--high-entropy-va','--stack','8388608,131072','--subsystem','windows','-e','start','-s','-o',output,d/'app.o',d/'icon.o',*libs)
  table=sp.check_output(['objdump','-h',output],text=True)
  addr=int(next(line.split()[3] for line in table.splitlines() if ' .rsrc ' in line),16)-0x400000
  if step: assert base==addr
  base=addr

compile_c('main.c')
link('AIHub-054.exe')
(d/'app.inc').write_text(','.join(map(str,p.Path('AIHub-054.exe').read_bytes())))
compile_c('setup.c')
link('AIHub-054-Setup.exe')
