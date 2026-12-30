import sys; from PIL import Image
o=sys.argv[1]; g=sys.argv[2]=='g'; F=sys.argv[3:]; W,H=800,450; S=Image.new('RGB',(W*2,H*((len(F)+1)//2)))
for i,f in enumerate(F):
    q=Image.open(f'pic/{f}.png').convert('RGB'); q=q.convert('L').convert('RGB') if g else q; S.paste(q,(W*(i%2),H*(i//2)))
S.save(o)
