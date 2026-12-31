/* The rules: who courts, marries and conceives. No game calls here, so the rules can be tested alone (src/test).
   Time is counted in half days: h = day*2 + (evening). One year of life = 2 days. */
typedef struct {
 u64 fr[4];                  /* childhood friends; a friend once fc reaches FRIEND */
 u64 id,mo,fa,sp,ct,pf,fo;   /* own number, mother, father, spouse, courting partner, father of the coming child, foster parent */
 int ce,cool,due,last,pat;   /* half days: courting ends, free to court again, child is due (0 none), last birth; day of the last patrol */
 int age;u32 cul;            /* read from the game */
 float mood;int wx,wy;       /* workplace position; wx=-1 none */
 float lv,md;                /* closeness to the spouse 0-1; passing family joy or grief */
 int hx,hy;                  /* home position; hx=-1 none */
 u8 fc[4],kid,ab,cmb,cm,cf,cb,aff,ndis,pdv,mm; /* days near each friend; childhood (KID and the rest), was on campaign; combat level, mother's and father's as warriors, inherited floor; affairs, found out, divorce waits for a bed; mood shown (0 none) */
 u8 male,war,camp,seen,wid,nb,gen,homeless,own,cut; /* homeless: 2 on somebody who is gone means the family has been told; own: grown child living with the parents; cut: works one hour less today */
} Per;
#define KID 1     /* of Per.kid: is a child */
#define LOST 2    /* times 0-2: parents who died before this person was 18 */
#define BYKIN 8   /* both died and relatives did the raising */
#define TRADE 16  /* has come of age and looks for a place where a parent works */
typedef struct {u64 a,b;} Pair;
#define MAXP 4096
#define MAXM 4096
static Per P[MAXP];static int nP;static Pair M[MAXM];static int nM; /* people; every marriage so far, for step families */
static double s_birth=1,s_marry=1,s_old=1,s_split=1; /* settings */
#define FRIEND 10 /* days: five years */
static int f_boost; /* half day until which births are more likely after a war */
static u64 f_seed=88172645463325252ull;
static double rnd(void){f_seed^=f_seed<<13;f_seed^=f_seed>>7;f_seed^=f_seed<<17;return (double)(f_seed>>11)*(1.0/9007199254740992.0);}
static Per* per(u64 id){if(id)for(int i=0;i<nP;i++)if(P[i].id==id)return &P[i];return 0;}
static Per* add_per(u64 id){if(nP>=MAXP)return 0;Per*p=&P[nP++];memset(p,0,sizeof *p);p->id=id;p->last=-999;p->cool=p->pat=-999;p->wx=p->hx=-1;return p;}
static double interp(double x,const double(*t)[2],int n){if(x<=t[0][0])return t[0][1];
 for(int i=1;i<n;i++)if(x<=t[i][0])return t[i-1][1]+(t[i][1]-t[i-1][1])*(x-t[i-1][0])/(t[i][0]-t[i-1][0]);return t[n-1][1];}
static double gap(int g){ /* man's age minus woman's */
 static const double O[][2]={{10,1},{11,.1},{15,.02},{20,.005},{25,.001}},Y[][2]={{0,1},{1,.5},{3,.5},{5,.3},{10,.1}};
 return g>=0?interp(g,O,5):g<-10?.002:interp(-g,Y,5);}
static int anc(Per*p,int g,u64*o){int n=0;o[n++]=p->id;for(int i=0,e=1;g--;e=n)for(;i<e;i++){Per*q=i?per(o[i]):p;if(q){if(q->mo)o[n++]=q->mo;if(q->fa)o[n++]=q->fa;}}return n;}
static int meet(Per*a,int ga,Per*b,int gb){u64 x[8],y[8];int n=anc(a,ga,x),m=anc(b,gb,y);for(int i=0;i<n;i++)for(int j=0;j<m;j++)if(x[i]==y[j])return 1;return 0;}
static int wed(u64 a,u64 b){if(a&&b)for(int i=0;i<nM;i++)if((M[i].a==a&&M[i].b==b)||(M[i].a==b&&M[i].b==a))return 1;return 0;}
static int kin(Per*a,Per*b){ /* parents, children, siblings, grandparents, aunts, uncles, and step parents and siblings */
 return meet(a,1,b,2)||meet(a,2,b,1)||wed(a->id,b->mo)||wed(a->id,b->fa)||wed(b->id,a->mo)||wed(b->id,a->fa)
  ||wed(a->mo,b->mo)||wed(a->mo,b->fa)||wed(a->fa,b->mo)||wed(a->fa,b->fa);}
static int kids_of(u64 a,u64 b,int young){int n=0;for(int i=0;i<nP;i++)if(P[i].seen&&(!young||P[i].age<18)&&((a&&(P[i].mo==a||P[i].fa==a))||(b&&(P[i].mo==b||P[i].fa==b))))n++;return n;}
static int here(u64 id){Per*p=per(id);return p&&p->seen;}
/* what is left of a lost childhood, 0-2: a parent who died, or both. Half when raised by relatives, half in a marriage, over with a child or at 30 */
static int lost(Per*q){return q->kid/LOST&3;}
static double wound(Per*q){if(!lost(q)||q->age<18||q->age>=30||q->nb||kids_of(q->id,0,0))return 0;return lost(q)*(q->kid&BYKIN?.5:1)*(q->sp?.5:1);}
static void bereaved(Per*k){if(k->age<18&&lost(k)<2)k->kid+=LOST;}
static double own(Per*q){ /* living parents, or whoever raised an orphan, hold back the young and push those over 30; widows with children and those who lost a parent early find it harder */
 static const double A[][2]={{25,.15},{30,1.5}};double f=1;
 if(here(q->mo)||here(q->fa)||here(q->fo))f=q->age<25?.15:interp(q->age,A,2);
 if(q->wid&&kids_of(q->id,0,1))f*=.4;return f*(1-.25*wound(q));}
static int friends(Per*a,Per*b){for(int i=0;i<4;i++)if((a->fr[i]==b->id&&a->fc[i]>=FRIEND)||(b->fr[i]==a->id&&b->fc[i]>=FRIEND))return 1;return 0;}
static double match(Per*a,Per*b){double x=a->male?gap(a->age-b->age):gap(b->age-a->age);if(friends(a,b))return x*2>1?1:x*2;return x*(a->cul==b->cul?1:.08);}
#define NEAR 1200
static int prox(Per*a,Per*b){if(a->wx<0||b->wx<0)return 1;double x=a->wx-b->wx,y=a->wy-b->wy,d=x*x+y*y;return d<1?3:d<(double)NEAR*NEAR?2:1;}
static int sibling(Per*a,Per*b){return a!=b&&((a->mo&&a->mo==b->mo)||(a->fa&&a->fa==b->fa));}
static int single(Per*q,int h){return q->seen&&q->age>=18&&!q->sp&&!q->ct&&!q->camp&&h>=q->cool;}
/* the family of somebody who died. The spouse is not among them: tidy does that */
static int child_of(Per*a,Per*b){return a&&(a->mo==b->id||a->fa==b->id);}
static int grandchild_of(Per*a,Per*b){return child_of(per(a->mo),b)||child_of(per(a->fa),b);}
static int raised_by(Per*k,Per*q){return k->fo&&k->fo==q->id;}
static double ease(Per*z){static const double A[][2]={{40,1.3},{50,1},{60,.8},{75,.5}};return interp(z->age,A,4);} /* a death in old age is easier to bear than one too early */
static double blood(Per*q,Per*z){return child_of(z,q)?8:child_of(q,z)?6:sibling(q,z)?4:grandchild_of(q,z)||grandchild_of(z,q)?3:0;}
static float grief(Per*q,Per*z){if(q==z||q->id==z->sp)return 0;double g=blood(q,z);if(g<6&&(raised_by(q,z)||(raised_by(z,q)&&z->age<18)))g=6;return (float)(g*ease(z));}
static int (*g_dead)(Per*); /* 1: really dead, 0: only left the town */
static int gone(Per*z){return !g_dead||g_dead(z);}
static int g_died; /* deaths found by the last pass */
static void mourn(Per*z){z->homeless=2;if(!gone(z))return;g_died++;for(int i=0;i<nP;i++)if(P[i].seen){P[i].md-=grief(&P[i],z);if(child_of(&P[i],z))bereaved(&P[i]);}}
/* a spouse who is gone ends the marriage; people who are gone and no longer needed for kinship are dropped */
static void tidy(int h){
 g_died=0; for(int i=0;i<nP;i++)if(!P[i].seen&&P[i].homeless!=2)mourn(&P[i]);
 for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen)continue;Per*b;
  if(q->sp&&!((b=per(q->sp))&&b->seen)){q->md-=(8+8*q->lv)*(b&&gone(b)?ease(b):1);q->lv=0;q->ndis=q->pdv=0;q->sp=0;q->wid=1;q->cool=h+4;}
  if(q->ct&&!((b=per(q->ct))&&b->seen)){q->ct=0;q->cool=h+2;}}
 static u8 keep[MAXP];for(int i=0;i<nP;i++){if(!P[i].seen)P[i].due=0;keep[i]=P[i].seen;}
 for(int i=0;i<nP;i++)if(P[i].due){Per*f=per(P[i].pf);if(f)keep[f-P]=1;} /* a father who died before the birth */
 for(int r=0;r<2;r++){static u8 k2[MAXP];memcpy(k2,keep,nP);for(int i=0;i<nP;i++)if(k2[i])for(int j=0;j<nP;j++)if(P[j].id==P[i].mo||P[j].id==P[i].fa)keep[j]=1;}
 int n=0;for(int i=0;i<nP;i++){if(!P[i].seen)P[i].sp=P[i].ct=0;if(keep[i])P[n++]=P[i];}nP=n;
 n=0;for(int i=0;i<nM;i++)if(per(M[i].a)&&per(M[i].b))M[n++]=M[i];nM=n;
}
static int g_marry,g_part,g_court,g_conc; /* counts of the last pass, for the log; g_conc gathers since the last log line */
static void (*g_wedded)(Per*,Per*); /* told of every wedding, to show it */
static void marry(Per*q,Per*b){q->ct=b->ct=0;q->sp=b->id;b->sp=q->id;q->wid=b->wid=0;q->lv=b->lv=friends(q,b)?.6f:.5f;q->md+=4;b->md+=4;q->ndis=b->ndis=q->pdv=b->pdv=0;if(nM<MAXM&&!wed(q->id,b->id)){M[nM].a=q->id;M[nM++].b=b->id;}g_marry++;if(g_wedded)g_wedded(q,b);}
static int (*g_roof)(Per*,Per*); /* brings a couple under one roof; without a common home the wedding waits */
/* every half day: courting that has run its time ends in marriage */
static void half_pass(int h){
 g_marry=0;for(int i=0;i<nP;i++){Per*q=&P[i],*b;if(!q->seen||!q->ct||!(b=per(q->ct))||q->id>b->id)continue;
  if(q->camp||b->camp){q->ce=b->ce=(q->ce>h?q->ce:h)+1;continue;}
  if(kin(q,b)){q->ct=b->ct=0;q->cool=b->cool=h+2;continue;} /* their parents married each other meanwhile */
  if(h>=q->ce){if(g_roof&&!g_roof(q,b))q->ce=b->ce=h+1;else marry(q,b);}}
}
/* a child follows only from a night the couple spent together. The game part says in the morning what is left to ask: 1 together and
   not asked yet, 0 apart or already asked, -1 unknown (nobody watched that night) */
#define DESIRE .55 /* how many nights a couple at home turns to each other; lords: whenever they have the time and wish */
#define CONCEIVE .5 /* the lords' own chance after such a night */
static int (*g_night)(Per*,Per*);static int g_try;static double g_sum; /* women who could conceive that night and the sum of their chances, for the test log */
/* the chance itself: right after the embrace, as with the lords, or in the morning for a night nobody watched. h: the coming morning */
static void conceive(Per*q,Per*b,int h,double base){
 if(!q->seen||q->male||q->due||q->sp!=b->id||q->age<18||q->age>=45||h-q->last<8||q->camp||b->camp)return;
 static const double K[]={1,.8,.5,.25,.1},O[][2]={{40,1},{45,0}};
 int k=kids_of(q->id,b->id,1),any=k||kids_of(q->id,b->id,0);if(q->nb>k)k=q->nb;if(k>4)k=4;
 double mood=(q->mood+b->mood)/2,m=mood>=50?1:mood<=0?.4:.4+mood*.012;
 double p=base*s_birth*K[k]*(q->age>=30&&!any?2:1)*interp(q->age,O,2)*(h<=f_boost?1.3:1)*m*(q->homeless?.5:1);g_try++;g_sum+=p;
 if(rnd()<p){q->due=h+3;q->pf=b->id;g_conc++;}}
/* once a day */
static void day_pass(int h,int famine){
 static double W[MAXP];static int C[MAXP];g_part=g_court=0;
 for(int i=0;i<nP;i++){Per*q=&P[i],*b;if(!q->seen||q->age<18)continue;
  if(q->ct){if(!(b=per(q->ct))||q->id>b->id||q->camp||b->camp||q->cool==h)continue; /* cool==h: they met today */
   int g=q->age-b->age;if(g<0)g=-g;
   if(rnd()<.1*(q->cul!=b->cul&&!friends(q,b)?1.5:1)*(prox(q,b)>1?.7:1)*(g>15?1.5:1)*((q->mood+b->mood)/2<30?1.5:1)){q->ct=b->ct=0;q->cool=b->cool=h+2;g_part++;}
   continue;}
  if(!single(q,h)||rnd()>=.3*s_marry*own(q))continue;
  int n=0;double sum=0,mx=0;
  for(int j=0;j<nP;j++){b=&P[j];if(b->male==q->male||!single(b,h)||kin(q,b)||wed(q->id,b->id))continue;double x=match(q,b)*own(b);if(x>mx)mx=x;C[n]=j;sum+=W[n++]=x*prox(q,b);}
  if(!n||rnd()>=mx)continue;
  double r=rnd()*sum;int k=0;while(k<n-1&&(r-=W[k])>=0)k++;b=&P[C[k]];
  int g=q->age-b->age;if(g<0)g=-g;
  q->ct=b->id;b->ct=q->id;q->cool=b->cool=h;q->ce=b->ce=h+(g<=10&&prox(q,b)>1?1+(int)(rnd()*3):2+(int)(rnd()*5));g_court++;}
 if(famine)return;
 for(int i=0;i<nP;i++){Per*q=&P[i],*b;if(!q->seen||!q->sp||!(b=per(q->sp)))continue;int t=g_night?g_night(q,b):-1;if(t)conceive(q,b,h,t<0?.25:CONCEIVE);}
}
/* ---------- veterans: warriors of 60 and more. They stay warriors, but live at home, do not fight and help to train the others ---------- */
static int vet(Per*q){return q->war&&q->age>=60;}
static int barracks(Per*q){return q->war&&!vet(q);} /* where someone alone sleeps */
static int veterans(void){int n=0;for(int i=0;i<nP;i++)n+=P[i].seen&&!P[i].camp&&vet(&P[i]);return n;}
static int vet_boost(int n){return n>5?50:n*10;} /* percent more experience at the Training Ground */
/* ---------- children in the family ---------- */
static int wedded(Per*q){if(q->sp||q->wid)return 1;for(int i=0;i<nM;i++)if(M[i].a==q->id||M[i].b==q->id)return 1;return 0;}
static int fosters(Per*k,Per*q){for(int i=0;i<nP;i++)if(P[i].seen&&P[i].fo==q->id&&P[i].age<18&&sibling(k,&P[i]))return 1;return 0;} /* orphaned brothers and sisters stay together */
static int raised(Per*q,Per*k){int n=0;for(int i=0;i<nP;i++)n+=P[i].seen&&P[i].fo==q->id&&P[i].age<18&&&P[i]!=k;return n>3?3:n;} /* orphans go to different families */
/* who inherits: the spouse; without one the children, in equal parts; then the parents; then brothers and sisters. 0: nobody, so the town. alive: asked anew, as people can die on the same day */
static int heirs(Per*q,int(*alive)(Per*),Per**o,int cap){Per*b=per(q->sp);if(b&&alive(b)){o[0]=b;return 1;}
 int n=0;for(int r=0;r<3&&!n;r++)for(int i=0;i<nP&&n<cap;i++){Per*k=&P[i];if(k==q||!k->seen||!(r==0?k->mo==q->id||k->fa==q->id:r==1?k->id==q->mo||k->id==q->fa:sibling(k,q))||!alive(k))continue;o[n++]=k;}
 return n;}
/* who raises a child: mother, father, or a foster parent, who has a home and is kin if possible. After a divorce the mother, unless she is a warrior and he is not */
static Per* carer(Per*k){if(here(k->mo)&&here(k->fa)){Per*m=per(k->mo),*f=per(k->fa);if(m->sp!=f->id&&m->war&&!f->war)return f;}if(here(k->mo))return per(k->mo);if(here(k->fa))return per(k->fa);if(here(k->fo)&&!per(k->fo)->homeless)return per(k->fo);
 Per*b=0;int bs=-9;for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||q->age<18||q==k)continue;int s=-raised(q,k)+(fosters(k,q)?16:0)+(kin(k,q)?8:0)+(q->sp?4:0)+(q->camp?0:2)+(q->homeless?0:32)+(q->id==k->fo?16:0);if(s>bs){bs=s;b=q;}}
 Per*z=per(k->fo);if(z&&!z->seen&&z->homeless!=2&&z!=b&&blood(k,z)<6&&gone(z))k->md-=(6-blood(k,z))*ease(z); /* the one who raised this child has died and nobody was told yet: mourn() will no longer see the tie */
 k->fo=b?b->id:0;return b;}
/* who works one hour less today for the children. A warrior who is free costs nobody an hour; then a grandparent of 60 or more; then both parents */
static void hours(int day,u8*cut){
 #define FREE(q) ((q)->war&&!(q)->camp&&(q)->pat!=day)
 memset(cut,0,nP);for(int i=0;i<nP;i++){Per*k=&P[i];if(!k->seen||k->age>=18)continue;Per*a=carer(k),*b=0;if(!a)continue;if(here(a->sp))b=per(a->sp);
  if(FREE(a)||(b&&FREE(b)))continue;Per*g=0;int free=0;u64 o[4]={a->mo,a->fa,b?b->mo:0,b?b->fa:0};
  for(int j=0;j<4;j++){Per*q=here(o[j])?per(o[j]):0;if(!q||q->age<60||q->camp)continue;if(q->war){free|=FREE(q);continue;}if(!g||cut[q-P])g=q;}
  if(free)continue;if(g){cut[g-P]=1;continue;}if(!a->war)cut[a-P]=1;if(b&&!b->war)cut[b-P]=1;}}
/* order for patrols: rested singles, childless married, parents, the second parent of a couple; those who went last night come after all others */
static int patrol_rank(Per*q,int day){if(!q->war)return 0;int k=kids_of(q->id,0,1),r=k?2:q->sp?1:0;Per*b=per(q->sp);if(k&&b&&b->war&&q->id>b->id)r=3;return r+(q->pat==day?4:0);}
/* women whose child is due, at most `cap`; the rest wait */
static int due_list(int h,int cap,int*out){int n=0;for(int i=0;i<nP&&n<cap;i++)if(P[i].seen&&P[i].due&&h>=P[i].due&&!P[i].camp)out[n++]=i;return n;}
static int expected(void){int n=0;for(int i=0;i<nP;i++)n+=P[i].seen&&P[i].due;return n;}
enum{BORN_HERE,GARRISON,TWO_PEOPLES};
static int origin(Per*m,Per*f){return f&&f->cul!=m->cul?TWO_PEOPLES:m->war||(f&&f->war)?GARRISON:BORN_HERE;}
static int gener(Per*m,Per*f){int g=m->gen;if(f&&f->gen>g)g=f->gen;return g>=2?3:g+1;}
static void delivered(Per*m,int h){m->due=0;m->pf=0;m->last=h;if(m->nb<255)m->nb++;}
static int mother_dies(Per*m){return rnd()<(m->nb<1?.01:m->nb<2?.002:.0005);} /* asked before delivered() */
/* ---------- once a day: closeness, divorce, affairs, childhood friends, inheritance, family mood ---------- */
static int (*g_leave)(Per*stay,Per*go); /* finds the leaving one another bed; 0: none free, so the divorce waits */
static int g_div,g_aff;
static int divorce(Per*q,Per*b,int h){
 Per*m=q->male?b:q,*f=q->male?q:b,*stay=kids_of(m->id,0,1)&&m->war&&!f->war?f:m,*go=stay==m?f:m;
 if(g_leave&&!g_leave(stay,go)){q->pdv=b->pdv=1;return 0;}
 q->sp=b->sp=0;q->lv=b->lv=0;q->ndis=b->ndis=q->pdv=b->pdv=0;q->wid=b->wid=1;q->cool=b->cool=h+4;q->md-=6;b->md-=6;g_div++;return 1;}
static void meet_friends(void){ /* children of 5 to 17 who live close by */
 static int K[MAXP];int n=0;for(int i=0;i<nP;i++)if(P[i].seen&&P[i].age>=5&&P[i].age<18&&P[i].hx>=0)K[n++]=i;
 for(int x=0;x<n;x++)for(int y=x+1;y<n;y++){Per*a=&P[K[x]],*b=&P[K[y]];int g=a->age-b->age;double u=a->hx-b->hx,v=a->hy-b->hy;if(g>3||g<-3||u*u+v*v>=(double)NEAR*NEAR||kin(a,b))continue;
  int s=-1,e=-1;for(int i=0;i<4;i++){if(a->fr[i]==b->id)s=i;if(!a->fr[i]||(a->fc[i]<FRIEND&&!here(a->fr[i])))e=i;}
  if(s<0){if(e<0)continue;s=e;a->fr[s]=b->id;a->fc[s]=0;}if(a->fc[s]<255)a->fc[s]++;}}
static int inherited(Per*k){int m=k->cm,f=k->cf,b=m>f?m:f,r;if(!b)return 0;if(m&&f){r=(int)(b*.35+.5);return r<2?2:r>4?4:r;}r=(int)(b*.25+.5);return r<1?1:r>3?3:r;}
static void life_day(int h,int famine){
 g_div=g_aff=0;meet_friends();
 for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen)continue;
  if(q->age<18){q->kid|=KID;Per*m=here(q->mo)?per(q->mo):0,*f=here(q->fa)?per(q->fa):0;if(m&&m->war)q->cm=m->cmb?m->cmb:1;if(f&&f->war)q->cf=f->cmb?f->cmb:1;}
  else if(q->kid&KID){q->kid=(q->kid&~KID)|TRADE;q->cb=(u8)inherited(q);Per*c=carer(q);if(c&&lost(q)>1&&kin(q,c))q->kid|=BYKIN;if(c){c->md+=3;if(here(c->sp))per(c->sp)->md+=3;}}
  if(q->ab&&!q->camp&&here(q->sp))per(q->sp)->md+=5;q->ab=q->camp;}
 for(int i=0;i<nP;i++){Per*q=&P[i],*b;if(!q->seen||!q->sp||!(b=per(q->sp))||!b->seen)continue;int any=kids_of(q->id,b->id,1)>0;
  if(q->id<b->id){q->lv+=.025f;if(q->lv>1)q->lv=1;b->lv=q->lv;
   if(!q->camp&&!b->camp&&!q->due&&!b->due&&s_split>0&&(q->pdv||rnd()<.00075*s_split*(2-1.5*q->lv)*(any?.5:1)*(famine?1.5:1))){if(divorce(q,b,h))continue;}}
  if(q->camp||q->age<18||rnd()>=.00075*(1.8-q->lv)*(b->camp?2:1)*(q->aff?5:1))continue;
  int n=0;double mx=0;for(int j=0;j<nP;j++){Per*z=&P[j];if(!z->seen||z->male==q->male||z->age<18||z==b||z->camp||kin(q,z))continue;double x=match(q,z);if(x>mx)mx=x;n++;}
  if(!n||rnd()>=mx)continue;if(q->aff<255)q->aff++;g_aff++;if(rnd()>=.5)continue; /* half of them are found out */
  static const double A[]={.15,.35,.6,.8},B[]={.6,.8,.95,.95};int k=q->ndis<3?q->ndis:3;if(q->ndis<255)q->ndis++;
  q->lv=b->lv=q->lv>.4f?q->lv-.4f:0;b->md-=5;if(!q->due&&!b->due&&rnd()<(any?A:B)[k]*s_split)divorce(q,b,h);}
}
/* the mood to show today, -20 to 10; joy and grief that pass are halved every day */
static double family_mood(Per*q){double m=q->md-.25*wound(q)*(30-q->age);if(here(q->sp))m+=5*q->lv-(per(q->sp)->camp?4:0);q->md*=.5f;return m<-20?-20:m>10?10:m;}
/* peasants of 60 and more who die today: 4% a year at 60, a tenth more with each year; never many on one day. The game itself ages warriors */
static int old_list(int*out,int cap){int n=0,of=0;static int L[MAXP];if(s_old<=0)return 0;for(int i=0;i<nP;i++)if(P[i].seen&&!P[i].war&&P[i].age>=60)L[of++]=i;
 for(int i=of-1;i>0;i--){int j=(int)(rnd()*(i+1)),t=L[i];L[i]=L[j];L[j]=t;}
 for(int i=0;i<of&&n<cap;i++){double p=.02*s_old;for(int a=P[L[i]].age;a>60;a--)p*=1.1;if(rnd()<p)out[n++]=L[i];}return n;}
