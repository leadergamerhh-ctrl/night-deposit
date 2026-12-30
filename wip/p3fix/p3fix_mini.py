import numpy as np,glob,os,sys
C='/home/user/NickelRain/Web/build/district/'; F=sorted(set(os.path.basename(f)[:-6] for f in glob.glob(C+'SM_Bld_*.0.npz')))
if len(sys.argv)>2: F=[f for f in F if f in sys.argv[2:]]
with open(sys.argv[1],'wb') as f:
    f.write(np.array([len(F),1],'<i4').tobytes())
    for n in F:
        f.write(n.encode().ljust(48,b'\0'))
        for l in range(3): d=np.load(C+f'{n}.{l}.npz'); f.write(np.array([len(d['P'])//3],'<i4').tobytes()); f.write(d['P'].astype('<f4').tobytes()); f.write(d['M'][::3].astype('<i4').tobytes())
    f.write(np.array([0,0],'<i4').tobytes()); f.write(np.array([0,0,0,0,1,1],'<f4').tobytes())
