from fontTools.ttLib import TTFont
from pathlib import Path
from shutil import copy
d=Path('/usr/share/fonts/truetype/noto')
fonts=[d/'NotoSans-Regular.ttf',Path('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc')]+sorted(d.glob('NotoSans*Regular.ttf'))+sorted(d.glob('NotoSerif*Regular.ttf'))+[d/'NotoMusic-Regular.ttf']
ch={};paths=[]
for p in fonts:
 idx=2 if p.suffix=='.ttc' else 0
 f=TTFont(p,fontNumber=idx,lazy=True);chars=set(f.getBestCmap())-set(ch)
 if not chars:continue
 for cp in chars:ch[cp]=len(paths)
 paths.append((p.name,idx));copy(p,'fonts')
print(len(paths),len(ch))
with open('fontmap.h','w') as f:
 print('static const char* names[]={',file=f)
 for s,i in paths:print('"'+s+'",',file=f)
 print('};struct Range{unsigned first,last,id;};static const Range lookup[]={',file=f)
 a=b=-1;t=-1
 for cp in sorted(ch):
  if t==ch[cp] and cp==b+1:b=cp;continue
  if t>=0:print('{%d,%d,%d},'%(a,b,t),file=f)
  a=b=cp;t=ch[cp]
 print('{%d,%d,%d}};'%(a,b,t),file=f)
