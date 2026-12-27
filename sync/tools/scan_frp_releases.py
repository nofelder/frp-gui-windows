import json,os,re,subprocess,sys,tarfile,io,time,urllib.request
def vk(v): return tuple(int(x) for x in v.split('.'))
A=json.load(open('all.json'))
keys=set()
for v in A:
    for b in ('frpc','frps'):
        for t in A[v]['tags'].get(b,[]):
            m=re.match(r'(ini|json):"([A-Za-z0-9_]+)$',t)
            if m and len(m.group(2))>=3: keys.add(m.group(2))
keys=sorted(keys)
json.dump(keys,open('keys.json','w'))
vs=sorted([v for v in A if any(A[v]['tags'].get(b) for b in ('frpc','frps'))],key=vk)
# add old versions that have binaries but no tags (<0.36 use plain strings)
old=[l.strip()[1:] for l in open('/tmp/frp/tags.txt') if os.path.exists('go/'+l.strip()[1:])]
vs=sorted(set(vs)|set(old),key=vk)
P=json.load(open('pres.json')) if os.path.exists('pres.json') else {}
t0=time.time()
for v in vs:
    if v in P: continue
    if time.time()-t0>200: break
    r={}
    try:
        data=urllib.request.urlopen(f'https://github.com/fatedier/frp/releases/download/v{v}/frp_{v}_linux_amd64.tar.gz',timeout=40).read()
        tf=tarfile.open(fileobj=io.BytesIO(data))
        for m in tf.getmembers():
            n=os.path.basename(m.name)
            if n in('frpc','frps') and m.isfile():
                b=tf.extractfile(m).read()
                r[n]=[k for k in keys if k.encode() in b]
    except Exception as e:
        r={'err':str(e)}
    P[v]=r
    json.dump(P,open('pres.json','w'))
print(len(keys),'keys', len(P),'/',len(vs),'versions done')
