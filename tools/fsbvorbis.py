# FSB5 Vorbis (audio de Unity) -> WAV sin paquetes extra: los encabezados de FMOD son los que genera libvorbisenc;
# se buscan por CRC32 probando calidades, y los paquetes se decodifican con libvorbis (ctypes).
import numpy as np, ctypes as C, struct, zlib, wave, sys, functools
V=C.CDLL("libvorbis.so.0"); E=C.CDLL("libvorbisenc.so.2")
class Pk(C.Structure): _fields_=[("p",C.c_void_p),("bytes",C.c_long),("bos",C.c_long),("eos",C.c_long),("gp",C.c_int64),("no",C.c_int64)]
def buf(n=65536): return C.create_string_buffer(n)
FREQ={1:8000,2:11000,3:11025,4:16000,5:22050,6:24000,7:32000,8:44100,9:48000}
@functools.lru_cache(None)
def headers(ch,rate,crc):
  for qi in range(-10,101):
    vi,vc,vd=buf(),buf(),buf(); V.vorbis_info_init(vi)
    if E.vorbis_encode_init_vbr(vi,C.c_long(ch),C.c_long(rate),C.c_float(qi/100))!=0: V.vorbis_info_clear(vi); continue
    V.vorbis_comment_init(vc); V.vorbis_analysis_init(vd,vi)
    h,hc,hs=Pk(),Pk(),Pk(); V.vorbis_analysis_headerout(vd,vc,C.byref(h),C.byref(hc),C.byref(hs))
    g=lambda p:C.string_at(p.p,p.bytes)
    out=(g(h),g(hc),g(hs))
    V.vorbis_dsp_clear(vd); V.vorbis_comment_clear(vc); V.vorbis_info_clear(vi)
    if zlib.crc32(out[2])&0xffffffff==crc: return out
  return None
def decode(hdr,packets,ch):
  vi,vc,vd,vb=buf(),buf(),buf(),buf(); V.vorbis_info_init(vi); V.vorbis_comment_init(vc)
  for i,d in enumerate(hdr):
    b=C.create_string_buffer(d,len(d)); p=Pk(C.cast(b,C.c_void_p),len(d),int(i==0),0,0,i)
    assert V.vorbis_synthesis_headerin(vi,vc,C.byref(p))==0
  V.vorbis_synthesis_init(vd,vi); V.vorbis_block_init(vd,vb)
  pcm=C.POINTER(C.POINTER(C.c_float))(); out=bytearray()
  for i,d in enumerate(packets):
    b=C.create_string_buffer(d,len(d)); p=Pk(C.cast(b,C.c_void_p),len(d),0,int(i==len(packets)-1),-1,i+3)
    if V.vorbis_synthesis(vb,C.byref(p))==0: V.vorbis_synthesis_blockin(vd,vb)
    while True:
      n=V.vorbis_synthesis_pcmout(vd,C.byref(pcm))
      if n<=0: break
      a=np.stack([np.ctypeslib.as_array(pcm[c],shape=(n,)) for c in range(ch)],1)
      out+=(np.clip(a,-1,1)*32767).astype("<i2").tobytes()
      V.vorbis_synthesis_read(vd,n)
  V.vorbis_block_clear(vb); V.vorbis_dsp_clear(vd); V.vorbis_comment_clear(vc); V.vorbis_info_clear(vi)
  return bytes(out)
def fsb_to_wavs(data):
  assert data[:4]==b"FSB5",data[:4]
  ver,ns,shs,nts,ds,mode=struct.unpack_from("<6I",data,4)
  off=0x3C if ver==1 else 0x40; pos=off; smp=[]
  for _ in range(ns):
    raw,=struct.unpack_from("<Q",data,pos); pos+=8
    nxt=raw&1; rate=FREQ.get((raw>>1)&0xF,44100); ch=((raw>>5)&1)+1; doff=((raw>>6)&0x0FFFFFFF)*16; n=(raw>>34)&0x3FFFFFFF; crc=None
    while nxt:
      c,=struct.unpack_from("<I",data,pos); pos+=4; nxt=c&1; sz=(c>>1)&0xFFFFFF; t=(c>>25)&0x7F
      if t==1: ch=data[pos]
      elif t==2: rate,=struct.unpack_from("<I",data,pos)
      elif t==11: crc,=struct.unpack_from("<I",data,pos)
      pos+=sz
    smp.append([rate,ch,doff,n,crc])
  base=off+shs+nts; res=[]
  for i,(rate,ch,doff,n,crc) in enumerate(smp):
    end=smp[i+1][2] if i+1<len(smp) else ds
    blob=data[base+doff:base+end]; pk=[]; q=0
    while q+2<=len(blob):
      L,=struct.unpack_from("<H",blob,q)
      if L==0: break
      pk.append(blob[q+2:q+2+L]); q+=2+L
    if mode!=15: raise ValueError("modo %d (no Vorbis)"%mode)
    h=headers(ch,rate,crc)
    if h is None: raise ValueError("CRC %08x sin cabecera (%d Hz, %d c)"%(crc,rate,ch))
    pcm=decode(h,pk,ch)[:n*ch*2]
    res.append((rate,ch,pcm))
  return res
def save(path,rate,ch,pcm):
  w=wave.open(path,"wb"); w.setnchannels(ch); w.setsampwidth(2); w.setframerate(rate); w.writeframes(pcm); w.close()
