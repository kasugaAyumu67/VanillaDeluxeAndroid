#!/usr/bin/env python3
"""Mide en el ORIGINAL qué abre una meta: carga ZONA en el hueco del 1-1, pone la casilla NODO,
anda a la derecha saltando y lee la partida (banderas de casillas y caminos abiertos).
  NJ=40 [EX=x EV=vista] python3 tools/emu/salida_meta.py A02_2 2 -1 0
  (EX/EV: mueve la entrada 0 a esa x y vista, p. ej. A02_2 EX=1056 EV=1 = meta secreta)"""
import os, subprocess, sys, tempfile
sys.path.insert(0,'tools'); sys.path.insert(0,'tools/emu')
from ndsrom import Rom
from visible_test import make_rom
H='/tmp/h2'; M=0x21B6A3C; S=0x2088bdc
zone,node,x,y=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
extra=sys.argv[5:] 
t=tempfile.mkdtemp(); rom=t+'/z.nds'
R=Rom('/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
make_rom(R,zone,None,rom)
if os.environ.get('EX'):
    import struct
    b=bytearray(open(rom,'rb').read()); fid=R.files['/course/%s.bin'%zone]
    st=struct.unpack_from('<I',b,R.fat_off+fid*8)[0]; eo=struct.unpack_from('<I',b,st+5*8)[0]
    struct.pack_into('<H',b,st+eo,int(os.environ['EX'])); b[st+eo+18]=int(os.environ.get('EV','0')); open(rom,'wb').write(b)
L=['load %s/map.state'%H,'press RIGHT 10','run 120','press A 6','run 420','poke %x %x 1'%(S+40,node)]
if x>=0:
 for f in range(20): L+=['poke %x %x'%(M,int(x*4096)&0xFFFFFFFF),'poke %x %x'%(M+4,int(-y*4096)&0xFFFFFFFF),'run 1']
L+=['hold RIGHT']+sum([['press A 20','run 10'] for j in range(int(os.environ.get('NJ','0')))],[])+['run %s'%os.environ.get('HR','150'),'release RIGHT']
L+=['run %s'%os.environ.get('SKIP','1')]
for i in range(int(os.environ.get('NS','10'))): L+=['run %s'%os.environ.get('SP','300'),'shot /tmp/rv/s%03d.ppm'%i]
L+=['dump %s/s.bin %x 400'%(t,S)]
open(t+'/s.txt','w').write('\n'.join(L)+'\n')
subprocess.run([H+'/harness',rom,t+'/s.txt'],capture_output=True)
d=open(t+'/s.bin','rb').read()
print('cur',d[40],'nodes',d[112:112+25].hex()); print('paths',[i for i in range(30) if d[312+i]&0xC0])
