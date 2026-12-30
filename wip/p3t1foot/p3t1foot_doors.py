exec(open('p3t1foot_near.py').read().split("for a in sys.argv")[0])
for m,kind,px,py,pz,r,sx,sy in I:
    nm=M[m][0]
    if re.search('Cafe|Hotel|Velvet|Bank|Pier|Ferry',nm): print(nm,kind,round(float(px),2),round(float(py),2),round(float(r),3),sx,sy)
