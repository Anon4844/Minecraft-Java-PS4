# toutes les méthodes org/lwjgl/* appelées par un client Minecraft et absentes de nos jars
import sys,zipfile,struct,glob
def parse(b):
    n=struct.unpack('>H',b[8:10])[0]; cp=[None]*n; o=10; i=1
    while i<n:
        t=b[o]
        if t==1: l=struct.unpack('>H',b[o+1:o+3])[0]; cp[i]=b[o+3:o+3+l].decode('utf8','replace'); o+=3+l
        elif t in(3,4): o+=5
        elif t in(5,6): o+=9; i+=1
        elif t in(7,8,16,19,20): cp[i]=(t,struct.unpack('>H',b[o+1:o+3])[0]); o+=3
        elif t in(9,10,11,12,17,18): cp[i]=(t,)+struct.unpack('>HH',b[o+1:o+5]); o+=5
        elif t==15: o+=4
        i+=1
    return cp,o
def refs(b):
    cp,_=parse(b)
    for c in cp:
        if isinstance(c,tuple) and c[0] in(10,11):
            k=cp[cp[c[1]][1]]; nt=cp[c[2]]
            if k.startswith('org/lwjgl/'): yield k,cp[nt[1]],cp[nt[2]]
def defs(b):
    cp,o=parse(b); u=lambda: struct.unpack('>H',b[o:o+2])[0]
    H=lambda p: struct.unpack('>H',b[p:p+2])[0]
    sup=H(o+4); ni=H(o+6); ints=[cp[cp[H(o+8+2*i)][1]] for i in range(ni)]; p=o+8+2*ni
    ms=set()
    for sec in range(2):
        c=H(p); p+=2
        for _ in range(c):
            nm,ds,na=cp[H(p+2)],cp[H(p+4)],H(p+6); p+=8
            for _ in range(na): p+=6+struct.unpack('>I',b[p+2:p+6])[0]
            if sec: ms.add((nm,ds))
    return ms,([cp[cp[sup][1]]] if sup else [])+ints
jars=sys.argv[2:]; D={}
for j in jars:
    z=zipfile.ZipFile(j)
    for n in z.namelist():
        if n.startswith('org/lwjgl/') and n.endswith('.class') and n[:-6] not in D: D[n[:-6]]=z.read(n)
C={}
def has(k,m):
    if k not in D: return not k.startswith('org/lwjgl/')
    if k not in C: C[k]=defs(D[k])
    return m in C[k][0] or any(has(s,m) for s in C[k][1] if s.startswith('org/lwjgl/'))
z=zipfile.ZipFile(sys.argv[1]); M={}
for n in z.namelist():
    if n.endswith('.class'):
        for k,a,d in refs(z.read(n)):
            if k not in D: M.setdefault(k,set()).add('(classe absente)')
            elif not has(k,(a,d)): M.setdefault(k,set()).add(a+d)
for k in sorted(M): print(' ',k,', '.join(sorted(M[k]))[:300])
