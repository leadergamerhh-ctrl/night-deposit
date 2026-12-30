# status.py <run id> <HH:MM>: what each agent of a workflow said since then, reports in full length up to 4000 signs
import json,glob,os,sys
D='/root/.claude/projects/-home-user/f3162592-78f3-5d58-b3ec-c0207d5742fc/subagents/workflows/'+sys.argv[1]
since='2026-12-29T'+sys.argv[2]
for f in sorted(glob.glob(D+'/agent-*.jsonl'),key=os.path.getmtime):
    first=None;last='';out=[]
    for x in open(f):
        m=json.loads(x); t=m.get('timestamp','')
        if m.get('type')=='user' and first is None:
            c=m['message']['content']; c=c if isinstance(c,str) else ''.join(b.get('text','') for b in c); i=c.find('\n\n',c.find('Do not ask questions')); first=c[i:i+30].strip()
        if m.get('type')!='assistant': continue
        last=t[11:16]
        if t<since: continue
        for b in m['message'].get('content') or []:
            if b.get('type')=='text': out.append(t[11:16]+' '+b['text'][:350])
            if b.get('type')=='tool_use' and 'message' in b['input']: out.append(t[11:16]+' REPORT '+b['input']['message'][:4000])
    print('=====',os.path.basename(f)[6:14],first,'last',last); print('\n'.join(out))
for l in open(D+'/journal.jsonl'):
    j=json.loads(l); print(j.get('type'),j.get('label') or j.get('agentId','')[:8],end='; ')
