import sys; from PIL import Image, ImageDraw
o,cols,gray,w,h=sys.argv[1],int(sys.argv[2]),sys.argv[3]=='g',int(sys.argv[4]),int(sys.argv[5]); F=sys.argv[6:]; S=Image.new('RGB',(w*cols,h*((len(F)+cols-1)//cols)))
for i,f in enumerate(F):
    q=Image.open(f).convert('RGB').resize((w,h),Image.LANCZOS); q=q.convert('L').convert('RGB') if gray else q; ImageDraw.Draw(q).text((6,4),f.rsplit('/',1)[-1],fill=(255,255,0)); S.paste(q,(w*(i%cols),h*(i//cols)))
S.save(o)
