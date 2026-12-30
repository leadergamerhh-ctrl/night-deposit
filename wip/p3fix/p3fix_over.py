import numpy as np,sys,glob,os
C='/home/user/NickelRain/Web/build/district/'
for f in sorted(glob.glob(C+'SM_Bld_*.0.npz')+glob.glob(C+'SM_Name*.0.npz')+glob.glob(C+'SM_Shut*.0.npz')+glob.glob(C+'SM_Elev*.0.npz')):
    d=np.load(f); P=d['P'][np.unique(d['I'])] if 'I' in d else d['P']; print(os.path.basename(f)[:-6], list(d.keys()), P.shape, P.min(0).round(2),P.max(0).round(2), 'front z<6:', P[(P[:,2]<6)][:,1].min().round(2))
