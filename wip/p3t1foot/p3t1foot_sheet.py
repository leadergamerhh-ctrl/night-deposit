import sys,os
from PIL import Image,ImageDraw
o,c,w,g=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]=='gray'; fs=sys.argv[5:]; h=0
im=[Image.open(f).convert('L' if g else 'RGB').convert('RGB') for f in fs]; h=int(w*im[0].height/im[0].width); S=Image.new('RGB',(c*w,-(-len(fs)//c)*(h+14)))
for i,(f,m) in enumerate(zip(fs,im)): S.paste(m.resize((w,h),Image.LANCZOS),(i%c*w,i//c*(h+14)+14)); ImageDraw.Draw(S).text((i%c*w+4,i//c*(h+14)+1),os.path.basename(f)[:-4],fill='yellow')
S.save(o)
