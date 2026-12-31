/* Homes, work places, working hours and patrols of families. Needs the game calls of mod.c and the rules of family.h.
   Nobody is ever left without a home or a work place by these rules: people only move to free beds or swap. */
#define N_res 0x8498698        /* building.c_residence */
#define N_work 0x8434008       /* building.c_workplace */
#define N_add_res 0x8639010
#define N_del_res 0x8633a90
#define N_n_res 0x86346d0
#define N_res_souls 0x8630e70
#define N_places 0x86a63d0
#define N_wants 0x86384d0      /* class a residence is for: 1 peasants, 2 warriors */
#define N_owner 0x83fc3b8
#define N_cx 0x84a8948
#define N_cy 0x84aaaf8
#define N_basic 0x84330b8
#define N_build 0x84a61b8      /* building.c_construction */
#define N_normal 0x843f3c8
#define B_push 0x84b5498
#define B_has_field 0x845f3b8  /* variable_struct_exists */
#define B_pop 0x86a5f80
#define F_job_building 0xaa1610
#define F_job_get 0xaa2a80
#define F_job_set 0xaa4820
#define F_job_reset 0xaa3400
#define MAXB 1024
static int alen(RV a){return K(a)==2&&a.p?*(int*)((u8*)a.p+0x24):0;}
static int same_ref(RV a,RV b){return isobj(a)&&K(a)==K(b)&&a.i==b.i;}

/* what the hooks need between two passes; made anew by each pass */
typedef struct{i64 soul,res;RV s,b,ac;u8 kid,fixed,cut,rank,due,vet,able;} Fam; /* the person, the home; fixed: keeps that home; cut: one working hour less; rank: patrol order; vet: veteran; able: lost both parents early */
static Fam F[MAXP];static int nF;
static Fam* fam(i64 s){for(int i=0;i<nF;i++)if(F[i].soul==s)return &F[i];return 0;}

/* ---------- homes ---------- */
typedef struct{RV b,r;int cap,n,wants;double x,y;} House;
static House Ho[MAXB];static int nHo;
static RV g_soul[MAXP];static int g_ho[MAXP]; /* by index in P: the person and the home's index in Ho, or -1 */
static int house(RV b){if(!isobj(b))return -1;for(int i=0;i<nHo;i++)if(same_ref(Ho[i].b,b))return i;
 RV r=get(b,N_res);if(!isobj(r)||nHo>=MAXB)return -1;RV c=get(b,N_build);if(isobj(c)&&!(val(ask0(c,N_normal))>0.5))return -1;
 House*h=&Ho[nHo];h->b=b;h->r=r;h->cap=(int)val(ask0(b,N_places));h->n=(int)val(ask0(r,N_n_res));h->wants=(int)val(ask0(r,N_wants));h->x=val(ask0(b,N_cx));h->y=val(ask0(b,N_cy));return nHo++;}
static void read_homes(void){
 nHo=0;for(int i=0;i<nP;i++){g_ho[i]=-1;RV u=UNDEF;g_soul[i]=u;if(!P[i].seen)continue;g_soul[i]=soul(P[i].id);/* somebody who died a moment ago can still be in the game's list */
  if(!isobj(g_soul[i])||!(val(ask0(g_soul[i],N_alive))>0.5)){g_soul[i]=u;P[i].seen=0;continue;}g_ho[i]=house(ask0(g_soul[i],N_home));}
 RV w=OBJ(22),f=ask0(get(w,N_buildings),N_filter);if(!isobj(f))return;f=ask0(f,N_is_res);if(!isobj(f))return;RV a=ask0(f,N_to_array);for(int i=0,n=alen(a);i<n;i++)house(item(a,i));}
static void leave(int i){if(g_ho[i]<0||!isobj(g_soul[i]))return;ask1(Ho[g_ho[i]].r,N_del_res,g_soul[i]);Ho[g_ho[i]].n--;g_ho[i]=-1;}
static void enter(int i,int h){if(!isobj(g_soul[i])||h<0)return;ask1(Ho[h].r,N_add_res,g_soul[i]);Ho[h].n++;g_ho[i]=h;P[i].homeless=0;}
static int room(int h){return Ho[h].cap-Ho[h].n;}
static double far2(int a,int b){double x=Ho[a].x-Ho[b].x,y=Ho[a].y-Ho[b].y;return x*x+y*y;}
static int g_moves;
static int fits(int h,int war){return Ho[h].wants==1||(war&&Ho[h].wants==2);} /* war: both are warriors */
/* the free place nearest to `near` with n free beds; want 0: any that fits */
static int free_house(int near,int n,int war,int want){int b=-1;double d=0;for(int i=0;i<nHo;i++)if(room(i)>=n&&(want?Ho[i].wants==want:fits(i,war))){double e=near>=0?far2(i,near):0;if(b<0||e<d){b=i;d=e;}}return b;}
static int bound(int i){Per*q=&P[i];return q->sp?3:q->own?2:0;} /* own: grown child living with the parents */
/* gives a bed in house h to person i by sending a single resident to i's old bed, or to another free one */
static int swap_in(int i,int h){
 int best=-1;for(int j=0;j<nP;j++){if(j==i||g_ho[j]!=h||!P[j].seen||P[j].age<18||P[j].camp||bound(j)>2)continue;
  int old=g_ho[i],ok=old>=0&&(barracks(&P[j])?Ho[old].wants==2:Ho[old].wants==1);if(!ok&&free_house(h,1,0,barracks(&P[j])?2:1)<0)continue;
  if(best<0||bound(j)<bound(best))best=j;}
 if(best<0)return 0;int old=g_ho[i],to=old>=0&&(barracks(&P[best])?Ho[old].wants==2:Ho[old].wants==1)?old:free_house(h,1,0,barracks(&P[best])?2:1);
 leave(best);leave(i);enter(best,to);enter(i,h);g_moves+=2;return 1;}
/* brings a couple under one roof: 1 done or already so */
static int together(int a,int b){
 if(P[a].camp||P[b].camp)return 1;int war=barracks(&P[a])&&barracks(&P[b]),kids=0; /* veterans do not live in barracks */
 int x=g_ho[a],y=g_ho[b];if(x>=0&&x==y&&fits(x,war)){
  if(war&&Ho[x].wants==2){for(int i=0;i<nP&&!kids;i++)kids=P[i].seen&&P[i].age<18&&(P[i].mo==P[a].id||P[i].fa==P[a].id||P[i].mo==P[b].id||P[i].fa==P[b].id);
   int h=kids?free_house(x,2,0,1):-1;if(h>=0){leave(a);leave(b);enter(a,h);enter(b,h);g_moves+=2;}} /* warriors with children take a free house */
  return 1;}
 int ox=x>=0&&fits(x,war),oy=y>=0&&fits(y,war);
 if(ox&&room(x)>0){leave(b);enter(b,x);g_moves++;return 1;}
 if(oy&&room(y)>0){leave(a);enter(a,y);g_moves++;return 1;}
 int h=free_house(x>=0?x:y,2,war,0);if(h>=0){leave(a);leave(b);enter(a,h);enter(b,h);g_moves+=2;return 1;}
 if(x>=0&&x==y)return 1; /* no free house: they stay where they are */
 if(ox&&swap_in(b,x))return 1;
 if(oy&&swap_in(a,y))return 1;
 return 0;}
static int roof(Per*a,Per*b){return together((int)(a-P),(int)(b-P));}
/* divorce: the leaving one needs a bed elsewhere */
static int part(Per*stay,Per*go){int i=(int)(go-P),h=g_ho[i];if(go->camp||h<0||h!=g_ho[stay-P])return 1;int f=barracks(go)?free_house(h,1,0,2):-1;if(f<0)for(int k=0;k<nHo;k++)if(k!=h&&room(k)>0&&Ho[k].wants==1&&(f<0||far2(k,h)<far2(f,h)))f=k;if(f<0)return 0;leave(i);enter(i,f);return 1;}
static int g_apart;
static void settle(void){ /* couples first, then grown children who have not married yet */
 g_apart=0;for(int i=0;i<nP;i++){Per*q=&P[i],*b;if(q->seen&&q->age<18&&g_ho[i]>=0)leave(i); /* children sleep at their parents' and take no bed */
  if(q->seen&&q->sp&&q->id<q->sp&&(b=per(q->sp)))g_apart+=!together(i,(int)(b-P));}
 for(int i=0;i<nP;i++){Per*q=&P[i];int was=q->own;q->own=0;
  if(q->seen&&vet(q)&&!q->sp&&!q->camp){int x=g_ho[i],f=x>=0&&Ho[x].wants==1?-1:free_house(x,1,0,1);if(f>=0){leave(i);enter(i,f);g_moves++;}} /* a veteran leaves the barracks as soon as a house has a free bed */
  if(!q->seen||q->age<18||q->sp||q->war||q->camp||wedded(q))continue;Per*p=here(q->mo)?per(q->mo):here(q->fa)?per(q->fa):0;if(!p||p->camp)continue;
  int h=g_ho[p-P],x=g_ho[i];if(h<0)continue;q->own=1;if(x==h)continue;
  if(Ho[h].wants==1&&room(h)>0){leave(i);enter(i,h);g_moves++;continue;}
  if(was&&x>=0)continue;int f=free_house(h,1,0,1);if(f>=0&&(x<0||far2(f,h)<far2(x,h)*.5)){leave(i);enter(i,f);g_moves++;}}
}

/* ---------- work ---------- */
typedef struct{RV ac,b,act;double x,y;} Job;static Job J[MAXP];
static double dist2(int i,int h){double x=J[i].x-Ho[h].x,y=J[i].y-Ho[h].y;return x*x+y*y;}
static void set_job(int i,RV act,RV b){RV*v[3]={&J[i].ac,&act,&b};script(F_job_set,toinst(&g_soul[i]),3,v);}
#define FAR 1500.
static int g_swaps;
#define N_short 0x83f41e8     /* workplace.is_not_enought_workers */
#define N_job_name 0x844eca8  /* .get_activity_name */
#define N_stopped 0x863d820   /* .is_disabled */
#define N_type_of 0x8402428   /* .get_type_of_workers */
/* a peasant who raised this one, or did so until death, and had work: the one of the same sex first */
static int works_at(Per*q,Per*p,double x,double y){return p&&!p->war&&p->wx>=0&&p->wx==(int)x&&p->wy==(int)y;}
static Per* master(Per*q,int k){Per*m=per(q->mo),*f=per(q->fa),*p=k==2?per(q->fo):(k==0)==!!q->male?f:m;return p&&!p->war&&p->age>=18&&p->wx>=0?p:0;}
static int follows(int i){Per*q=&P[i];if(!isobj(J[i].b))return 0;double x=val(get(J[i].b,N_x)),y=val(get(J[i].b,N_y));return works_at(q,per(q->mo),x,y)||works_at(q,per(q->fa),x,y)||works_at(q,per(q->fo),x,y);}
static RV place_at(int wx,int wy){RV u=UNDEF,w=OBJ(22),f=ask0(get(w,N_buildings),N_filter);if(!isobj(f))return u;RV a=ask0(f,N_to_array);for(int i=0,n=alen(a);i<n;i++){RV b=item(a,i);if(isobj(b)&&(int)val(get(b,N_x))==wx&&(int)val(get(b,N_y))==wy)return b;}return u;}
static void swap_jobs(int i,int j){RV*v[1]={&J[i].ac},*w[1]={&J[j].ac};script(F_job_reset,toinst(&g_soul[i]),1,v);script(F_job_reset,toinst(&g_soul[j]),1,w);
 set_job(i,J[j].act,J[j].b);set_job(j,J[i].act,J[i].b);Job t=J[i];J[i].b=J[j].b;J[i].act=J[j].act;J[i].x=J[j].x;J[i].y=J[j].y;J[j].b=t.b;J[j].act=t.act;J[j].x=t.x;J[j].y=t.y;}
/* who has come of age goes to work where a parent works or worked: on a free place there if still without work, else by changing places with somebody without a family, so that every work place keeps the number the player set. Tried until 20 */
static void trades(void){for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||!(q->kid&TRADE)||q->age<18)continue;if(q->age>=20||q->war){q->kid&=~TRADE;continue;}if(q->camp||!isobj(g_soul[i])||!isobj(J[i].ac))continue;
  if(!isobj(J[i].b)){RV*v[1]={&J[i].ac};if(isobj(script(F_job_building,toinst(&g_soul[i]),1,v)))continue;} /* busy building something: later */
  if(follows(i)){q->kid&=~TRADE;continue;}
  for(int k=0;k<3&&q->kid&TRADE;k++){Per*m=master(q,k);if(!m)continue;RV b=place_at(m->wx,m->wy);if(!isobj(b))continue;RV w=get(b,N_work),c=get(b,N_build);if(!isobj(w)||(isobj(c)&&!(val(ask0(c,N_normal))>0.5))||val(ask0(w,N_stopped))>0.5)continue;
   int how=0;if(!isobj(J[i].b)&&val(ask0(w,N_short))>0.5){RV act=ask0(w,N_job_name);if(K(act)!=1||!str(act)[0])continue;
    set_job(i,act,b);J[i].b=b;J[i].act=act;J[i].x=val(ask0(b,N_cx));J[i].y=val(ask0(b,N_cy));how=1;}
   else if(isobj(J[i].b))for(int j=0;j<nP&&!how;j++)if(j!=i&&isobj(J[j].b)&&same_ref(J[j].b,b)&&!bound(j)&&!follows(j)){swap_jobs(i,j);how=2;}
   if(how){q->kid&=~TRADE;char s[200]="trade: ";cat(s,how==1?"took a free place":"changed places");cat(s," where ");cat(s,k==2?"the foster parent":m->male?"the father":"the mother");cat(s,m->seen?" works":" worked");
#ifdef PROBE
    cat(s,": ");cat(s,str(ask0(g_soul[i],N_name)));cat(s,", ");cat(s,str(J[i].act));RV*v[1]={&J[i].ac};cat(s,", now ");cat(s,str(script(F_job_get,toinst(&g_soul[i]),1,v)));cat(s,same_ref(script(F_job_building,toinst(&g_soul[i]),1,v),b)?", there":", NOT THERE");
#endif
    logs(s);}}}}
static void nearer_work(void){ /* families change places with singles who work nearer to their home; every work place keeps its number of workers */
 g_swaps=0;for(int i=0;i<nP;i++){RV u=UNDEF;J[i].b=u;if(!P[i].seen||P[i].war||P[i].age<18||P[i].camp||!isobj(g_soul[i]))continue;J[i].ac=ask0(g_soul[i],N_actor);if(!isobj(J[i].ac))continue;
  RV*v[1]={&J[i].ac};RV b=script(F_job_building,toinst(&g_soul[i]),1,v);if(!isobj(b)||!isobj(get(b,N_work)))continue;RV c=get(b,N_build);if(isobj(c)&&!(val(ask0(c,N_normal))>0.5))continue; /* builders stay */
  J[i].act=script(F_job_get,toinst(&g_soul[i]),1,v);J[i].b=b;J[i].x=val(ask0(b,N_cx));J[i].y=val(ask0(b,N_cy));}
 trades();static u8 fol[MAXP];for(int i=0;i<nP;i++)fol[i]=(u8)follows(i); /* they keep the family's work place */
 for(int r=3;r>=2;r--)for(int i=0;i<nP;i++){int h=g_ho[i];if(bound(i)!=r||h<0||!isobj(J[i].b)||fol[i])continue;double d=dist2(i,h);if(d<FAR*FAR)continue;
  int best=-1;double bd=0;for(int j=0;j<nP;j++){if(j==i||!isobj(J[j].b)||same_ref(J[i].b,J[j].b)||bound(j)>=r||fol[j])continue;double e=dist2(j,h);if(e>=d*.36)continue;if(bound(j))e+=1e12;if(best<0||e<bd){best=j;bd=e;}}
  if(best<0)continue;swap_jobs(i,best);g_swaps++;}
}

/* ---------- the list for the hooks ---------- */
static int on_patrol(int i){RV ac=ask0(g_soul[i],N_actor);if(!isobj(ac))return 0;RV*v[1]={&ac};const char*a=str(script(F_job_get,toinst(&g_soul[i]),1,v)),*b="work_patrol";while(*a&&*a==*b)a++,b++;return *a==*b;}
static void remember(int day){ /* day: a new day has begun, so choose who looks after the children */
 static u8 cut[MAXP],was[MAXP];if(day){for(int i=0;i<nP;i++)was[i]=P[i].seen&&P[i].war&&!P[i].camp&&isobj(g_soul[i])&&on_patrol(i);
  for(int i=0;i<nP;i++)if(was[i])P[i].pat=g_h>>1;hours(g_h>>1,cut);for(int i=0;i<nP;i++)P[i].cut=cut[i];}
 kin_refresh();nF=0;for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||!isobj(g_soul[i]))continue;Fam*f=&F[nF++];int h=g_ho[i],kh=h;if(q->age<18){Per*c=carer(q);kh=c?g_ho[c-P]:-1;}q->hx=kh<0?-1:(int)Ho[kh].x;q->hy=kh<0?0:(int)Ho[kh].y;f->soul=g_soul[i].i;f->s=g_soul[i];f->ac=ask0(g_soul[i],N_actor);f->res=0;f->kid=q->age<18;f->cut=q->cut;f->rank=(u8)patrol_rank(q,g_h>>1);f->due=q->due!=0;f->vet=vet(q);f->able=lost(q)>1&&q->age>=18;
  f->fixed=0;if(h>=0){f->b=Ho[h].b;f->res=(i64)toinst(&Ho[h].r);Per*b=per(q->sp),*m=here(q->mo)?per(q->mo):per(q->fa);f->fixed=(b&&b->seen&&g_ho[b-P]==h)||(q->own&&m&&g_ho[m-P]==h)||(f->vet&&Ho[h].wants==1);}}
}
/* gives the trait to veterans and takes them off their posts */
#define N_battle 0x863ca90
#define N_has_watch 0x845b578
#define N_my_watch 0x845b738
#define N_fire_guard 0x8459578
static void retire(void){for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||(!q->war&&q->age<60)||!isobj(g_soul[i]))continue;
 RV t=ask0(g_soul[i],N_traits);int has=val(ask1(t,N_has_trait,text(T[3].id)))>0.5,v=vet(q);if(v!=has)ask1(t,v?N_attach:N_detach,text(T[3].id));if(!v||q->camp)continue;
 RV ac=ask0(g_soul[i],N_actor);if(!isobj(ac))continue;if(on_patrol(i)){RV*w[1]={&ac};script(F_job_reset,toinst(&g_soul[i]),1,w);}
 RV b=get(ac,N_battle);if(isobj(b)&&val(ask0(b,N_has_watch))>0.5){RV g=ask0(b,N_my_watch);if(isobj(g))ask1(g,N_fire_guard,ac);}}}
/* the trait Orphan: from the loss of a parent until it has healed; for good when both were lost, as the work bonus is */
static void orphans(void){for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||!lost(q)||!isobj(g_soul[i]))continue;RV t=ask0(g_soul[i],N_traits);
 int has=val(ask1(t,N_has_trait,text(T[4].id)))>0.5,v=lost(q)>1||q->age<18||wound(q)>0;if(v!=has)ask1(t,v?N_attach:N_detach,text(T[4].id));}}
/* the trait Family: for everybody who has a relative to name; its hint is written for each person (kin.h) */
static void kinfolk(void){for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||!isobj(g_soul[i]))continue;RV t=ask0(g_soul[i],N_traits);
 int has=val(ask1(t,N_has_trait,text(T[5].id)))>0.5,v=has_kin(q);if(v!=has)ask1(t,v?N_attach:N_detach,text(T[5].id));}}
static void homes_pass(int day){g_moves=0;settle();if(!day)nearer_work();retire();orphans();kinfolk();remember(day);
 if(g_moves||g_swaps||g_apart){char s[120]="moved ";cati(s,g_moves);cat(s,", work places swapped ");cati(s,g_swaps);cat(s,", couples apart ");cati(s,g_apart);logs(s);}g_swaps=0;}

/* ---------- hooks ---------- */
static Script o_enough,o_move,o_choose,o_hours,o_patrol,o_parents,o_kind,o_place,o_fit;static int g_guard,g_cut;static RV g_hours;
/* "is there a bed for this person?" families keep theirs while the game moves people closer to their work */
static RV* h_enough(void*self,void*other,RV*r,int n,RV**a){COUNT(0);
 RV*x=o_enough(self,other,r,n,a);if(!g_v||!g_ready||n<1||!(val(*x)>0.5))return x;Fam*f=fam(a[0]->i);int no=f&&(f->kid||(g_guard&&f->fixed)),held=0,k=0;
 if(!no){for(int i=0;i<nF;i++)if(F[i].fixed&&F[i].res==(i64)self)held++;
  if(held){S_=self;O_=other;RV me=STRUCT(self),b=ask0(me,N_owner);k=(int)val(ask0(me,N_n_res));int cap=(int)val(ask0(b,N_places));no=g_guard?k+held>=cap:k>=cap;}}
 if(no){x->d=0;x->flags=0;x->kind=13;}return x;}
static RV* h_move(void*self,void*other,RV*r,int n,RV**a){COUNT(1);
 g_guard=1;RV*x=o_move(self,other,r,n,a);g_guard=0;if(!g_v||!g_ready)return x;S_=self;O_=other;
 for(int i=0;i<nF;i++)if(F[i].fixed){if(!(val(ask0(F[i].s,N_alive))>0.5))continue;RV h=ask0(F[i].s,N_home);if(same_ref(h,F[i].b))continue;RV q=get(F[i].b,N_res);if(!isobj(q))continue;if(isobj(h))ask1(get(h,N_res),N_del_res,F[i].s);ask1(q,N_add_res,F[i].s);}
 return x;}
/* one working hour less: only while this person decides what to do, since the hours belong to the work place */
static RV* h_choose(void*self,void*other,RV*r,int n,RV**a){COUNT(2);
 if(!g_v||!g_ready||n<1||g_cut)return o_choose(self,other,r,n,a);S_=self;O_=other;Fam*f=fam(ask0(*a[0],N_basic).i);if(!f||!f->cut)return o_choose(self,other,r,n,a);
 g_cut=1;RV*x=o_choose(self,other,r,n,a);if(g_cut==2){S_=self;O_=other;RV*v[1]={&g_hours};RV e=builtin(B_pop,1,v);e=numb(val(e)+1);RV*w[2]={&g_hours,&e};builtin(B_push,2,w);}g_cut=0;return x;}
static RV* h_hours(void*self,void*other,RV*r,int n,RV**a){COUNT(3);
 RV*x=o_hours(self,other,r,n,a);if(g_cut!=1||alen(*x)<2)return x;void*s=S_,*o=O_;S_=self;O_=other;g_hours=*x;RV*v[1]={&g_hours};RV e=builtin(B_pop,1,v);e=numb(val(e)-1);RV*w[2]={&g_hours,&e};builtin(B_push,2,w);g_cut=2;S_=s;O_=o;return x;}
/* the game takes the first suitable warrior of the list for a patrol, so the list is sorted.
   One of its arguments is a list of buildings: items are only compared with known people, never asked anything */
static Fam* whose(RV v){for(int i=0;i<nF;i++)if(same_ref(F[i].s,v)||same_ref(F[i].ac,v))return &F[i];return 0;}
static RV* h_patrol(void*self,void*other,RV*r,int n,RV**a){COUNT(4);
 if(g_v&&g_ready)for(int k=0;k<n;k++){RV l=*a[k];int c=alen(l);if(c<2||c>512)continue;static RV t[512];static u8 rk[512];S_=self;O_=other;int any=0;
  for(int i=0;i<c;i++){t[i]=item(l,i);Fam*f=whose(t[i]);rk[i]=f?f->rank:0;any|=rk[i];}
  if(!any)continue;for(int i=1;i<c;i++){RV x=t[i];u8 y=rk[i];int j=i;for(;j>0&&rk[j-1]>y;j--)t[j]=t[j-1],rk[j]=rk[j-1];t[j]=x;rk[j]=y;}
  RV*v[1]={&l};for(int i=0;i<c;i++)builtin(B_pop,1,v);for(int i=0;i<c;i++){RV*w[2]={&l,&t[i]};builtin(B_push,2,w);}}
 return o_patrol(self,other,r,n,a);}
/* women with child and veterans stay off patrol */
static RV* h_fit(void*self,void*other,RV*r,int n,RV**a){COUNT(8);RV*x=o_fit(self,other,r,n,a);if(!g_v||!g_ready||!(val(*x)>0.5))return x;for(int k=0;k<n;k++){Fam*f=isobj(*a[k])?whose(*a[k]):0;if(f&&(f->due||f->vet)){x->d=0;x->flags=0;x->kind=13;break;}}return x;}
/* veterans: not for watchtowers, not as bodyguards, no training, no squads; their number makes the training of others better */
static Script o_tower,o_guard1,o_guard2,o_train,o_army,o_exp;
static int old_hand(int n,RV**a){if(!g_v||!g_ready)return 0;for(int k=0;k<n;k++)if(isobj(*a[k])){Fam*f=whose(*a[k]);if(f&&f->vet)return 1;}return 0;}
static RV* h_tower(void*self,void*other,RV*r,int n,RV**a){return old_hand(n,a)?ret_num(r,0,13):o_tower(self,other,r,n,a);}
static RV* h_guard1(void*self,void*other,RV*r,int n,RV**a){return old_hand(n,a)?ret_num(r,0,13):o_guard1(self,other,r,n,a);}
static RV* h_guard2(void*self,void*other,RV*r,int n,RV**a){return old_hand(n,a)?ret_num(r,0,13):o_guard2(self,other,r,n,a);}
static RV* h_train(void*self,void*other,RV*r,int n,RV**a){return old_hand(n,a)?ret_undef(r):o_train(self,other,r,n,a);} /* the training ground for this warrior: none */
static RV* h_army(void*self,void*other,RV*r,int n,RV**a){ /* why this person cannot join a squad; the window shows the reason on the card */
 if(!old_hand(n,a))return o_army(self,other,r,n,a);S_=self;O_=other;RV h=text("hint_fam_no_army");RV*v[1]={&h};*r=script(0x2a0b5d0,self,1,v);return r;}
static RV* h_exp(void*self,void*other,RV*r,int n,RV**a){RV*x=o_exp(self,other,r,n,a);if(g_v&&g_ready){int b=vet_boost(veterans());if(b){double d=val(*x)*(1+b*.01);x->d=d;x->flags=0;x->kind=0;}}return x;}
/* whoever lost both parents learned early to stand alone: works a tenth faster. self: the person's status */
static Script o_speed;
static RV* h_speed(void*self,void*other,RV*r,int n,RV**a){COUNT(9);RV*x=o_speed(self,other,r,n,a);if(!g_v||!g_ready||(K(*x)!=0&&K(*x)!=7&&K(*x)!=10))return x;RV me=STRUCT(self),o=get(me,0x8404778);if(!isobj(o))return x;
 Fam*f=whose(o);if(f&&f->able){double d=val(*x)*1.1;x->d=d;x->flags=0;x->kind=0;}return x;}
/* children of the town are not children of lords: a hint of their own for the trait "Child", and no ACTION button in their window */
#define N_hint_name 0x84095a8
#define N_soul 0x8405a18
#define N_list 0x844dac8 /* list_of_traits */
#define N_appoint 0x8447328
#define N_clear 0x8508f88
static int is_text(RV v,const char*b){const char*a=str(v);while(*a&&*a==*b)a++,b++;return !*a&&!*b;}
static Script o_traits,o_actions;
static int has_field(RV o,const char*n){RV a=text(n);RV*v[2]={&o,&a};return val(builtin(B_has_field,2,v))>0.5;} /* groups of traits in the list have no hint of their own */
static int young(RV s){Fam*f=isobj(s)?whose(s):0;return f&&f->kid;}
static void own_hint(RV l,const char*was,const char*to,int deep){int c=alen(l);for(int i=0;i<c;i++){RV t=item(l,i);if(!isobj(t))continue; /* the window shows groups, which hold the traits */
 if(!deep&&has_field(t,"list_of_traits"))own_hint(get(t,N_list),was,to,1);if(!has_field(t,"hint_name")||!is_text(get(t,N_hint_name),was))continue;RV h=text(to);setvar(&t,N_hint_name,&h);}}
static RV* h_traits(void*self,void*other,RV*r,int n,RV**a){RV*x=o_traits(self,other,r,n,a);if(!g_v||!g_ready)return x;S_=self;O_=other;RV tr=STRUCT(self),o=ask0(tr,N_owner);
 if(young(o))own_hint(*x,"hint_kid","hint_fam_child",0);
 Per*q=isobj(o)&&whose(o)?per(id_of(o)):0;const char*k=q?kin_hint(q):0;if(k)own_hint(*x,T[5].hkey,k,0);return x;}
static RV* h_actions(void*self,void*other,RV*r,int n,RV**a){RV*x=o_actions(self,other,r,n,a);if(!g_v||!g_ready)return x;S_=self;O_=other;RV me=STRUCT(self);
 if(young(get(me,N_soul))){RV s=get(me,N_appoint);if(isobj(s))ask0(s,N_clear);}return x;}
/* the news of a birth speaks about lords (tutors): other words for the children of the town. The news of turning 12 and 18 come for lords only */
static Script o_news;static int g_bearing;
static RV* h_news(void*self,void*other,RV*r,int n,RV**a){static RV t[8];RV*w[8];
 if(!g_v||!g_ready||!g_bearing||n>8)return o_news(self,other,r,n,a);
 for(int i=0;i<n;i++){w[i]=a[i];const char*to=0;
  if(is_text(*a[i],"hint_nt_character_was_born"))to="hint_fam_born";
  if(to){t[i]=text(to);w[i]=&t[i];}}
 return o_news(self,other,r,n,w);}
/* where a child without a bed of its own sleeps: the game has a kind of place for this, 6, but gives it only to children of lords */
static RV kid_home(void*self){RV no=UNDEF,me=STRUCT(self),s=ask0(me,N_basic);Fam*f=isobj(s)?fam(s.i):0;Per*q=f&&f->kid?per(id_of(s)):0,*c=q?carer(q):0;if(!c)return no;RV p=soul(c->id);return isobj(p)?ask0(p,N_home):no;}
static RV* h_parents(void*self,void*other,RV*r,int n,RV**a){COUNT(5);
 if(g_v&&g_ready){S_=self;O_=other;RV h=kid_home(self);if(isobj(h)){*r=h;return r;}}
 return o_parents(self,other,r,n,a);}
static RV* h_kind(void*self,void*other,RV*r,int n,RV**a){COUNT(6);
 if(g_v&&g_ready){S_=self;O_=other;RV h=kid_home(self);if(isobj(h)){r->i=6;r->flags=0;r->kind=10;return r;}}
 return o_kind(self,other,r,n,a);}
static RV* h_place(void*self,void*other,RV*r,int n,RV**a){COUNT(7);
 if(g_v&&g_ready&&n>0&&val(*a[0])==6){S_=self;O_=other;RV h=kid_home(self);if(isobj(h)){*r=h;return r;}}
 return o_place(self,other,r,n,a);}
