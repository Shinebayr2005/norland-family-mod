/* What the family shows. Newlyweds greet each other: the game's own greeting, once, when they next meet awake, and whoever is close to
   them and stands near joins in. A heart when a child is born, a sad face while mourning. Only shown: nothing here is saved,
   uses rnd() or touches births, so the rules of family.h stay as they are. Needs the game calls of mod.c and love.h. */
#define N_canims 0x84a44f8     /* actor.c_animations */
#define N_animator 0x84ac2f8   /* .get_actions_animator() */
#define N_animate 0x84a32e8    /* .start_animation(animation) */
#define N_unanimate 0x84b4218  /* .stop_animation(animation): only when it is the one playing */
#define N_greeting 0x869c080   /* global.__animation_greeting */
#define GREET_NEAR 200
#define GREET_DAYS 2 /* after this the wedding is old news */
#define GREET_TIME 6 /* game minutes. The greeting repeats until it is stopped */
#define GUESTS 6
#define GUEST_NEAR 500
#define GRIEF -1.4f /* passing family mood below this shows: two days for a parent, one for a brother or sister */
typedef struct {u64 a,b;int day,t;u64 g[GUESTS];int n;} Wedding; /* t: when they began to greet, 0 not yet; g: guests */
static Wedding Wd[32];static int nWd;
static void newlyweds(Per*q,Per*b){if(nWd<32){Wd[nWd].a=q->id;Wd[nWd].b=b->id;Wd[nWd].t=Wd[nWd].n=0;Wd[nWd++].day=g_h>>1;}}
static int greet(RV actor,u32 how){RV an=*global(N_greeting),s=ask0(get(actor,N_canims),N_animator);if(!isobj(an)||!isobj(s))return 0;ask1(s,how,an);return 1;}
static void ungreet(u64 id){RV o=soul(id);if(isobj(o)&&val(ask0(o,N_has_actor))>0.5)greet(ask0(o,N_actor),N_unanimate);}
static void part_guests(Wedding*w){ungreet(w->a);ungreet(w->b);for(int i=0;i<w->n;i++)ungreet(w->g[i]);}
static void end_greetings(void){for(int k=0;k<nWd;k++)if(Wd[k].t)part_guests(&Wd[k]);nWd=0;}
static int waving(u64 id){for(int k=0;k<nWd;k++)if(Wd[k].t){if(Wd[k].a==id||Wd[k].b==id)return 1;for(int i=0;i<Wd[k].n;i++)if(Wd[k].g[i]==id)return 1;}return 0;}
/* hands and mind free: walking about, resting, praying at home or on an errand; not asleep, eating, at work, or only just loaded */
static int idle(int i){static const char*const OK[]={"walking","social_relaxation","get_distribution_resources","return_equipment","take_equipment","rtm","dice_of_fate","home_pray"};
 const char*a=doing(i);for(u32 k=0;k<sizeof OK/sizeof*OK;k++)if(streq(a,OK[k]))return calm(i);return 0;}
/* family, childhood friends and people of the same house */
static int dear(int i,int j){return kin(&P[i],&P[j])||friends(&P[i],&P[j])||(g_ho[i]>=0&&g_ho[i]==g_ho[j]);}
static void invite(Wedding*w,int i,int j,double cx,double cy){
 for(int k=0;k<nP&&w->n<GUESTS;k++){Per*z=&P[k];if(k==i||k==j||!z->seen||z->camp||z->md<=GRIEF||!isobj(g_soul[k])||(!dear(k,i)&&!dear(k,j))||waving(z->id)||!lives(z))continue;
  RV a=ask0(g_soul[k],N_actor);if(!isobj(a))continue;double u=val(get(a,N_x))-cx,v=val(get(a,N_y))-cy;if(u*u+v*v>=(double)GUEST_NEAR*GUEST_NEAR||!idle(k)||!greet(a,N_animate))continue;w->g[w->n++]=z->id;say(a,1,I_FRIEND,240);}}
#ifdef PROBE
static u64 w_a[40],w_b[40];static int w_t[40],w_n; /* what they play a few minutes after the end */
static const char* playing(RV a){return str(get(get(ask0(get(a,N_canims),N_animator),0x8426eb8),0x8505398));}
#endif
static void weddings(void){static int last;
#ifdef PROBE
 for(int k=0;k<w_n;k++)if(g_day*1440+g_min>=w_t[k]){char z[200]="wedding: afterwards playing ";RV x=ask0(soul(w_a[k]),N_actor),y=ask0(soul(w_b[k]),N_actor);cat(z,isobj(x)?playing(x):"-");cat(z," / ");cat(z,isobj(y)?playing(y):"-");cat(z,", minute ");cati(z,g_min);logs(z);w_n--;w_a[k]=w_a[w_n];w_b[k]=w_b[w_n];w_t[k]=w_t[w_n];k--;}
#endif
 if(!nWd||g_min==last)return;last=g_min;int now=g_day*1440+g_min;
 for(int k=0;k<nWd;k++){Wedding*w=&Wd[k];
  if(w->t){if(now-w->t<GREET_TIME&&now>=w->t)continue;part_guests(w);
#ifdef PROBE
   {char z[200]="wedding: over at minute ";cati(z,g_min);cat(z,", playing ");cat(z,playing(ask0(soul(w->a),N_actor)));cat(z," / ");cat(z,playing(ask0(soul(w->b),N_actor)));logs(z);if(w_n<40){w_a[w_n]=w->a;w_b[w_n]=w->b;w_t[w_n++]=now+4;}}
#endif
   Wd[k--]=Wd[--nWd];continue;}
  Per*q=per(w->a),*b=per(w->b);
  if(!q||!b||!q->seen||!b->seen||q->sp!=b->id||q->age<18||b->age<18||g_day>w->day+GREET_DAYS){Wd[k--]=Wd[--nWd];continue;}
  int i=(int)(q-P),j=(int)(b-P);if(q->camp||b->camp||!isobj(g_soul[i])||!isobj(g_soul[j])||!(val(ask0(g_soul[i],N_alive))>0.5)||!(val(ask0(g_soul[j],N_alive))>0.5))continue;
  RV x=ask0(g_soul[i],N_actor),y=ask0(g_soul[j],N_actor);if(!isobj(x)||!isobj(y))continue;
  double u=val(get(x,N_x))-val(get(y,N_x)),v=val(get(x,N_y))-val(get(y,N_y));if(u*u+v*v>=GREET_NEAR*GREET_NEAR||!idle(i)||!idle(j)||waving(q->id)||waving(b->id))continue;
  greet(x,N_animate);greet(y,N_animate);w->t=now;say(x,1,I_HEART,240);say(y,1,I_HEART,240);invite(w,i,j,val(get(x,N_x)),val(get(x,N_y)));
#ifdef PROBE
  {char z[300]="wedding: greeting at ";cati(z,(i64)val(get(x,N_x)));cat(z," ");cati(z,(i64)val(get(x,N_y)));cat(z,", minute ");cati(z,g_min);cat(z,", doing ");cat(z,doing(i));cat(z," / ");cat(z,doing(j));cat(z,", playing ");cat(z,playing(x));cat(z," / ");cat(z,playing(y));cat(z,", guests ");cati(z,w->n);logs(z);}
#endif
 }}
#ifdef PROBE
static void test_weddings(void){if(!DeleteFileA("family_mod.wed"))return;nWd=0;for(int i=0;i<nP&&nWd<32;i++){Per*q=&P[i],*b=per(q->sp);if(q->seen&&b&&b->seen&&q->id<b->id)newlyweds(q,b);}logs("test: every couple counts as newly wed");}
#endif
/* ---------- joy and grief ---------- */
static int died(Per*q){RV s=soul(q->id);return !isobj(s)||!(val(ask0(s,N_alive))>0.5);} /* told by family.h apart from somebody who only left */
static struct{u64 id;int day;}Joy[64];static int nJoy;
static void glad(u64 id){if(here(id)&&nJoy<64){Joy[nJoy].id=id;Joy[nJoy++].day=g_h>>1;}}
static void rejoice(Per*m,Per*f){glad(m->id);glad(m->mo);glad(m->fa);if(f){glad(f->id);glad(f->mo);glad(f->fa);}} /* parents and grandparents of a newborn */
static RV awake(int i){RV no=UNDEF;Per*q=&P[i];if(!q->seen||q->camp||!isobj(g_soul[i])||!lives(q))return no;const char*a=doing(i);
 if(!a[0]||streq(a,"sleeping")||(a[0]=='c'&&a[1]=='o'&&a[2]=='o'&&a[3]=='p')||!calm(i))return no;return ask0(g_soul[i],N_actor);}
#define SIGH 90 /* game minutes from one sad face to the next */
static void feelings(void){static int last;int now=g_day*1440+g_min;if(now==last)return;
 for(int k=0;k<nJoy;k++){Per*q=per(Joy[k].id);int gone=!q||!q->seen||q->md<=GRIEF||g_day>Joy[k].day;if(!gone){RV a=awake((int)(q-P));if(!isobj(a))continue;say(a,1,I_HEART,300);
#ifdef PROBE
   {char z[200]="joy: ";cat(z,str(ask0(soul(q->id),N_name)));cat(z,", doing ");cat(z,doing((int)(q-P)));cat(z," at ");cati(z,(i64)val(get(a,N_x)));cat(z," ");cati(z,(i64)val(get(a,N_y)));cat(z,", minute ");cati(z,g_min);logs(z);}
#endif
  }Joy[k--]=Joy[--nJoy];}
 if(now>last&&now-last<SIGH)for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||q->md>GRIEF)continue;int o=(int)(q->id%SIGH);if((now+o)/SIGH==(last+o)/SIGH)continue;RV a=awake(i);if(!isobj(a))continue;say(a,1,I_SAD,300);
#ifdef PROBE
  {char z[200]="grief: ";cat(z,str(ask0(g_soul[i],N_name)));cat(z,", age ");cati(z,q->age);cat(z,", mood ");cati(z,(i64)(q->md*100));cat(z,"%, doing ");cat(z,doing(i));cat(z," at ");cati(z,(i64)val(get(a,N_x)));cat(z," ");cati(z,(i64)val(get(a,N_y)));cat(z,", minute ");cati(z,g_min);logs(z);}
#endif
 }
 last=now;}
#ifdef PROBE
static void test_family(void){
 if(DeleteFileA("family_mod.due")){int n=0;for(int i=0;i<nP&&n<3;i++){Per*q=&P[i];if(q->seen&&!q->male&&q->sp&&!q->camp&&q->age<45&&(q->due||n<2)){q->due=g_h;q->pf=q->sp;n++;}}logs("test: children are due next morning");}
 if(DeleteFileA("family_mod.die"))for(int i=0;i<nP;i++){Per*q=&P[i];if(q->seen&&q->sp&&kids_of(q->id,0,0)>0&&!q->camp){char z[200]="test: dies: ";cat(z,str(ask0(soul(q->id),N_name)));cat(z,", family");for(int j=0;j<nP;j++)if(P[j].seen&&(grief(&P[j],q)>0||P[j].id==q->sp)){cat(z," ");cat(z,str(ask0(soul(P[j].id),N_name)));}logs(z);die(soul(q->id));break;}}
 if(DeleteFileA("family_mod.adult")){int n=0,all=0;for(int i=0;i<nP&&n<8;i++){Per*q=&P[i];if(!q->seen||q->age>=18)continue;all++;int w=0;for(int k=0;k<3;k++)w+=master(q,k)!=0;if(!w)continue;
   if(n==1||n==4){if(here(q->mo))die(soul(q->mo));if(here(q->fa))die(soul(q->fa));} /* these two lose both parents first */
   char z[200]="test: comes of age: ";cat(z,str(ask0(soul(q->id),N_name)));cat(z,", age ");cati(z,q->age);if(n==1||n==4){cat(z,", parents die");q->kid|=2*LOST;}logs(z);ask1(soul(q->id),N_set_age,numb(18));q->age=18;q->kid=(q->kid&~KID)|TRADE;n++;}char z[80]="test: children ";cati(z,all);cat(z,", of age ");cati(z,n);logs(z);}
 if(DeleteFileA("family_mod.kin")){static int from;for(int c=0;c<nP;c++){int i=(from+c)%nP;Per*q=&P[i];if(!q->seen||!q->sp||q->camp||!kids_of(q->id,0,0))continue;from=i+1;RV w=OBJ(22),l=get(w,0x844b598);char z[2600];kin_text(z,q);logs(z);if(isobj(l))ask1(l,0x84b3e08,soul(q->id));break;}}
 if(DeleteFileA("family_mod.show"))for(int i=0;i<nP;i++)if(P[i].seen&&P[i].age==18&&lost(&P[i])){RV w=OBJ(22),c=get(w,0x844b598);if(isobj(c))ask1(c,0x84b3e08,soul(P[i].id));logs("test: shown");break;}
 if(DeleteFileA("family_mod.list"))for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||!(q->kid||q->age==18))continue;RV s=soul(q->id),ac=ask0(s,N_actor);char z[400]="who: ";cat(z,str(ask0(s,N_name)));cat(z,", age ");cati(z,q->age);cat(z,", lost ");cati(z,lost(q));cat(z,q->kid&BYKIN?" kin":"");cat(z,q->kid&TRADE?" trade":"");cat(z,", wound ");cati(z,(i64)(wound(q)*100));cat(z,"%, own ");cati(z,(i64)(own(q)*100));cat(z,"%, mood ");cati(z,(i64)(family_mood(q)*10));cat(z,"/10, trait ");cati(z,val(ask1(ask0(s,N_traits),N_has_trait,text(T[4].id)))>0.5);
   if(isobj(ac)){RV c=get(ac,0x844b868);if(isobj(c)){cat(z,", speed ");cati(z,(i64)(val(ask0(c,0x8633310))*1000));}RV*v[1]={&ac};cat(z,", job ");cat(z,str(script(F_job_get,toinst(&s),1,v)));RV b=script(F_job_building,toinst(&s),1,v);if(isobj(b)){double x=val(get(b,N_x)),y=val(get(b,N_y));cat(z," at ");cati(z,(i64)x);cat(z," ");cati(z,(i64)y);if(works_at(q,per(q->mo),x,y)||works_at(q,per(q->fa),x,y))cat(z,", WITH A PARENT");}}logs(z);}
}
#endif
