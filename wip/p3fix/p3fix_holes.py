import json,math,collections,sys
S=json.load(open(sys.argv[1])); W,H=256,144; C=collections.Counter(); px=collections.Counter()
for x,y,h,yaw,e,cx,cy in S['hole']:
    p=-.16 if h<2 else -.2 if h<3 else -.34; z=h-(.13 if h>2 else 0); t=math.tan(math.radians(40))
    X=(cx+.5-W/2)/(W/2)*W/H*t; Y=-(cy+.5-H/2)/(H/2)*t if 1 else 0
    # rows read from below: readPixels row 0 is the bottom
    Y=(cy+.5-H/2)/(H/2)*t
    # camera: right, up, back; rotate pitch about x then yaw
    ux,uy,uz=X,Y*math.cos(p)+math.sin(p),Y*math.sin(p)-math.cos(p)
    wx,wz=ux*math.cos(yaw)+uz*math.sin(yaw),-ux*math.sin(yaw)+uz*math.cos(yaw)
    if uy>=0: k=('sky',0,0)
    else: s=(z+.35)/-uy; k=(round((x+wx*s)/5)*5,round((y-wz*s)/5)*5,round(s*math.hypot(wx,wz)/10)*10)
    C[k]+=1; px[k]+=e
for k,v in px.most_common(40): print(k,'pictures',C[k],'px',v)
