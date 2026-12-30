import json,math,sys,numpy as np
sys.path[:0]=['/home/user/NickelRain/Art']
d=json.load(open(sys.argv[1] if len(sys.argv)>1 else '/home/user/NickelRain/Art/kit_data/district.json'))
import re
src=open('/home/user/NickelRain/Art/district.py').read(); ns={}
for l in src.split('\n'):
    if re.match(r'(WIDTH|DEPTH|TOPS|TOWER)\b',l): print(l[:300])
