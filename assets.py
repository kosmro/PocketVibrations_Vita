from PIL import Image, ImageFont,ImageDraw
import math,sys
path=sys.argv[1] if len(sys.argv)>1 else '/usr/share/fonts/truetype/artifacts/lato/Lato_700Bold.ttf'
with open('glyphs.h','w') as out:
 print('struct Glyph{int offset,width,height;}; const Glyph glyphs[]={',file=out)
 data=bytearray()
 for size in (16,21,36):
  f=ImageFont.truetype(path,size)
  for c in range(32,256):
   ch=chr(c) if c<127 or c>159 else "?"
   im=Image.new('L',(math.ceil(f.getlength(ch))+1,round(size*1.32)))
   ImageDraw.Draw(im).text((0,0),ch,font=f,fill=255)
   print('{%d,%d,%d},'%(len(data),*im.size),file=out)
   data+=im.tobytes()
 print('}; const unsigned char alphaMap[]={',file=out)
 for i in range(0,len(data),100):print(','.join(map(str,data[i:i+100]))+',',file=out)
 print('};',file=out)
def canvas(w,h):
 im=Image.new("RGB",(w*3,h*3))
 d=ImageDraw.Draw(im)
 for y in range(h*3):
  t=y/(h*3)
  d.line((0,y,w*3,y),fill=(int(8+23*t),int(15+20*t),int(37+45*t)))
 return im,d
def mark(d,x,y,s):
 cols=['#55f5dc','#65d9fc','#79adff','#ba9bff','#ff8fc1']
 for i,(a,b,c,e) in enumerate([(14,16,14,72),(14,72,50,95),(50,95,86,72),(86,72,86,16)]):
  d.line(((x+a*s)*3,(y+b*s)*3,(x+c*s)*3,(y+e*s)*3),fill=cols[[0,1,3,4][i]],width=round(19*s))
 for i,h in enumerate([27,51,27]):
  cx=(x+(31+i*19)*s)*3;cy=(y+43*s)*3
  d.rounded_rectangle((cx-14*s,cy-h*1.5*s,cx+14*s,cy+h*1.5*s),radius=13*s,fill=cols[2*i+0])
def finish(im,file):
 im.resize((im.width//3,im.height//3),Image.Resampling.LANCZOS).quantize(192).save(file)
im,d=canvas(128,128);mark(d,9,3,1.1);finish(im,'icon0.png')
im,d=canvas(280,158);mark(d,13,32,.85)
for i,t in enumerate(['Pocket','Vibrations']):d.text((310,119+i*107),t,font=ImageFont.truetype(path,94),fill='white')
finish(im,'startup.png')
im,d=canvas(840,500)
for i in range(38):
 d.line([(x,round(1150+110*math.sin(x/305+.05*i)+57*math.cos(x/207-.037*i)+3*i)) for x in range(2520)],fill=(55+i*4,224-3*i,222),width=3)
mark(d,38,53,1.22)
d.text((562,240),'Pocket Vibrations',font=ImageFont.truetype(path,194),fill='white')
finish(im,'bg.png')
