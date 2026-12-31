"""Runs the real C rules (family.h) in made-up towns and checks them with separate Python bookkeeping.
sh ../build.sh test family_test ; python town.py [towns] [years]"""
import ctypes as C,random,sys,os
from collections import Counter
from multiprocessing import Pool
class Per(C.Structure):
    _fields_=[('fr',C.c_uint64*4)]+[(n,C.c_uint64) for n in('id','mo','fa','sp','ct','pf','fo')]+[(n,C.c_int) for n in('ce','cool','due','last','pat','age')]+[('cul',C.c_uint32),('mood',C.c_float),('wx',C.c_int),('wy',C.c_int),('lv',C.c_float),('md',C.c_float),('hx',C.c_int),('hy',C.c_int),('fc',C.c_uint8*4)]+[(n,C.c_uint8) for n in('kid','ab','cmb','cm','cf','cb','aff','ndis','pdv','mm')]+[(n,C.c_uint8) for n in('male','war','camp','seen','wid','nb','gen','homeless','own','cut')]
def town(a):
    seed,years=a;L=C.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../dist/family_test.dll'));L.people.restype=C.POINTER(Per);L.count.restype=L.boost.restype=C.POINTER(C.c_int);L.t_mood.restype=L.t_wound.restype=L.t_ease.restype=C.c_double;L.t_set.argtypes=[C.c_double]*4;L.t_set(*map(float,os.environ.get('SET','1 1 1 1').split()));L.reset.argtypes=L.add.argtypes=[C.c_uint64]
    r=random.Random(seed);P=L.people();N=L.count();L.reset(seed+1);S=Counter();V=Counter();A={};par={};ex=set();nid=[0];told=set();lostp=Counter();kinr=set();wed1=set()
    def new(age,cul,mo=0,fa=0,gen=0):
        nid[0]+=1;i=nid[0];A[i]=dict(age=age,cul=cul,male=r.random()<.5,war=age>=18 and r.random()<.15,camp=False,w=(r.random()*9000,r.random()*9000),cmb=r.randint(2,9),home=A[mo]['home'] if mo in A else (r.random()*9000,r.random()*9000));par[i]=(mo,fa)
        k=P[L.add(i)];k.mo=mo;k.fa=fa;k.gen=gen;return i
    def anc(i,g):
        s={i};l=[i]
        for _ in range(g):l=[x for j in l for x in par.get(j,(0,0)) if x];s|=set(l)
        return s
    def sync():
        for i in range(N[0]):
            p=P[i];d=A.get(p.id);p.seen=d is not None
            if d:p.homeless=(p.id*7+N[0]//5)%9==0;p.age=int(d['age']);p.cul=d['cul'];p.male=d['male'];p.war=d['war'];p.camp=d['camp'];p.mood=50;p.cmb=d['cmb'];p.hx,p.hy=map(int,d['home']);p.wx,p.wy=(int(d['w'][0]),int(d['w'][1])) if d['age']>=18 else(-1,0)
    for _ in range(100):new(r.uniform(18,55),r.choice((1,1,1,2,3)))
    fam=war=-9;out=(C.c_int*256)();last={}
    for t in range(1,years*2):
        for i,d in list(A.items()):
            d['age']+=.5
            if d['war'] and d['age']>=60 and r.random()<.02*1.1**(d['age']-60) or r.random()<.001:del A[i];S['died']+=1
        if r.random()<.02:fam=t+3
        if r.random()<.03 and war<t:
            war=t+4
            for d in A.values():d['camp']=d['war'] and r.random()<.7
        if war==t:
            L.boost()[0]=t*2+4
            for d in A.values():d['camp']=False
        if len(A)<90 and r.random()<.5:new(r.uniform(18,40),r.choice((1,1,1,2,3)))
        for h in(2*t,2*t+1):
            sync();before={P[i].id:(P[i].sp,P[i].wid) for i in range(N[0])};lost=[P[i].id for i in range(N[0]) if not P[i].seen and P[i].id not in told];told.update(lost)
            md={P[i].id:(P[i].md,P[i].sp,P[i].lv,P[i].fo) for i in range(N[0]) if P[i].seen};ez={P[i].id:L.t_ease(i) for i in range(N[0]) if P[i].id in lost};fos={P[i].id:P[i].fo for i in range(N[0]) if P[i].age<18}
            for i in A:
                if A[i]['age']<18:lostp[i]=min(2,lostp[i]+sum(z in par[i] for z in lost))
            L.t_tidy(h)
            for i in range(N[0]): # each death is mourned once, by the right people
                q=P[i]
                if not q.seen:continue
                m,sp,lv,fo=md[q.id];w=0;j=q.id;gp=lambda x:{y for z in par[x] if z for y in par[z] if y}
                for z in lost:w+=ez[z]*(8+8*lv if z==sp else 8 if j in par[z] else 6 if z in par[j] or z==fo or j==fos.get(z) else 4 if set(par[j])&set(par[z])-{0} else 3 if z in gp(j) or j in gp(z) else 0)
                S['mourners']+=w>0
                if abs(m-w-q.md)>1e-3:V['grief']+=1
                if L.t_lost(i)!=lostp[q.id]:V['parents lost']+=1
                S['fostered mourn']+=any(z==fo for z in lost);x=L.t_wound(i);S['wounded']+=x>0
                if x and not(18<=q.age<30 and lostp[q.id] and x in(lostp[q.id]*k for k in(1,.5,.25))):V['wound']+=1
                if x and any(q.id in par[c] for c in A):V['wound of a parent']+=1
                if 18<=q.age<30 and par[q.id][0]:
                    k=min(2,lostp[q.id]);S['young%d'%k]+=1;S['youngwed%d'%k]+=bool(q.sp)
            S['marry']+=L.t_half(h)
            I={P[i].id:P[i] for i in range(N[0])}
            for i,p in I.items():
                if not p.seen:continue
                if p.sp:
                    if p.sp not in A or I[p.sp].sp!=i:V['spouse not mutual']+=1
                    if not 0<=p.lv<=1 or abs(p.lv-I[p.sp].lv)>1e-6:V['closeness']+=1
                    if p.ct:V['courts while married']+=1
                    if before.get(i,(0,))[0]!=p.sp:
                        b=p.sp;S['mixed']+=p.cul!=I[b].cul;S['new']+=1;g=(p.age-I[b].age)*(1 if p.male else -1);S['gap>10']+=abs(g)>10
                        if p.camp:V['married on campaign']+=1
                        if anc(i,1)&anc(b,2) or anc(i,2)&anc(b,1):V['kin married']+=1
                        for x in(i,*par[i]):
                            for y in(b,*par[b]):
                                if x and y and(x,y)!=(i,b) and frozenset((x,y)) in ex:V['step kin married']+=1
                        if min(p.age,I[b].age)<18:V['under 18 married']+=1
                        if p.male==I[b].male:V['same sex']+=1
                        S['age_sum']+=p.age
                        if par[i][0] and i not in wed1:wed1.add(i);S['first%d'%lostp[i]]+=1;S['firstage%d'%lostp[i]]+=p.age
            for p in I.values():
                if p.seen and p.sp:ex.add(frozenset((p.id,p.sp)))
            if not h&1:
                pre={i:p.due for i,p in I.items()};(L.t_night(h,t<=fam) if seed%2 else None);L.t_day(h,t<=fam,out);S['court']+=out[0];S['part']+=out[1];S['conc']+=out[2]
                if t<=fam and out[2]:V['conceived in famine']+=1
                for p in I.values():
                    if p.due and not pre[p.id]:
                        if seed%2 and (p.id*31+p.sp*17+h)%3==1:V['conceived in a night apart']+=1
                        if p.camp or p.age>=45 or not p.sp or p.male:V['wrong conception']+=1
            if not h&1:
                pre={p.id:(p.sp,p.kid) for p in I.values() if p.seen};L.t_life(h,t<=fam,out);S['div']+=out[0];S['aff']+=out[1]
                for i in range(N[0]):
                    p=P[i]
                    if not p.seen:continue
                    m=L.t_mood(i);S['mlow']=max(S['mlow'],int(-m));S['mhigh']=max(S['mhigh'],int(m))
                    if not -20<=m<=10:V['mood out of range']+=1
                    if pre[p.id][0] and not p.sp:
                        if p.sp or not p.wid:V['divorce half done']+=1
                    if p.cb and not 1<=p.cb<=4:V['inherited combat']+=1
                    if p.cb and p.age>=18:S['fighters']+=p.age==18
                    S['friends']+=sum(c==10 for c in p.fc)
                c=max(1,len(A)//50);n=L.t_old(out,c)
                if n>c:V['too many old deaths']+=1
                for i in [P[out[k]].id for k in range(n)]:
                    if A[i]['war'] or A[i]['age']<60:V['wrong old death']+=1
                    del A[i];S['died']+=1;S['old']+=1
                sync()
            if not h&1:
                I={P[i].id:i for i in range(N[0])};homes={}
                for i,k in I.items(): # who would inherit, and who raises the orphans
                    if i not in A:continue
                    pa=[x for x in par[i] if x in A];ch=[x for x in A if i in par[x]];si=[x for x in A if x!=i and set(par[x])&set(par[i])-{0}]
                    want=[P[k].sp] if P[k].sp in A else ch or pa or si;n=L.t_heirs(k,out)
                    if sorted(P[out[j]].id for j in range(n))!=sorted(want):V['wrong heirs']+=1
                    S['heirs%d'%min(n,3)]+=1
                    if A[i]['age']<18 and not pa:
                        c=L.t_carer(k);S['orphans']+=1
                        if c<0 or P[c].id not in A or A[P[c].id]['age']<18:V['orphan without carer']+=1
                        else:
                            if P[c].homeless:
                                S['orphans no home']+=1;V['orphan without home']+=any(P[j].seen and not P[j].homeless and P[j].age>=18 and P[j].id in A for j in range(N[0]))
                            f=P[c].id;S['orphans with kin']+=bool(L.t_kin(k,c))
                            homes.setdefault(par[i],set()).add(f)
                V['brothers and sisters apart']+=sum(len(x)>1 for x in homes.values())
            cap=max(2,len(A)//20)
            if not(t<=fam) and not h&1:
                n=L.t_due(h,cap,out)
                if n>cap:V['over cap']+=1
                for m in [P[out[k]].id for k in range(n)]:
                    ix={P[i].id:i for i in range(N[0])};mi=ix[m];fa=P[mi].pf;fi=ix.get(fa,-1)
                    if h-last.get(m,-99)<8:V['births too close']+=1
                    last[m]=h;S['o%d'%L.t_origin(mi,fi)]+=1;g=L.t_gen(mi,fi);S['g%d'%g]+=1;c=r.choice((A[m]['cul'],A[fa]['cul'] if fa in A else A[m]['cul']))
                    dies=L.t_dies(mi);L.t_deliver(mi,h);new(0,c,m,fa,g);S['born']+=1
                    if dies:del A[m];S['mother died']+=1;S['died']+=1
                    sync()
        S['pop']+=len(A);S['wed']+=sum(1 for i in range(N[0]) if P[i].seen and P[i].age>=18 and P[i].sp);S['ad']+=sum(d['age']>=18 for d in A.values());S['rec']=max(S['rec'],N[0])
    S['end']=len(A);S['pairs']=L.pairs();return S,V,N[0]
if __name__=='__main__':
    n=int(sys.argv[1]) if len(sys.argv)>1 else 40;y=int(sys.argv[2]) if len(sys.argv)>2 else 60;f=int(sys.argv[3]) if len(sys.argv)>3 else 0
    S=Counter();V=Counter();mr=0
    with Pool(int(os.environ.get("CORES","6"))) as p:
        for s,v,q in p.imap_unordered(town,[(i,y) for i in range(f,f+n)]):mr=max(mr,s['rec']);S+=s;V+=v
    Y=n*y;print('violations:',dict(V) or 0);print('per town-year: married %.1f births %.1f deaths %.1f courting %.1f broken up %.1f'%tuple(S[k]/Y for k in('marry','born','died','court','part')))
    print('people avg %.0f, at the end %.0f; married adults %.0f%%; mixed %.1f%%; gap>10 %.1f%%; mean age at marriage %.1f'%(S['pop']/(2*Y),S['end']/n,100*S['wed']/S['ad'],100*S['mixed']/max(1,S['new']),100*S['gap>10']/max(1,S['new']),S['age_sum']/max(1,S['new'])))
    print('orphans whose carer has no home',S['orphans no home']);print('per 1000 couple-years: divorces %.2f affairs %.2f; mothers dead per 1000 births %.1f; old deaths %.2f a year; friendships %d; mood -%d..%d'%(1000*S['div']/max(1,S['wed']/4),1000*S['aff']/max(1,S['wed']/4),1000*S['mother died']/max(1,S['born']),S['old']/Y,S['friends'],S['mlow'],S['mhigh']));print('heirs 0/1/2/3+',[S['heirs%d'%i] for i in range(4)],'orphan days',S['orphans'],'with kin',S['orphans with kin']);print('days of mourners',S['mourners'],'for a foster parent',S['fostered mourn']);print('lost 0/1/2 parents: first marriage at',['%.1f (%d)'%(S['firstage%d'%i]/max(1,S['first%d'%i]),S['first%d'%i]) for i in range(3)],'married of 18-29: ',['%.0f%%'%(100*S['youngwed%d'%i]/max(1,S['young%d'%i])) for i in range(3)]);print('origins',[S['o%d'%i] for i in range(3)],'generations',[S['g%d'%i] for i in(1,2,3)],'most records',mr)
