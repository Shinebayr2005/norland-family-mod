/* Growing up, dying, skills and moods: puts the results of family.h into the game. */
#define N_skills 0x841c4b8
#define N_skills_data 0x84097d8
#define N_combat 0x8408cb8
#define N_level 0x841b318      /* get_unmodified_level */
#define N_set_level 0x86a4f10
#define N_set_age 0x842ccd8
#define N_detach_mind 0x844c348
#define N_mind_of 0x84425c8
#define N_render 0x844ba68
#define N_rescale 0x83fa1e8
#define N_show_scale 0x83fc0a8 /* hands the size on to the drawing code */
#define N_scale 0x83fcce8
#define N_scale_head 0x83fddd8
static RV combat(void){RV o=OBJ(12);return get(get(o,N_skills_data),N_combat);}
static int level(RV s,RV c){return (int)val(ask1(ask0(s,N_skills),N_level,c));}
/* warriors' children start with some of their parents' skill, and the game's nightly loss for peasants does not take it below that */
static void skills(void){RV c=combat();if(!isobj(c))return;for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||(!q->war&&!q->cb)||!isobj(g_soul[i]))continue;int l=level(g_soul[i],c);
  if(q->age>=18&&l<q->cb){RV n=numb(q->cb);RV*v[2]={&c,&n};ask(ask0(g_soul[i],N_skills),N_set_level,2,v);l=q->cb;}q->cmb=(u8)(l<0?0:l>255?255:l);}}
/* the game's own way to die of old age: the trait does the rest (funeral, message, freeing the home and the work place) */
static void die(RV s){if(isobj(s)&&val(ask0(s,N_alive))>0.5)ask1(ask0(s,N_traits),N_attach,text("dead_from_old_age"));}
static int bury(void){int L[64],cap=g_n[1]/50;if(cap<1)cap=1;if(cap>64)cap=64;int n=old_list(L,cap);for(int i=0;i<n;i++)die(g_soul[L[i]]);return n;}
/* ---------- family mood: one of these per person, renewed every day ---------- */
static const struct{const char*id,*key;int v;}FM[]={{"fam_m1","mind.fam_m1",-20},{"fam_m2","mind.fam_m2",-16},{"fam_m3","mind.fam_m3",-12},{"fam_m4","mind.fam_m4",-9},{"fam_m5","mind.fam_m5",-6},{"fam_m6","mind.fam_m6",-3},
 {"fam_m7","mind.fam_m7",2},{"fam_m8","mind.fam_m8",4},{"fam_m9","mind.fam_m9",6},{"fam_m10","mind.fam_m10",8},{"fam_m11","mind.fam_m11",10}};
#define NFM 11
static void mood_texts(RV m){for(int i=0;i<NFM;i++)entry(m,FM[i].key,FM[i].v<0?"Family Sorrow":"Family Happiness");
 entry(m,"hint_mind_fam_sorrow","A death in the family, a parent lost in childhood, or a spouse who is lost, unfaithful or away on a long campaign.");entry(m,"hint_mind_fam_joy","A close marriage, a wedding, a child, or a spouse back from war.");}
static void mood_types(void){for(int i=0;i<NFM;i++){if(!has_trait_type(FM[i].id))trait_type(FM[i].id,FM[i].key);
  if(!isobj(mood_type(FM[i].id))){RV a=text(FM[i].id),b=numb(FM[i].v),c=text(FM[i].key),d=text(FM[i].v<0?"hint_mind_fam_sorrow":"hint_mind_fam_joy");RV*v[4]={&a,&b,&c,&d};script(0x26356c0,S_,4,v);}}}
static int g_moods_new; /* after loading: take away every family mood that does not belong */
static void moods(void){RV t[NFM];for(int k=0;k<NFM;k++)t[k]=mood_type(FM[k].id);
 for(int i=0;i<nP;i++){Per*q=&P[i];if(!q->seen||!isobj(g_soul[i]))continue;double m=family_mood(q),bd=1.5;int k=0;
  if(q->age>=18)for(int j=0;j<NFM;j++){double d=FM[j].v-m;if(d<0)d=-d;if(d<bd||(d<2.1&&m<-3)){bd=d;k=j+1;}}
  if(k==q->mm&&!g_moods_new)continue;RV md=ask0(g_soul[i],N_minds);
  for(int j=0;j<NFM;j++)if(isobj(t[j])&&(g_moods_new||j+1==q->mm)&&j+1!=k&&K(ask1(md,N_mind_of,t[j]))!=5)ask1(md,N_detach_mind,t[j]);
  if(k&&isobj(t[k-1])&&K(ask1(md,N_mind_of,t[k-1]))==5)ask1(md,N_attach_mind,t[k-1]);q->mm=(u8)k;}
 g_moods_new=0;}
/* ---------- size: children grow little by little; the game knows only one size for all of them ----------
   Shares of an adult (whom the game draws at ADULT). The head grows less than the body, so the young have a big head on a small body. */
#define ADULT .82
static Script o_scale;
static RV* h_scale(void*self,void*other,RV*r,int n,RV**a){
 RV*x=o_scale(self,other,r,n,a);if(!g_v||!g_ready)return x;S_=self;O_=other;RV me=STRUCT(self),s=ask0(get(me,0x8404778),N_basic);if(!isobj(s))return x;Fam*f=fam(s.i);if(!f||!f->kid)return x;Per*q=per(id_of(s));if(!q||q->age>=18)return x;
 static const double G[][2]={{3,.50},{5,.55},{9,.70},{13,.83},{16,.94},{18,1}},HD[][2]={{3,.70},{5,.76},{9,.84},{13,.90},{16,.96},{18,1}};
 RV u=numb(ADULT*interp(q->age,G,6)),v=numb(ADULT*interp(q->age,HD,6));setvar(&me,N_scale,&u);setvar(&me,N_scale_head,&v);return x;}
/* ---------- names on the map: the game writes a name under lords and their children. A lord's child by a peasant or warrior goes without until 18.
   The game lists only lords as parents, so such a child has one. Some lords' children at the start of a game have one too: they are older than any child born since.
   No function decides this alone, so one call is redirected: where the game asks whether a character is visible before it places the name. */
#define NAME_AT 0x5a1af49
#define F_VAR 0x5cb40e0
#define N_char_soul 0x841ab28
#define N_mother 0x8642f60
#define N_father 0x8691ea0
static int h_named(void*who,u32 slot,u32 at,RV*out){
 int x=((int(*)(void*,u32,u32,RV*))AT(F_VAR))(who,slot,at,out);if(!g_v||!g_ready||!(val(*out)>0.5))return x;
 S_=O_=who;RV me=STRUCT(who),s=ask0(me,N_basic);if(!isobj(s))return x;double age=val(ask0(s,N_age));if(age>=18||age>5+g_day/2)return x;
 RV c=ask0(me,N_char_soul);if(isobj(c)&&isobj(ask0(c,N_mother))!=isobj(ask0(c,N_father))){RV no=NUM(0);*out=no;}
 return x;}
static int name_call(void){return B[NAME_AT]==0xe8&&*(int*)(B+NAME_AT+1)==F_VAR-(NAME_AT+5);}
static void hook_names(void){u8*t=B+NAME_AT,*st=g_page+g_used;g_used+=64;u32 old;put_jmp(st,h_named);
 VirtualProtect(t,5,0x40,&old);*(int*)(t+1)=(int)(st-(t+5));VirtualProtect(t,5,old,&old);FlushInstructionCache(GetCurrentProcess(),t,5);}
static void resize(int i){RV ac=ask0(g_soul[i],N_actor);if(isobj(ac)){RV c=get(ac,N_render);if(isobj(c)){ask0(c,N_rescale);ask0(c,N_show_scale);}}}
static void grow(int years){for(int i=0;i<nP;i++)if(P[i].seen&&P[i].age<20&&isobj(g_soul[i])){ /* up to 19: whoever has just come of age gets the adult size */
  if(years&&g_child==1&&P[i].age<17&&(g_h>>1)%2==0)ask1(g_soul[i],N_set_age,numb(++P[i].age)); /* fast childhood: every year counts twice */
  resize(i);}}
/* children catch typhus half as often */
static Script o_ill;
static RV* h_ill(void*self,void*other,RV*r,int n,RV**a){if(g_v&&g_ready&&n>0&&isobj(*a[0])){Fam*f=whose(*a[0]);if(f&&f->kid&&rnd()<.5)return ret_undef(r);}return o_ill(self,other,r,n,a);}
/* ---------- inheritance: the game leaves money and belongings on the dead until the funeral, and then they are gone ---------- */
#define N_inventory 0x8430408
#define N_get_money 0x849e138
#define N_change_money 0x8488958
#define N_inv_get 0x84cb908
#define N_inv_change 0x8437488
#define N_to_warehouse 0x86b1360
#define F_treasury 0x12c7160 /* budget_money_change */
#define NITEM 39
static int war_gear(int i){return (i>=6&&i<=13)||i==15;} /* armour, shields and weapons of war, but not the dagger: these stay with the body, as without the mod */
static u64 g_paid[64];static int g_npaid; /* the last dead whose things are given away */
static int lives(Per*q){if(!q->seen)return 0;RV s=soul(q->id);return isobj(s)&&val(ask0(s,N_alive))>0.5;}
static void put(RV inv,int i,double x){RV a=numb(i),b=numb(x);RV*v[2]={&a,&b};ask(inv,N_inv_change,2,v);}
static double amount(RV inv,int i){return val(ask1(inv,N_inv_get,numb(i)));}
static void estate(Per*q){ /* asked for everybody again and again; does something once for each dead person */
 if(!q->seen)return;for(int i=0;i<64;i++)if(g_paid[i]==q->id)return;RV s=soul(q->id);if(!isobj(s)||val(ask0(s,N_alive))>0.5)return;
 g_paid[g_npaid++&63]=q->id;RV inv=ask0(s,N_inventory);if(!isobj(inv))return;
 Per*h[32];RV to[32];int n=heirs(q,lives,h,32),m=0;for(int i=0;i<n;i++){RV x=ask0(soul(h[i]->id),N_inventory);if(isobj(x)){h[m]=h[i];to[m++]=x;}}n=m;
 double gold=val(ask0(inv,N_get_money));char t[400]="estate: gold ";cati(t,(int)gold);cat(t,", heirs ");cati(t,n);
 if(!n){if(q->camp){logs(t);return;}double g[NITEM];for(int i=0;i<NITEM;i++)if((g[i]=war_gear(i)?amount(inv,i):0)>0)put(inv,i,-g[i]);ask0(inv,N_to_warehouse); /* everything but the money */
  if(gold>0){ask1(inv,N_change_money,numb(-gold));RV b=numb(gold);RV*v[1]={&b};script(F_treasury,S_,1,v);}
  for(int i=0;i<NITEM;i++)if(g[i]>0)put(inv,i,g[i]);cat(t,", to the town");logs(t);return;}
 if(gold>0){ask1(inv,N_change_money,numb(-gold));double each=(double)(int)(gold/n),rest=gold-each*n;for(int i=0;i<n;i++){double x=each+(i?0:rest);if(x>0)ask1(to[i],N_change_money,numb(x));}}
 /* things go round among the grown heirs; if all are children, to whoever raises the first of them */
 int big=0,k=0;for(int i=0;i<n;i++)if(h[i]->age>=18)to[big++]=to[i];if(!big){Per*c=carer(h[0]);RV x;if(c&&lives(c)&&isobj(x=ask0(soul(c->id),N_inventory)))to[big++]=x;}
 if(big)for(int i=0;i<NITEM;i++){if(war_gear(i))continue;double a=amount(inv,i);if(a<=0||a>1000)continue;put(inv,i,-a);while(a>0){double x=a<1?a:1;put(to[k++%big],i,x);a-=x;}}
#ifdef PROBE
 cat(t,": ");cat(t,str(ask0(s,N_name)));cat(t," >");for(int i=0;i<n&&i<4;i++){cat(t," ");cat(t,str(ask0(soul(h[i]->id),N_name)));cat(t,h[i]->age<18?"(child)":"");}
#endif
 logs(t);}
static void estates(int all){static int at;if(nP<1)return;for(int i=all?nP:4;i--;){if(++at>=nP)at=0;estate(&P[at]);}}
