/* Evenings of married couples. Lords go to bed together, embrace, and then the game rolls for a child; peasants get
   an evening of their own at home: a talk, the game's own embrace, sleep. Needs the game calls of mod.c and town.h. */
#define N_activity 0x8430218   /* actor.c_activity */
#define N_act_name 0x850f4d8
#define N_coop 0x8438228
#define N_emergency 0x844e268
#define N_important 0x844c008
#define N_godlike 0x84301d8
#define N_prio_high 0x8467628
#define B_new_array 0x8467638
#define B_new_object 0x8463e18
static int streq(const char*a,const char*b){while(*a&&*a==*b)a++,b++;return *a==*b;}
static RV activity(int i){RV ac=ask0(g_soul[i],N_actor),u=UNDEF;return isobj(ac)?get(ac,N_activity):u;}
static const char* doing(int i){RV c=activity(i);return isobj(c)?str(ask0(c,N_act_name)):"";}
static RV list1(RV v){RV*a[1]={&v};return builtin(B_new_array,1,a);}
/* the game's own embrace; 0: it could not begin */
static int embrace(int i,int j){
 RV c=activity(i),b=ask0(g_soul[j],N_actor);if(!isobj(c)||!isobj(b))return 0;
 RV lib=OBJ(12),name=text("coop_huggs"),pr=get(lib,N_godlike),l1=list1(b),l2=list1(b),o=builtin(B_new_object,0,NULL);
 RV*v[6]={&name,&pr,&pr,&l1,&l2,&o};ask(c,N_coop,6,v);return streq(doing(i),"coop_huggs");}
/* ---------- the night of a couple ----------
   in bed at home: he or she says something, the other answers, they embrace, the chance of a child is asked at once, and they sleep on */
typedef struct {u64 a,b;int t;u8 want,st;} Night; /* a the wife. st: 0 waiting, 1 spoke, 2 answered, 3 embracing, 4 over, the chance asked */
static Night Nt[MAXP/2];static int nNt,g_ntday=-1;
static void say(RV actor,int thought,int icon,int ticks){RV n=numb(icon),one=numb(thought),t=numb(ticks),no=numb(-1),yes=numb(1);RV*v[1]={&n};RV ic=script(0x5048690,toinst(&actor),1,v);if(!isobj(ic))return;
 RV*w[6]={&actor,&one,&ic,&t,&no,&yes};script(0x504f600,toinst(&actor),6,w);}
enum{I_BEER=0,I_WOOD=7,I_FOOD=8,I_HEART=11,I_COIN=14,I_SAD=45,I_HUNGRY=62,I_FRIEND=77,I_HOUSE=94,I_MEAT=107,I_WORK=108,I_TEACH=151};
static int pick(const int*l,int n){return l[(int)(rnd()*n)];}
/* what a couple talks about: what weighs on them first, then children and the day's work */
static int topic(Per*q,Per*b,int hungry){static const int day[]={I_WORK,I_WORK,I_FOOD,I_MEAT,I_BEER,I_WOOD,I_COIN};
 if(hungry)return I_HUNGRY;if(q->homeless)return I_HOUSE;if((q->mood+b->mood)/2<30&&rnd()<.6)return I_SAD;if(kids_of(q->id,b->id,1)&&rnd()<.4)return I_TEACH;return pick(day,7);}
static int night_of(Per*q,Per*b){if(g_ntday!=g_h/2-1)return -1;for(int i=0;i<nNt;i++)if(Nt[i].a==q->id&&Nt[i].b==b->id)return Nt[i].st==3;return 0;} /* 3: the morning came before the embrace ended */
static int famine_now(void);
static void after(Night*n,Per*q,Per*b){n->st=4;if(!famine_now())conceive(q,b,(g_h|1)+1,CONCEIVE);}
static void night_begin(void){nNt=0;g_ntday=g_day;for(int i=0;i<nP&&nNt<MAXP/2;i++){Per*q=&P[i],*b=per(q->sp);
  if(!q->seen||q->male||!b||!b->seen||q->age<18||b->age<18||q->camp||b->camp)continue;Night*n=&Nt[nNt++];n->a=q->id;n->b=b->id;n->t=0;n->st=0;n->want=rnd()<DESIRE;}}
static int abed(int i,int j){ /* both asleep side by side, in the same home if they have one */
 if(g_ho[i]!=g_ho[j]||!streq(doing(i),"sleeping")||!streq(doing(j),"sleeping"))return 0;
 RV x=ask0(g_soul[i],N_actor),y=ask0(g_soul[j],N_actor);double u=val(get(x,N_x))-val(get(y,N_x)),w=val(get(x,N_y))-val(get(y,N_y));return u*u+w*w<250*250;}
static int calm(int i){RV c=activity(i);return isobj(c)&&!(val(ask0(c,N_emergency))>0.5)&&!(val(ask0(c,N_important))>0.5);}
static int g_said,g_hugs,g_nohug;
#ifdef PROBE
static u64 g_fi,g_fj;static int g_ft; /* what a couple does after an embrace that could not begin */
#endif
static void night(void){static int last;if(g_min==last)return;last=g_min;
#ifdef PROBE
 if(g_fi&&g_min>=g_ft+3){Per*q=per(g_fi),*b=per(g_fj);if(q&&b&&isobj(g_soul[q-P])&&isobj(g_soul[b-P])){char z[200]="night: afterwards ";cat(z,doing((int)(q-P)));cat(z," / ");cat(z,doing((int)(b-P)));logs(z);}g_fi=0;}
#endif
if(g_min<20*60||g_min>=31*60+50)return;
 if(g_ntday!=g_day){if(g_min>=22*60)return;night_begin();} /* loaded in the middle of the night: that night stays unknown */
 int busy=0;for(int k=0;k<nNt;k++)busy+=Nt[k].st>0&&Nt[k].st<4;
 for(int k=0;k<nNt;k++){Night*n=&Nt[k];if(!n->want||n->st==4||(!n->st&&(busy>=4||(g_min+k)%5)))continue;
  Per*q=per(n->a),*b=per(n->b);if(!q||!b||!q->seen||!b->seen||q->sp!=b->id){n->want=0;continue;}int i=(int)(q-P),j=(int)(b-P);
  if(!isobj(g_soul[i])||!isobj(g_soul[j])||!(val(ask0(g_soul[i],N_alive))>0.5)||!(val(ask0(g_soul[j],N_alive))>0.5)){n->want=0;continue;}
  RV x=ask0(g_soul[i],N_actor),y=ask0(g_soul[j],N_actor);if(!isobj(x)||!isobj(y))continue;
  if(n->st==3){if(g_min-n->t>=2&&!streq(doing(i),"coop_huggs")&&!streq(doing(j),"coop_huggs"))after(n,q,b);else if(g_min-n->t>90)after(n,q,b);
#ifdef PROBE
   if(n->st==4){char z[200]="night: over at minute ";cati(z,g_min);cat(z,", began ");cati(z,n->t);cat(z,", asked ");cati(z,g_try);cat(z,", conceived ");cati(z,g_conc);cat(z,", due ");cati(z,q->due);cat(z,", h ");cati(z,g_h);logs(z);}
#endif
   continue;}
  if(!abed(i,j)||!calm(i)||!calm(j)){if(n->st)n->st=0;continue;}
  if(!n->st){int hungry=val(ask1(ask0(g_soul[i],N_traits),N_has_trait,text("starvation")))>0.5;say(x,0,topic(q,b,hungry),240);n->st=1;n->t=g_min;busy++;g_said++;
#ifdef PROBE
   {char z[200]="night: talk at ";cati(z,(i64)val(get(x,N_x)));cat(z," ");cati(z,(i64)val(get(x,N_y)));cat(z,", minute ");cati(z,g_min);logs(z);}
#endif
   continue;}
  if(n->st==1){if(g_min-n->t<4)continue;say(y,0,rnd()<.5?I_FRIEND:topic(b,q,0),240);n->st=2;n->t=g_min;continue;}
  if(g_min-n->t<4)continue;
  if(embrace(i,j)){g_hugs++;n->st=3;n->t=g_min;say(x,1,I_HEART,300);say(y,1,I_HEART,300);}else{g_nohug++;after(n,q,b);} /* no room to stand up: a night together all the same */
#ifdef PROBE
  {char z[300]="night: ";cat(z,str(ask0(g_soul[i],N_name)));cat(z," + ");cat(z,str(ask0(g_soul[j],N_name)));cat(z,n->st==3?" embrace at ":" no embrace at ");cati(z,(i64)val(get(x,N_x)));cat(z," ");cati(z,(i64)val(get(x,N_y)));cat(z,", minute ");cati(z,g_min);cat(z,", doing ");cat(z,doing(i));cat(z," / ");cat(z,doing(j));logs(z);if(n->st==4){g_fi=q->id;g_fj=b->id;g_ft=g_min;}}
#endif
 }}
#ifdef PROBE
static Script o_bub;static int g_bubs;
static void show(char*s,RV v,int deep){int k=K(v);if(k==1){cat(s,"\"");cat(s,str(v));cat(s,"\"");}else if(k==2){cat(s,"[");for(int i=0,n=alen(v);i<n&&i<6&&deep<3;i++){if(i)cat(s,",");show(s,item(v,i),deep+1);}cat(s,"]");}else if(k==0||k==13||k==7||k==10){cati(s,(i64)(val(v)*100));cat(s,"%");}else{cat(s,"k");cati(s,k);if(k==15){cat(s,"#");cati(s,v.i&0xffffffff);}}}
static RV* h_bub(void*self,void*other,RV*r,int n,RV**a){if(g_bubs<40){g_bubs++;char s[900]="bubble:";for(int i=0;i<n;i++){cat(s," ");show(s,*a[i],0);}logs(s);}return o_bub(self,other,r,n,a);}
static void watch_evening(void){static int last=-1;int m=g_min/30;if(m==last||m<36||m>54)return;last=m;
 static const char*N[64];static int C[64];int n=0,both=0,near=0,cp=0;
 for(int i=0;i<nP;i++){Per*q=&P[i],*b=per(q->sp);if(!q->seen||!b||!b->seen||q->camp||b->camp||!isobj(g_soul[i])||!isobj(g_soul[b-P]))continue;
  const char*a=doing(i);int k=0;while(k<n&&!streq(N[k],a))k++;if(k==n){if(n==64)continue;N[n]=keep(a);C[n++]=0;}C[k]++;
  if(q->id<b->id){cp++;both+=streq(a,"sleeping")&&streq(doing((int)(b-P)),"sleeping");RV x=ask0(g_soul[i],N_actor),y=ask0(g_soul[b-P],N_actor);double u=val(get(x,N_x))-val(get(y,N_x)),w=val(get(x,N_y))-val(get(y,N_y));near+=u*u+w*w<200*200;}}
 char s[1500]="evening ";cati(s,m/2);cat(s,m&1?":30":":00");cat(s,", couples ");cati(s,cp);cat(s,", close by ");cati(s,near);cat(s,", both asleep ");cati(s,both);
 for(int k=0;k<n&&k<22;k++){cat(s,", ");cat(s,N[k]);cat(s," ");cati(s,C[k]);}logs(s);}
static void test_hugs(void){if(!DeleteFileA("family_mod.hug"))return;int c=0;
 for(int i=0;i<nP&&c<6;i++){Per*q=&P[i],*b=per(q->sp);if(!q->seen||!b||!b->seen||q->id>b->id||q->camp||b->camp)continue;int j=(int)(b-P);
  if(!streq(doing(i),"sleeping")||!streq(doing(j),"sleeping"))continue;c++;char s[300]="hug: ";cat(s,str(ask0(g_soul[i],N_name)));cat(s," + ");cat(s,str(ask0(g_soul[j],N_name)));RV ac=ask0(g_soul[i],N_actor);cat(s," at ");cati(s,(i64)val(get(ac,N_x)));cat(s," ");cati(s,(i64)val(get(ac,N_y)));logs(s);
  cat(s,embrace(i,j)?" began ":" NOT ");cat(s,doing(i));cat(s," ");cat(s,doing(j));logs(s);}}
#endif
