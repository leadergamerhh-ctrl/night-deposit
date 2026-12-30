import re,sys,numpy as np
# nearest drawn points and their model for a few spots
P=[(52,68.45),(52,-88.65),(13.7,.05),(-79,48.2),(-40.3,-88.65),(20.9,68.45),(28.4,48.2),(-66.6,-20.25),(91.5,.05),(-36.75,24),(108.4,67.25),(-66.5,-1.15)]
B={p:{} for p in P}
for l in open('pts_all.txt'):
    a=l.split(' ',3);x=float(a[0]);y=float(a[1])
    for p in P:
        if abs(x-p[0])<2.2 and abs(y-p[1])<2.2:
            d=((x-p[0])**2+(y-p[1])**2)**.5;k=a[3].strip();o=B[p].get(k)
            if o is None or d<o[0]:B[p][k]=(round(d,2),x,y,float(a[2]))
for p in P: print(p,sorted((v,k) for k,v in B[p].items())[:4])
