import struct,math
from PIL import Image,ImageDraw
b=open('map.bin','rb').read(); w,h=struct.unpack('ii',b[:8]); im=Image.frombytes('L',(w,h),b[8:]).convert('RGB'); d=ImageDraw.Draw(im); X=-106.38;Y=68.56;s=8
p=lambda x,y:((x-X)*s,(Y-y)*s)
for l in open('cars.txt'):
    m,by,x,y,a,L,W=map(float,l.split()); c,q=-math.sin(a),math.cos(a); d.polygon([p(x+c*u*L-q*v*W,y+q*u*L+c*v*W) for u,v in((-1,-1),(1,-1),(1,1),(-1,1))],fill=(200,160,40) if by==0 else (60,200,200))
for l in open('lanes.txt'):
    k,x,y,u,v=map(float,l.split()); d.line([p(x,y),p(u,v)],fill=[(80,120,255),(0,200,220),(255,80,80)][int(k)],width=1)
for l in open('places.txt'):
    n,x,y=l.split(); x,y=p(float(x),float(y)); d.ellipse([x-3,y-3,x+3,y+3],fill=(0,255,0)); d.text((x+4,y-5),n,fill=(255,255,0))
for x in range(-100,120,10): d.text((p(x,0)[0],2),str(x),fill=(255,255,255))
for y in range(-80,70,10): d.text((2,p(0,y)[1]),str(y),fill=(255,255,255))
im.save('../map.png'); im.crop((0,200,700,700)).resize((1400,1000)).save('../map_nw.png')
