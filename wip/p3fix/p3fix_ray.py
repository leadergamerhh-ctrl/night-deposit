import math,sys
L=open('/home/user/NickelRain/Web/build/district/in.txt').read().split('\n'); nb=int(L[0].split()[0]); B=[list(map(float,l.split())) for l in L[2:2+nb]]
ax,ay,bx,by=map(float,sys.argv[1:5])
for q in B:
    x,y,a,hx,hy,z0,z1,k=q
    if not(k==0 and z1>3 and z0<1 and 1<hx<40 and 1<hy<40): continue
    hx-=.2;hy-=.2;c,s=math.cos(a),math.sin(a); f=lambda X,Y:((X-x)*c+(Y-y)*s,(Y-y)*c-(X-x)*s); o=f(ax,ay);e=f(bx,by);t0,t1=0,1
    for i,h in((0,hx),(1,hy)):
        d=e[i]-o[i]
        if abs(d)<1e-7:
            if abs(o[i])>h:t1=-1
            continue
        u,v=sorted(((-h-o[i])/d,(h-o[i])/d)); t0=max(t0,u);t1=min(t1,v)
    if t0<t1: print(q,round(t0*math.hypot(bx-ax,by-ay),1))
