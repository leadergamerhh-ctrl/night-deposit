import json,glob,os,sys
D='/root/.claude/projects/-home-user/f3162592-78f3-5d58-b3ec-c0207d5742fc/subagents/workflows/'+sys.argv[1]
T='2026-12-29T'+sys.argv[2]; N=int(sys.argv[3])
for f in sorted(glob.glob(D+'/agent-*.jsonl'),key=os.path.getmtime):
    out=[]
    for x in open(f):
        m=json.loads(x); c=m.get('message',{}).get('content'); t=m.get('timestamp','')
        if t<T or not isinstance(c,list): continue
        for b in c:
            if b.get('type')=='text' and m['type']=='assistant': out.append(t[11:16]+' SAY '+b['text'][:3500])
            if b.get('type')=='tool_use': out.append(t[11:16]+' DO '+str(b['input'].get('command') or b['input'])[:170].replace('\n',' '))
            if b.get('type')=='tool_result':
                s=b['content'] if isinstance(b['content'],str) else ' '.join(y.get('text','') for y in b['content'] if isinstance(y,dict))
                out.append('    -> '+s[-300:].replace('\n',' | '))
    if out: print('=====',os.path.basename(f)); print('\n'.join(out[-N:]))
