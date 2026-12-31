/* What children do by day. Those who are near each other play tag: one runs off, the others run after, and who catches the first one is the next to run.
   Now and then a child goes to see the parent at work and stays near for a while. Both use the game's own orders to follow somebody, to wait and to go somewhere.
   Only shown: nothing here is saved, uses rnd() or touches births. Needs the game calls of mod.c, love.h and anim.h. */
#define N_try 0x844ee78        /* c_activity.try_to_set_activity(name, priority, vars) */
#define N_prio_normal 0x8488bb8
#define N_reset 0x844d008      /* c_activity.reset_activity(): the game chooses anew */
#define N_f_target 0x844b3e8
#define N_f_speed 0x8416828
#define N_f_near 0x84165b8
#define N_w_time 0x8416ff8    /* waiting_duration */
#define N_map 0x84a8718        /* object 22 .__current_local_map */
#define N_graph 0x84b0948      /* .get_graph() */
#define N_node_at 0x84b2d08    /* .get_node_by_pos(x, y) */
#define N_r_duck 0x84180e8     /* is_use_duck_path */
#define N_t_node 0x841a758     /* target_graph_node */
#define N_node 0x84c56d8       /* actor.get_graph_node() */
#define F_minutes 0x3d8400    /* time_minutes(n) */
#define CAUGHT 150
#define BESIDE 260
#define RUN 220       /* the game stays within twice as far of the place where it began */
#define RUN_SPEED 1.05
#define CHASE_SPEED 1.4
#define PLAYERS 4
#define PLAY_NEAR 600
#define PLAY_TIME 36  /* game minutes */
#define PLAY_TURN 10 /* a turn ends when the leader is caught, or after this */
#define PLAY_REST 150 /* from the end of one game to the next of the same child */
#define VISIT_WAY 150 /* the longest way there */
#define VISIT_STAY 50
#define VISIT_FAR 5000
#ifdef PROBE /* the test town is attacked at ten: earlier and more often */
#define MORNING 0
#define EVENING (32*60)
#define VISITOR(x) 1
#define WAY_SPEED 5
#define VISIT_AT(x) (485+(x)/3%60)
#else
#define MORNING (9*60)
#define EVENING (19*60)
#define VISITOR(x) ((x)%3==0)
#define WAY_SPEED 1.1
#define VISIT_AT(x) (600+(x)/3%300)
#endif
typedef struct{u64 k[PLAYERS];int n,lead,turn,end;double x,y;} Game;
typedef struct{u64 k,to;int end,there;} Visit;
static Game Gm[8];static Visit Vi[12];static struct{u64 id;int t;}Rested[64];static int nGm,nVi,nRe;
static int hash(u64 id,int day){u32 x=(u32)id*2654435761u^(u32)(id>>32)^(u32)day*40503u;x^=x>>15;x*=2246822519u;x^=x>>13;return (int)(x&0x7fffffff);}
static int order(int i,const char*what,RV o,u32 prio){RV c=activity(i);if(!isobj(c))return 0;RV lib=OBJ(12),name=text(what),pr=get(lib,prio);RV*v[3]={&name,&pr,&o};ask(c,N_try,3,v);return streq(doing(i),what);}
static int follow(int i,int j,double speed,double near_){RV b=ask0(g_soul[j],N_actor);if(!isobj(b))return 0;
 RV o=builtin(B_new_object,0,NULL),sp=numb(speed),ne=numb(near_);setvar(&o,N_f_target,&b);setvar(&o,N_f_speed,&sp);setvar(&o,N_f_near,&ne);return order(i,"order_follow",o,N_prio_normal);}
static int stay(int i,int minutes){RV m=numb(minutes);RV*v[1]={&m};RV t=script(F_minutes,S_,1,v),o=builtin(B_new_object,0,NULL);setvar(&o,N_w_time,&t);return order(i,"order_waiting",o,N_prio_high);}
static int go_node(int i,RV w,double speed,u32 prio){if(K(w)==5||!isobj(w))return 0;RV o=builtin(B_new_object,0,NULL),sp=numb(speed),no=numb(0);setvar(&o,N_t_node,&w);setvar(&o,N_f_speed,&sp);setvar(&o,N_r_duck,&no);return order(i,"order_moving_to",o,prio);}
/* one long way: following somebody who moves about begins anew at each of his steps */
static int go_to(int i,int j){RV b=ask0(g_soul[j],N_actor);return isobj(b)&&go_node(i,ask0(b,N_node),WAY_SPEED,N_prio_high);}
/* to one of eight spots around the place of the game, not the nearest */
static int run(int i,Game*g,int now){static const signed char D[8][2]={{5,0},{4,4},{0,5},{-4,4},{-5,0},{-4,-4},{0,-5},{4,-4}};RV a=ask0(g_soul[i],N_actor),w=OBJ(22),m=get(w,N_map);if(!isobj(a)||!isobj(m))return 0;RV gr=ask0(m,N_graph);if(!isobj(gr))return 0;
 double ax=val(get(a,N_x)),ay=val(get(a,N_y));int h=hash(P[i].id,now);
 for(int k=0;k<8;k++){const signed char*d=D[(h+k)&7];double x=g->x+d[0]*RUN*.4,y=g->y+d[1]*RUN*.4;if((x-ax)*(x-ax)+(y-ay)*(y-ay)<(double)RUN*RUN)continue;
  RV nx=numb(x),ny=numb(y);RV*v[2]={&nx,&ny};RV to=ask(gr,N_node_at,2,v);int ok=go_node(i,to,RUN_SPEED,N_prio_normal);
#ifdef PROBE
  {char z[200];z[0]=0;cat(z,"run: kind ");cati(z,K(to));cat(z,isobj(to)?" obj ":" no ");cat(z," wanted ");cati(z,(i64)x);cat(z," ");cati(z,(i64)y);cat(z," from ");cati(z,(i64)ax);cat(z," ");cati(z,(i64)ay);cat(z,ok?" ok ":" refused ");cat(z,doing(i));logs(z);}
#endif
  if(ok)return 1;}return 0;}
static int ordered(int i){const char*a=doing(i);return streq(a,"order_follow")||streq(a,"order_waiting")||streq(a,"order_moving_to");}
static int idx(u64 id){Per*q=per(id);return q&&q->seen&&isobj(g_soul[q-P])&&!q->camp&&lives(q)?(int)(q-P):-1;}
static void halt(u64 id){int i=idx(id);if(i<0||!ordered(i))return;RV c=activity(i);if(isobj(c))ask0(c,N_reset);}
/* still with us: also in the moment between two orders */
static int at_play(int i){return calm(i)&&(ordered(i)||idle(i)||!doing(i)[0]);}
static int busy_child(u64 id){for(int g=0;g<nGm;g++)for(int k=0;k<Gm[g].n;k++)if(Gm[g].k[k]==id)return 1;for(int k=0;k<nVi;k++)if(Vi[k].k==id)return 1;return 0;}
static int rested(u64 id,int now){for(int k=0;k<nRe;k++)if(Rested[k].id==id)return now-Rested[k].t>=PLAY_REST||now<Rested[k].t;return 1;}
static void rest_now(u64 id,int now){int o=0;for(int k=0;k<nRe;k++){if(Rested[k].id==id){o=k;goto put;}if(Rested[k].t<Rested[o].t)o=k;}if(nRe<64)o=nRe++;put:Rested[o].id=id;Rested[o].t=now;}
static int free_child(int i){Per*q=&P[i];return q->seen&&q->age<18&&!q->camp&&q->md>GRIEF&&isobj(g_soul[i])&&lives(q)&&!busy_child(q->id)&&!waving(q->id)&&idle(i);}
static double apart(int i,int j){RV a=ask0(g_soul[i],N_actor),b=ask0(g_soul[j],N_actor);if(!isobj(a)||!isobj(b))return 1e12;double u=val(get(a,N_x))-val(get(b,N_x)),v=val(get(a,N_y))-val(get(b,N_y));return u*u+v*v;}
/* a trade near the houses: nobody follows a parent to the mine, the forest, the gallows or on patrol */
static int safe_work(int i){static const char*const NO[]={"work_patrol","work_miner","work_woodcutter","work_forester","work_mason","work_executor","work_gallows_inspector"};
 const char*a=doing(i),*w="work_";for(int k=0;k<5;k++)if(a[k]!=w[k])return 0;for(u32 k=0;k<sizeof NO/sizeof*NO;k++)if(streq(a,NO[k]))return 0;return calm(i);}
#ifdef PROBE
static void told(const char*what,int i,int j){char z[300];z[0]=0;cat(z,what);cat(z,str(ask0(g_soul[i],N_name)));cat(z,", age ");cati(z,P[i].age);cat(z,", doing ");cat(z,doing(i));if(j>=0){cat(z," -> ");cat(z,str(ask0(g_soul[j],N_name)));cat(z,", doing ");cat(z,doing(j));cat(z,", apart ");double d=apart(i,j),r=0;while(r*r<d)r+=10;cati(z,(i64)r);}
 RV a=ask0(g_soul[i],N_actor);cat(z," at ");cati(z,(i64)val(get(a,N_x)));cat(z," ");cati(z,(i64)val(get(a,N_y)));cat(z,", minute ");cati(z,g_min);logs(z);}
#else
#define told(a,b,c)
#endif
static void end_game(int g,int now){for(int k=0;k<Gm[g].n;k++){halt(Gm[g].k[k]);rest_now(Gm[g].k[k],now);}Gm[g]=Gm[--nGm];}
static void end_visit(int k){halt(Vi[k].k);Vi[k]=Vi[--nVi];}
static void end_play(void){while(nGm)end_game(0,g_day*1440+g_min);while(nVi)end_visit(0);}
static void forget_play(void){nGm=nVi=nRe=0;}
/* the leader of this turn runs off and the others run after him */
static void turn(Game*g,int*I,int now){int L=I[g->lead];g->turn=now+PLAY_TURN;halt(P[L].id);run(L,g,now);for(int k=0;k<g->n;k++)if(k!=g->lead){halt(P[I[k]].id);follow(I[k],L,CHASE_SPEED,60);}
 RV a=ask0(g_soul[L],N_actor);if(isobj(a))say(a,1,I_FRIEND,180);told("play: turn of ",L,I[!g->lead]);}
/* one player who is called away leaves the game; the game is over with fewer than two */
static int go_on(Game*g,int now){int I[PLAYERS],n=0,caught=-1;for(int k=0;k<g->n;k++){int i=idx(g->k[k]);
   if(i<0||P[i].age>=18||P[i].md<=GRIEF||!at_play(i)){if(i>=0){told("play: called away: ",i,-1);halt(g->k[k]);}rest_now(g->k[k],now);if(k<g->lead)g->lead--;else if(k==g->lead){g->lead=0;g->turn=now;}for(int j=k+1;j<g->n;j++)g->k[j-1]=g->k[j];g->n--;k--;continue;}I[n++]=i;}
 if(n<2||now>=g->end)return 0;int L=I[g->lead];
 for(int k=0;k<n;k++)if(k!=g->lead){if(apart(I[k],L)<CAUGHT*CAUGHT)caught=k;else if(!streq(doing(I[k]),"order_follow"))follow(I[k],L,CHASE_SPEED,60);}
 if(caught>=0&&now>=g->turn-PLAY_TURN+3){told("play: caught by ",I[caught],L);g->lead=caught;turn(g,I,now);}else if(now>=g->turn){g->lead=(g->lead+1)%n;turn(g,I,now);}else if(!streq(doing(L),"order_moving_to"))run(L,g,now);return 1;}
static void gather(int now){for(int i=0;i<nP&&nGm<8;i++){if(P[i].age>=18||!free_child(i)||!rested(P[i].id,now))continue;Game*g=&Gm[nGm];g->k[0]=P[i].id;g->n=1;g->lead=0;int I[PLAYERS]={i};
  for(int j=0;j<nP&&g->n<PLAYERS;j++)if(j!=i&&P[j].age<18&&free_child(j)&&rested(P[j].id,now)&&apart(i,j)<(double)PLAY_NEAR*PLAY_NEAR&&follow(j,i,CHASE_SPEED,60)){I[g->n]=j;g->k[g->n++]=P[j].id;}
  if(g->n<2)continue;g->end=now+PLAY_TIME;{RV a=ask0(g_soul[i],N_actor);g->x=val(get(a,N_x));g->y=val(get(a,N_y));}for(int k=0;k<g->n;k++){RV a=ask0(g_soul[I[k]],N_actor);if(isobj(a))say(a,1,I_FRIEND,240);if(k)told("play: ",I[k],i);}nGm++;turn(g,I,now);}}
/* one child in three goes on a given day, some time between ten and three */
static void visits(int now){for(int i=0;i<nP&&nVi<12;i++){Per*q=&P[i];if(!q->seen||q->age>=18)continue;int x=hash(q->id,g_day),t=VISIT_AT(x);if(!VISITOR(x)||g_min<t||g_min>=t+90||!rested(~q->id,now)||!free_child(i))continue;
  u64 who[3]={x&8?q->mo:q->fa,x&8?q->fa:q->mo,q->fo};int j=-1;for(int k=0;k<3&&j<0;k++)if(who[k]&&(j=idx(who[k]))>=0&&!safe_work(j))j=-1;if(j<0||apart(i,j)>(double)VISIT_FAR*VISIT_FAR||!go_to(i,j))continue;
  Visit*v=&Vi[nVi++];v->k=q->id;v->to=P[j].id;v->end=now+VISIT_WAY;v->there=0;told("visit: ",i,j);}} /* ~id: the last visit, id: the last game */
/* somebody runs from the enemy, fights or puts out a fire: no child begins anything new */
static int danger(void){for(int i=0;i<nP;i++){if(idx(P[i].id)<0)continue;const char*a=doing(i),*b="battle_";int k=0;while(k<7&&a[k]==b[k])k++;if(k==7||streq(a,"ambush_panic")||streq(a,"burning_panic")||streq(a,"firefight"))return 1;}return 0;}
static void children(void){static int last;int now=g_day*1440+g_min;if(now==last)return;last=now;int day=g_min>=MORNING&&g_min<EVENING;
 for(int g=0;g<nGm;g++)if(!day||!go_on(&Gm[g],now)){end_game(g--,now);}
 for(int k=0;k<nVi;k++){Visit*v=&Vi[k];int i=idx(v->k),j=idx(v->to);if(day&&now<v->end&&i>=0&&j>=0&&P[i].age<18&&at_play(i)&&(safe_work(j)||!doing(j)[0])){
   double d=apart(i,j);if(d<BESIDE*BESIDE){if(!v->there){v->there=1;rest_now(~v->k,now);v->end=now+VISIT_STAY;RV a=ask0(g_soul[i],N_actor);say(a,1,I_HEART,240);told("visit: there ",i,j);}if(!streq(doing(i),"order_waiting"))stay(i,10);}else if(d<900.*900){if(!streq(doing(i),"order_follow"))follow(i,j,1.1,110);}else if(!ordered(i)||streq(doing(i),"order_waiting"))go_to(i,j);continue;}
  if(i>=0&&j>=0)told("visit over: ",i,j);end_visit(k--);}
 if(g_min%5)return;
 for(int i=0;i<nP;i++)if(P[i].seen&&P[i].age<18&&!busy_child(P[i].id)&&idx(P[i].id)>=0&&ordered(i))halt(P[i].id); /* left over from a saved game */
 if(day&&!danger()){visits(now);gather(now);}
#ifdef PROBE
 if(!(g_min%30))for(int i=0;i<nP;i++)if(P[i].seen&&P[i].age<18&&idx(P[i].id)>=0)told("child: ",i,idx(P[i].mo));
#endif
}
