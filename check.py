import hashlib,sys,zipfile,struct,zlib
for path in sys.argv[1:]:
 print(path,hashlib.sha256(open(path,'rb').read()).hexdigest())
 z=zipfile.ZipFile(path)
 assert not z.testzip()
 for name in z.namelist():
  b=z.read(name)
  if b[:4]!=b'SCE\0':continue
  def at(buf,pos,typ='I'):return struct.unpack_from('<'+typ,buf,pos)[0]
  print(name,hex(at(b,128,'Q')))
  assert at(b,128,'Q')==0x2f00000000000002
  e,h,i=[at(b,p,'Q') for p in (64,72,88)]
  assert b[e:e+4]==b'\x7fELF'
  base=at(b,h+8)
  off,size=struct.unpack_from('<QQ',b,i)
  t=b[off:off+size]
  if at(b,i+16)==2:t=zlib.decompress(t)
  entry=at(b,e+24)
  pos,end=struct.unpack_from('<II',t,entry+44)
  libs=[]
  while pos<end:
   n=at(t,pos,'H');assert n in (36,52)
   a=at(t,pos+(16 if n==36 else 20))-base
   lib=t[a:t.index(b'\0',a)].decode()
   assert lib not in ['SceShellSvc','ScePromoterUtil','SceVshBridge']
   libs.append(lib);pos+=n
  assert libs and pos==end
  print(', '.join(libs))
