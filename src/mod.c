/* Norland Family Mod: peasants and warriors court, marry and have children. The rules are in family.h. */
#define SYSTEM_DLL "avrt.dll"
#define MOD_FILE "family_mod"
#define FN(X) X(AvCreateTaskIndex) X(AvQuerySystemResponsiveness) X(AvQueryTaskIndexValue) X(AvRevertMmThreadCharacteristics) X(AvRtCreateThreadOrderingGroup) X(AvRtCreateThreadOrderingGroupExA) X(AvRtCreateThreadOrderingGroupExW) X(AvRtDeleteThreadOrderingGroup) X(AvRtJoinThreadOrderingGroup) X(AvRtLeaveThreadOrderingGroup) X(AvRtWaitOnThreadOrderingGroup) X(AvSetMmMaxThreadCharacteristicsA) X(AvSetMmMaxThreadCharacteristicsW) X(AvSetMmThreadCharacteristicsA) X(AvSetMmThreadCharacteristicsW) X(AvSetMmThreadPriority) X(AvSetMultimediaMode) X(AvTaskIndexYield) X(AvTaskIndexYieldCancel) X(AvThreadOpenTaskIndex)
#include "common.h"
#include "family.h"
#include "icons.h"
IMP int __stdcall ReadFile(void*,void*,u32,u32*,void*);
IMP int __stdcall DeleteFileA(const char*);
IMP u32 __stdcall GetFileSize(void*,u32*);
IMP u32 __stdcall GetEnvironmentVariableA(const char*,char*,u32);
IMP int __stdcall CreateDirectoryA(const char*,void*);
IMP void* __stdcall FindFirstFileA(const char*,void*);
IMP int __stdcall FindNextFileA(void*,void*);
IMP int __stdcall FindClose(void*);
IMP int __stdcall MoveFileExA(const char*,const char*,u32);
IMP void __stdcall GetSystemTimeAsFileTime(u64*);
IMP u32 __stdcall GetTickCount(void);

/* ---------- game calls that return a value ---------- */
#define K(v) ((v).kind&0xffffff)
#define OBJ(n) {{.i=0x0100000000000000ll|(n)},0,15}
#define STRUCT(s) {{.p=(s)},0,6}
static int isobj(RV v){return K(v)==6||K(v)==15;}
static double val(RV v){switch(K(v)){case 0:case 13:return v.d;case 7:return (int)v.i;case 10:return (double)v.i;}return 0;}
static const char* str(RV v){return K(v)==1&&v.p?*(char**)v.p:"";}
static void*S_,*O_; /* self and other of the running hook */
static RV get(RV o,u32 slot){RV r=UNDEF;if(isobj(o))getvar(&o,slot,&r);return r;}
static RV ask(RV o,u32 slot,int n,RV**a){RV m=get(o,slot),r=UNDEF;if(!isobj(m))return r;return *((RV*(*)(void*,void*,RV*,int,RV*,RV**))AT(0x5cafe60))(toinst(&o),O_,&r,n,&m,a);}
static RV ask0(RV o,u32 slot){return ask(o,slot,0,NULL);}
static RV ask1(RV o,u32 slot,RV a){RV*v[1]={&a};return ask(o,slot,1,v);}
static RV builtin(u32 slot,int n,RV**a){RV r=UNDEF;return *((RV*(*)(void*,void*,RV*,int,u32,RV**))AT(0x5cafd30))(S_,O_,&r,n,ID(slot),a);}
static RV script(u32 rva,void*self,int n,RV**a){RV r=UNDEF;return *((Script)AT(rva))(self,O_,&r,n,a);}
static RV text(const char*s){RV r=UNDEF;mkstr(&r,s);return r;} /* the game keeps the pointer: only literals and keep() */
static RV numb(double d){RV r=NUM(d);return r;}
/* texts given to the game must stay in memory for good, so equal ones are stored once */
static const char* keep(const char*s){static char pool[1<<20];static u32 at,tab[16384];static int used;u32 h=2166136261u;for(const char*p=s;*p;p++)h=(h^(u8)*p)*16777619u;
 for(u32 i=h&16383;;i=(i+1)&16383){if(!tab[i]){u32 n=len(s)+1;if(used>16000||at+n+1>sizeof pool)return NULL;if(!at)at=1;memcpy(pool+at,s,n);tab[i]=at;at+=n;used++;return pool+tab[i];}
  const char*a=pool+tab[i],*b=s;while(*a&&*a==*b)a++,b++;if(*a==*b)return pool+tab[i];}}
static void cati(char*d,i64 v){char t[24];int n=0;if(v<0){cat(d,"-");v=-v;}do t[n++]=(char)('0'+v%10);while(v/=10);d+=len(d);while(n)*d++=t[--n];*d=0;}
static u64 unhex(const char*s){u64 v=0;int n=0;for(;*s;s++,n++){int c=*s;c=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:99;if(c>15)return 0;v=v<<4|(u32)c;}return n==16?v:0;}
static RV uuid_text(u64 v){char s[17];for(int i=0;i<16;i++)s[i]="0123456789abcdef"[v>>(60-4*i)&15];s[16]=0;const char*k=keep(s);RV u=UNDEF;return k?text(k):u;}

/* names of the game's variables and methods */
#define N_souls_data 0x841b618
#define N_alive 0x8405f88
#define N_faction 0x8407298
#define N_strata 0x841a548
#define N_buildings 0x84379d8
#define N_filter 0x841aef8
#define N_is_res 0x86a8a60
#define N_storage 0x842ba88
#define N_factions 0x83f24b8
#define N_player 0x86b20a0
#define N_by_strata 0x841a588
#define N_all 0x844ba58        /* get_souls_filter(): everybody, children too */
#define N_to_array 0x841aae8
#define N_count 0x84d16a8
#define N_uuid 0x83f9618
#define N_by_uuid 0x8431d48
#define N_age 0x84308f8
#define N_gender 0x8439518
#define N_culture 0x841b3d8
#define N_set_culture 0x8402608
#define N_name 0x84b27b8
#define N_mood 0x8439b48
#define N_has_actor 0x842e4d8
#define N_actor 0x8431528
#define N_home 0x842f118
#define N_traits 0x8408578
#define N_minds 0x84318c8
#define N_has_trait 0x8405cb8
#define N_attach 0x8437838
#define N_detach 0x842e438
#define N_attach_mind 0x8430b98
#define N_set_strata 0x8433cd8
#define N_has_tags 0x84372d8
#define TAG_CONTRACT 131072 /* mercenary under contract */
#define TAG_EXPIRED 262144 /* contract over, leaving */
#define N_x 0x8449ee8
#define N_y 0x844a988
#define N_day 0x841ba48
#define N_hour 0x84844b8
#define N_minute 0x8439878
#define N_lexicon 0x842d9b8
#define N_entries 0x844e248
#define N_sprite 0x8407808
#define N_index 0x8405938
#define B_exists 0x8415d58
#define B_map_set 0x8524e58
#define B_map_find 0x8530178
#define B_map_delete 0x83fedd8
#define B_field_exists 0x845f3b8
#define N_hints 0x840b0d8
#define N_titles 0x844f5f8
#define N_links 0x8430828
#define N_lay_out 0x844a4d8
#define N_rich 0x8446dd8
#define N_rich_map 0x8430cc8
#define B_map_size 0x83fccf8
#define B_map_values 0x840f268
#define B_sprite_add 0x85266e8
#define B_array_get 0x84c5858
static RV item(RV arr,int i){RV n=numb(i);RV*v[2]={&arr,&n};return builtin(B_array_get,2,v);}
static int alive_object(int n){RV a=numb(n);RV*v[1]={&a};return val(builtin(B_exists,1,v))>0.5;}

/* ---------- settings ---------- */
/* one row each: name in the .ini, number of values, default, the values. g_: active, e_: being edited in the window */
#define SET(X) X(v,"enabled","Family",2,1,"Off","On") X(birth,"birth_rate","Birth Rate",4,2,"Off","Low","Normal","High") X(child,"childhood","Childhood",3,0,"Realistic (26 days)","Fast (13 days)","Born adult") \
 X(wed,"marriage","Marriage",3,1,"Slow","Normal","Fast") X(split,"divorce","Divorce",4,2,"Off","Low","Normal","High") X(old,"old_age","Old Age",4,2,"Off","Gentle","Normal","Harsh")
static void apply(void);
#define DEF(n,key,label,num,def,...) static int g_##n=def,e_##n;static const char*const T_##n[]={__VA_ARGS__};static const char* text_##n(void){return T_##n[e_##n];}\
 static void step_##n(int d){e_##n=(e_##n+(d>0?1:num-1))%num;} static void begin_##n(void){e_##n=g_##n;}\
 static void save_##n(void){if(g_##n==e_##n)return;char b[2]={(char)('0'+(g_##n=e_##n)),0};if(!WritePrivateProfileStringA("mod",key,b,g_ini))logs("ERROR: settings could not be written");apply();}
SET(DEF)
#define ROWS(n,key,label,num,def,...) {label,text_##n,step_##n,begin_##n,save_##n},
static const Row ROW[]={SET(ROWS)};
/* shown when the pointer rests on the row: what it does, what each value means, what is different from the game */
static const char*const HINTS[]={
 "Family Mod\nPeasants and warriors court, marry, share a home, have children and grow old.\n\nOn: the settings below are used.\nOff: nothing below happens. Families and children already in the town stay.\n\nWithout the mod: peasants never marry, have no children and do not die of old age. The town grows only by migration.",
 "Birth Rate\nHow often married couples have a child.\n\nOff: no new pregnancies. Children already expected are still born.\nLow: 40% fewer than Normal.\nNormal: the pace the mod is balanced for.\nHigh: 50% more than Normal.\n\nA child follows only from a night the couple spent together at home. Hunger, low mood, age and having no home lower the chance.\nWithout the mod: peasants have no children.",
 "Childhood\nHow long children grow before they start to work. A child joins the town at age 5 and works from 18. One year is 2 game days.\n\nRealistic: 26 game days.\nFast: 13 game days. Children age twice as fast.\nBorn adult: joins at age 18 and works at once.\n\nChildren need food and a place to sleep, and a parent works one hour less a day.\nWithout the mod: there are no peasant children.",
 "Marriage\nHow quickly single adults find a partner. Age, culture, distance and childhood friendship decide who fits whom.\n\nSlow: courting starts half as often as Normal.\nNormal: the pace the mod is balanced for.\nFast: courting starts twice as often.\n\nCouples who are already married are not affected.\nWithout the mod: peasants do not marry.",
 "Divorce\nHow often married couples part.\n\nOff: nobody divorces.\nLow: less than half as often as Normal.\nNormal: rare. The pace the mod is balanced for.\nHigh: 4 times as often as Normal.\n\nClose couples and couples with children part less often. An affair that is found out can end a marriage. Affairs themselves do not depend on this setting.\nWithout the mod: peasants do not marry.",
 "Old Age\nThe chance that a peasant of 60 or more dies of old age. It grows by a tenth with every year of life.\n\nOff: nobody dies of old age.\nGentle: 1% a day at 60.\nNormal: 2% a day at 60.\nHarsh: 4% a day at 60.\n\nOld peasants work until the end. Warriors of 60 become veterans: they stay at home, no longer fight, and help to train the others. The game itself decides when warriors and lords die.\nWithout the mod: peasants do not die of old age."};
_Static_assert(sizeof HINTS/sizeof*HINTS==sizeof ROW/sizeof*ROW,"one explanation for each row");
static void apply(void){static const double B_[]={0,.6,1,1.5},M_[]={.5,1,2},O[]={0,.5,1,2},D[]={0,.4,1,4};s_split=D[g_split];s_birth=B_[g_birth];s_marry=M_[g_wed];s_old=O[g_old];}

/* ---------- the mod's own files ---------- */
static char g_dir[600]; /* ...\Strategy\family_mod\ */
static int write_file(const char*path,const void*d,u32 n){char t[700];t[0]=0;cat(t,path);cat(t,".tmp");u32 w=0;void*h=CreateFileA(t,0x40000000,0,NULL,2,0x80,NULL);if(h==(void*)-1)return 0;
 int ok=WriteFile(h,d,n,&w,NULL)&&w==n;CloseHandle(h);if(ok&&MoveFileExA(t,path,1))return 1;DeleteFileA(t);return 0;}

/* ---------- children, births and veterans in the game's texts ---------- */
static int g_ready,g_day,g_min,g_bday,g_bn,g_bwed,g_bdead,g_bdiv; /* births, weddings, deaths and divorces of day g_bday */
static void count_from(int d){if(g_bday!=d){g_bday=d;g_bn=g_bwed=g_bdead=g_bdiv=0;}}
static void entry(RV map,const char*k,const char*t);
static void redraw(const char*k){ /* the game lays out each hint once and keeps the result: drop it and have it done again from the new text */
 RV d=*global(N_rich);if(!isobj(d))return;RV m=get(d,N_rich_map),a=text(k);if(K(m)==5)return;RV*v[2]={&m,&a};builtin(B_map_delete,2,v);ask1(d,N_lay_out,a);}
#define NKIN 32 /* hints for the families of single people, used in turn (kin.h) */
#define K8(a) a "0",a "1",a "2",a "3",a "4",a "5",a "6",a "7"
static const char*const KIN[NKIN]={K8("hint_fam_kin_0"),K8("hint_fam_kin_1"),K8("hint_fam_kin_2"),K8("hint_fam_kin_3")};
static void own_hints(void){ /* words that open a hint of ours: the game must know their names, or it shows them in red. Gone after a change of language, so looked at each time */
 static const char*const H2[18][2]={{"hint_fam_kids","Children"},{"hint_fam_births","Births"},{"hint_fam_grow","Growing Up"},{"hint_fam_veterans","Veterans"},{"hint_fam_no_army","Veteran"},{"hint_fam_child","Child"},{"hint_fam_born","A Child Is Born"},
  {"hint_trait_fam_born_here","Townborn"},{"hint_trait_fam_garrison_child","Garrison Child"},{"hint_trait_fam_two_peoples","Child of Two Peoples"},{"hint_trait_fam_veteran","Veteran"},{"hint_trait_fam_orphan","Orphan"},{"hint_trait_fam_family","Family"},{"hint_mind_fam_home1","Homeland"},{"hint_mind_fam_home2","Land of My Parents"},{"hint_mind_fam_home3","Land of My Ancestors"},{"hint_mind_fam_sorrow","Family Sorrow"},{"hint_mind_fam_joy","Family Happiness"}};
 RV l=*global(N_links),a=text(H2[0][0]);if(!isobj(l))return;RV*e[2]={&l,&a};if(val(builtin(B_field_exists,2,e))>0.5)return;
 RV h=ask0(*global(N_lexicon),N_hints);if(!isobj(h))return;RV t=get(h,N_titles);
 for(int i=0;i<18;i++){RV n=text(H2[i][0]),no=text("");RV*v[3]={&no,&n,&no};script(0x411cb60,toinst(&h),3,v); /* language, name, text */if(K(t)!=5)entry(t,H2[i][0],H2[i][1]);}
 for(int i=0;i<NKIN;i++){RV n=text(KIN[i]),no=text("");RV*v[3]={&no,&n,&no};script(0x411cb60,toinst(&h),3,v);if(K(t)!=5)entry(t,KIN[i],"Family");}
 script(0x411e230,toinst(&h),0,NULL);}
static int same_str(const char*a,const char*b){while(*a&&*a==*b)a++,b++;return *a==*b;}
#define BLUE "<color=16110239>" /* the game's own colours for men and women */
#define PINK "<color=13152241>"
static void of_each(char*s,int boys,int girls){
 if(boys){cat(s,BLUE);cati(s,boys);cat(s,boys>1?" boys</color>":" boy</color>");}if(boys&&girls)cat(s,", ");
 if(girls){cat(s,PINK);cati(s,girls);cat(s,girls>1?" girls</color>":" girl</color>");}}
static int kids_text(RV m){ /* how many children live here, and the hint that splits them by age and sex. The word that opens another hint also makes this one stay on screen: the game pins only hints with such a word */
 static const u8 TO[4]={5,10,14,17};static const char*const L[4]={"\n$ 0-5 years: ","\n$ 6-10 years: ","\n$ 11-14 years: ","\n$ 15-17 years: "};
 int c[4][2]={{0}},t[2]={0};for(int i=0;i<nP;i++)if(P[i].seen&&P[i].age<18){int j=0,g=!P[i].male;while(P[i].age>TO[j])j++;c[j][g]++;t[g]++;}
 static char s[900];static const char*last;s[0]=0;cat(s,"Young people of this town. They are <hint=hint_fam_grow>growing up</hint>.");
 if(t[0]+t[1]){cat(s,"\n$ <b>Total:</b> ");of_each(s,t[0],t[1]);}
 for(int j=0;j<4;j++){int n=c[j][0]+c[j][1];cat(s,L[j]);cat(s,"<b>");cati(s,n);cat(s,"</b>");if(n){cat(s," (");of_each(s,c[j][0],c[j][1]);cat(s,")");}}
 if(!last||!same_str(last,s))last=keep(s);if(last){entry(m,"hint_fam_kids",last);redraw("hint_fam_kids");}return t[0]+t[1];}
static const char* copy_past(char*s,const char*p,const char*what){ /* copies up to and with these words; when they are missing, nothing, and p stays */
 u32 w=len(what);for(const char*q=p;*q;q++){u32 i=0;while(i<w&&q[i]==what[i])i++;if(i<w)continue;
  u32 h=(u32)(q-p)+w,e=len(s);memcpy(s+e,p,h);s[e+h]=0;return p+h;}return p;}
/* the game's own texts with something of ours in them, in any language; given back when switched off */
/* add_...: writes the new beginning to s and returns the rest of the text; the text itself when nothing was added */
static void of_veterans(char*s){int n=veterans();cat(s,"Warriors of this town who are 60 or older. They keep their pay, food and place among the warriors, but live at home and no longer fight, stand guard or train.\n$ Experience at the <hint=hint_bld_training_ground>Training Ground</hint>: <b>+");cati(s,vet_boost(n));cat(s,"%</b>\n$ Each veteran at home adds 10%, up to 50%.");}
static void some(char*s,int n,const char*one,const char*many){if(n){if(s[0])cat(s,", ");cati(s,n);cat(s,n>1?many:one);}}
static void today(char*s){ /* what happened in the town's families since the morning */
 int now=g_bday==g_day,d=now?g_bdead:0;for(int i=0;i<nP;i++)d+=!P[i].seen&&P[i].homeless!=2&&gone(&P[i]); /* died a moment ago, not mourned yet */
 char t[200];t[0]=0;if(now){some(t,g_bwed," wedding"," weddings");some(t,g_bn," birth"," births");}some(t,d," death"," deaths");if(now)some(t,g_bdiv," divorce"," divorces");
 cat(s,t[0]?t:"no weddings, births or deaths");}
static const char* add_peasants(char*s,const char*orig,RV m){const char*p=copy_past(s,orig,"{peasant_inspired}");if(p!=orig){cat(s,"\n$ <hint=hint_fam_kids>Children:</hint> ");cati(s,kids_text(m));}
 const char*was=p;p=copy_past(s,p,"{migrants_arrive}");if(p!=was){cat(s,"\n$ Today: ");today(s);cat(s,"\n$ <hint=hint_fam_births>Births</hint> expected: ");cati(s,expected());}return p;}
static const char* add_warriors(char*s,const char*orig,RV m){const char*p=copy_past(s,orig,"{army_inspired}");if(p==orig)return p;cat(s,"\n$ <hint=hint_fam_veterans>Veterans:</hint> ");cati(s,veterans());
 char t[700];t[0]=0;of_veterans(t);const char*k=keep(t);if(k){entry(m,"hint_fam_veterans",k);redraw("hint_fam_veterans");}return p;}
static const char* add_title(char*s,const char*orig,RV m){int n=veterans();if(!n)return orig;cat(s,orig);cat(s," (VETERANS: ");cati(s,n);cat(s,")");return orig+len(orig);}
static const char* add_training(char*s,const char*orig,RV m){int n=veterans();if(!n)return orig;cat(s,orig);cat(s,"\n$ <hint=hint_fam_veterans>Veterans</hint> of the town: ");cati(s,n);cat(s,", experience <b>+");cati(s,vet_boost(n));cat(s,"%</b>.");return orig+len(orig);}
static const struct{const char*key;const char*(*add)(char*,const char*,RV);}LN[4]={{"hint_ico_peasant_new2",add_peasants},{"hint_ico_soldier_new2",add_warriors},{"menu.army.soldiers",add_title},{"hint_bld_training_ground",add_training}};
static void own_lines(void){
 static const char*mine[4],*orig[4];static char s[8192];RV m=get(*global(N_lexicon),N_entries);if(K(m)==5)return;own_hints();
 for(int i=0;i<4;i++){RV key=text(LN[i].key);RV*f[2]={&m,&key};RV v=builtin(B_map_find,2,f);const char*now=str(v);if(!now[0])continue;
  int same_text=mine[i]&&same_str(now,mine[i]);if(!same_text&&!(orig[i]=keep(now)))continue;const char*to=orig[i];
  if(g_v&&g_ready){if(len(to)>7600)continue;s[0]=0;const char*p=LN[i].add(s,to,m);if(p!=to){cat(s,p);const char*k=keep(s);if(k)to=k;}}
  if(to!=orig[i]||same_text){RV t=text(to);RV*e[3]={&m,&key,&t};builtin(B_map_set,3,e);if(LN[i].key[0]=='h')redraw(LN[i].key);}
  mine[i]=to==orig[i]?NULL:to;}
}

static void mood_texts(RV m);static void mood_types(void);
/* ---------- new traits and moods ---------- */
static const struct{const char*id,*key,*name,*hkey,*hint,*file;const u8*png;u32 n;}T[6]={
 {"fam_born_here","trait.fam_born_here","Townborn","hint_trait_fam_born_here","This resident was born and raised in this town.","born.png",icon_born,sizeof icon_born},
 {"fam_garrison_child","trait.fam_garrison_child","Garrison Child","hint_trait_fam_garrison_child","Born in this town to a warrior.","garrison.png",icon_garrison,sizeof icon_garrison},
 {"fam_two_peoples","trait.fam_two_peoples","Child of Two Peoples","hint_trait_fam_two_peoples","Born in this town to parents of different cultures.","two.png",icon_two,sizeof icon_two},
 {"fam_veteran","trait.fam_veteran","Veteran","hint_trait_fam_veteran","An old warrior who has served long enough. Lives at home, no longer fights, and helps to train the others at the Training Ground.","veteran.png",icon_veteran,sizeof icon_veteran},
 {"fam_orphan","trait.fam_orphan","Orphan","hint_trait_fam_orphan","Lost a parent before the age of 18.\n$ As an adult sadder, and slower to find a spouse. This is twice as strong if both parents died.\n$ Growing up with relatives and a marriage each halve it. A child of one's own, or the age of 30, ends it.\n$ Whoever lost both parents learned early to stand alone and works <b>10%</b> faster for life.","orphan.png",icon_orphan,sizeof icon_orphan},
 {"fam_family","trait.fam_family","Family","hint_trait_fam_family","This resident has relatives.","family.png",icon_family,sizeof icon_family}};
static const struct{const char*id,*key,*name,*hkey,*hint;double v;}H[3]={ /* moods; the game wants a trait of the same name, nobody gets it */
 {"fam_home1","mind.fam_home1","Homeland","hint_mind_fam_home1","Born in this town.",3},
 {"fam_home2","mind.fam_home2","Land of My Parents","hint_mind_fam_home2","A parent of this resident was born here too.",4},
 {"fam_home3","mind.fam_home3","Land of My Ancestors","hint_mind_fam_home3","The family has lived here for generations.",5}};
static void entry(RV map,const char*k,const char*t){RV a=text(k),b=text(t);RV*v[3]={&map,&a,&b};builtin(B_map_set,3,v);}
static void texts(void){ /* the game swaps its table when the language changes, so this is repeated */
 RV m=get(*global(N_lexicon),N_entries);if(K(m)==5)return;
 for(int i=0;i<6;i++){entry(m,T[i].key,T[i].name);entry(m,T[i].hkey,T[i].hint);}for(int i=0;i<3;i++){entry(m,H[i].key,H[i].name);entry(m,H[i].hkey,H[i].hint);}
 entry(m,"hint_fam_no_army","Warriors of 60 and more have served long enough. They stay at home and cannot join a squad.");
 entry(m,"hint_fam_child","A young resident under <b>18</b> years of age, born in this town to a peasant or warrior family.\n$ Lives at the parents' home and stays near them while <hint=hint_fam_grow>growing up</hint>.\n$ Does not work and cannot be given orders or an education.\n$ At <b>18</b> starts to work, if possible where a parent does, may marry and can be hired as a warrior.\n$ If both parents die, relatives or another family take the child in, and the children share the parents' money.");
 entry(m,"hint_fam_born","A new child of a peasant or warrior family. The parents look after the child, so no tutor is needed.\n\nThe child lives with the parents while <hint=hint_fam_grow>growing up</hint> and starts to work at 18.");
 mood_texts(m);entry(m,"hint_fam_grow","Children come to town at the age of 5 and live at their parents'. A year is 2 game days, or 1 if you chose a fast childhood. At 18 they start work and may marry.");entry(m,"hint_fam_births","<hint=hint_fam_kids>Children</hint> of the town's families. They are not counted as migrants.\nExpected: women who are with child now.");
}
static int has_trait_type(const char*id){RV a=text(id);RV*v[1]={&a};return val(script(0x5459aa0,S_,1,v))>0.5;}
static void trait_type(const char*id,const char*key){RV a=text(id),b=text(key);RV*v[2]={&a,&b};script(0x545a650,S_,2,v);}
static RV mood_type(const char*id){RV a=text(id);RV*v[1]={&a};return script(0x26364b0,S_,1,v);}
static void add_types(void){ /* needed before a save is read, or its people lose these traits */
 static RV spr[6]={UNDEF,UNDEF,UNDEF,UNDEF,UNDEF,UNDEF};if(!alive_object(12))return;texts();mood_types();
 for(int i=0;i<6;i++){
  if(!has_trait_type(T[i].id)){trait_type(T[i].id,T[i].key);RV a=text(T[i].id),b=text(T[i].hkey),c=numb(94);RV*v[2]={&a,&b},*w[2]={&a,&c},*x[1]={&a};script(0x545ca90,S_,2,v);script(0x545c5e0,S_,2,w);
   if(K(spr[i])==5){char p[700];p[0]=0;cat(p,g_dir);cat(p,T[i].file);if(write_file(p,T[i].png,T[i].n)){const char*k=keep(p);if(k){RV f=text(k),one=numb(1),no={{0},0,13},z=numb(0);RV*s[6]={&f,&one,&no,&no,&z,&z};spr[i]=builtin(B_sprite_add,6,s);}}} /* the window puts traits with the same frame number into one icon, so each gets its own; a picture of one frame shows that one for any number */
   if(K(spr[i])!=5&&!(K(spr[i])==0&&spr[i].d<0)){RV im=script(0x5388480,S_,1,x),z=numb(1000+i);if(isobj(im)){setvar(&im,N_sprite,&spr[i]);setvar(&im,N_index,&z);}}else logs("ERROR: an icon could not be loaded");}
  if(i<3&&!has_trait_type(H[i].id))trait_type(H[i].id,H[i].key);
  if(i<3&&!isobj(mood_type(H[i].id))){RV a=text(H[i].id),b=numb(H[i].v),c=text(H[i].key),d=text(H[i].hkey);RV*v[4]={&a,&b,&c,&d};script(0x26356c0,S_,4,v);}}
}

/* ---------- saving: one snapshot per game save, found again by the time and people in it ---------- */
typedef struct{u32 magic,per;int day,minute,np,nm,ns,h,boost,bday,bn,spare;u64 sum;}Head;
#define TOLD (1<<30) /* of Head.spare, above the counts of the day: the file says which losses the families have been told of */
#define MAGIC 0x314d464e
#define MAXS 16384
#define KEEP 1000
static u64 g_s[MAXS];static int g_ns; /* everybody in the world, sorted */
static int g_h; /* last half day done */
static u64 sum(const u8*p,u64 n){u64 h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
static u64 id_of(RV soul){return unhex(str(ask0(soul,N_uuid)));}
static RV souls(void){RV w=OBJ(22);return get(w,N_souls_data);}
static void world_ids(void){RV m=get(souls(),N_storage);g_ns=0;if(K(m)==5)return;RV*v[1]={&m};int n=(int)val(builtin(B_map_size,1,v));if(n<=0)return;RV a=builtin(B_map_values,1,v);
 for(int i=0;i<n&&g_ns<MAXS;i++){RV s=item(a,i);if(K(s)!=6)continue;u64 u=id_of(s);if(u)g_s[g_ns++]=u;}
 for(int g=g_ns/2;g;g/=2)for(int i=g;i<g_ns;i++){u64 x=g_s[i];int j=i;for(;j>=g&&g_s[j-g]>x;j-=g)g_s[j]=g_s[j-g];g_s[j]=x;}}
static int in_world(u64 u){int a=0,b=g_ns;while(a<b){int m=(a+b)/2;if(g_s[m]<u)a=m+1;else b=m;}return a<g_ns&&g_s[a]==u;}
static u8*g_buf;
#define BUF (sizeof(Head)+sizeof P+sizeof M+sizeof g_s)
static int buffer(void){if(!g_buf)g_buf=VirtualAlloc(NULL,BUF,0x3000,4);return g_buf!=NULL;}
typedef struct{u32 at,t[6],sz[2],r[2];char name[260],alt[14];}Find;
static int each_file(void(*f)(const char*path,const char*name)){char p[700];Find d;p[0]=0;cat(p,g_dir);cat(p,"*.fam");void*h=FindFirstFileA(p,&d);if(h==(void*)-1)return 0;int n=0;do{p[0]=0;cat(p,g_dir);cat(p,d.name);n++;if(f)f(p,d.name);}while(FindNextFileA(h,&d));FindClose(h);return n;}
static char g_eldest[260];
static void oldest(const char*p,const char*n){const char*a=n,*b=g_eldest;while(*a&&*a==*b)a++,b++;if(!g_eldest[0]||(u8)*a<(u8)*b){g_eldest[0]=0;cat(g_eldest,n);}} /* names begin with the time of writing */
static void snapshot(void){
 if(!buffer())return;world_ids();Head*d=(Head*)g_buf;memset(d,0,sizeof *d);d->magic=MAGIC;d->per=sizeof(Per);d->day=g_day;d->minute=g_min;d->np=nP;d->nm=nM;d->ns=g_ns;d->h=g_h;d->boost=f_boost;d->bday=g_bday;d->bn=g_bn;d->spare=TOLD|(g_bwed&1023)|(g_bdead&1023)<<10|(g_bdiv&1023)<<20;
 u8*q=g_buf+sizeof *d;memcpy(q,P,nP*sizeof(Per));q+=nP*sizeof(Per);memcpy(q,M,nM*sizeof(Pair));q+=nM*sizeof(Pair);memcpy(q,g_s,g_ns*8);q+=g_ns*8;d->sum=sum(g_buf+sizeof *d,(u64)(q-g_buf)-sizeof *d);
 u64 t;GetSystemTimeAsFileTime(&t);char p[700],x[17];for(int i=0;i<16;i++)x[i]="0123456789abcdef"[t>>(60-4*i)&15];x[16]=0;p[0]=0;cat(p,g_dir);cat(p,x);cat(p,".fam");
 if(!write_file(p,g_buf,(u32)(q-g_buf)))logs("ERROR: families could not be saved");
 for(int n=each_file(NULL);n>KEEP;n--){g_eldest[0]=0;each_file(oldest);p[0]=0;cat(p,g_dir);cat(p,g_eldest);if(!g_eldest[0]||!DeleteFileA(p))break;}
}
static int read_snap(const char*path){Head*d=(Head*)g_buf;u32 n=0;void*h=CreateFileA(path,0x80000000u,1,NULL,3,0x80,NULL);if(h==(void*)-1)return 0;int ok=ReadFile(h,g_buf,(u32)BUF,&n,NULL);CloseHandle(h);
 if(!ok||n<sizeof *d||d->magic!=MAGIC||d->per!=sizeof(Per)||d->np<0||d->np>MAXP||d->nm<0||d->nm>MAXM||d->ns<0||d->ns>MAXS)return 0;
 u64 b=(u64)d->np*sizeof(Per)+(u64)d->nm*sizeof(Pair)+(u64)d->ns*8;return n==sizeof *d+b&&sum(g_buf+sizeof *d,b)==d->sum;}
static char g_best[700],g_bname[260];static double g_score;
static void consider(const char*path,const char*name){ /* the same hour with the most of the same people wins; else the latest earlier snapshot sharing half the people */
 if(!read_snap(path))return;Head*d=(Head*)g_buf;int dt=(g_day-d->day)*1440+g_min-d->minute;if(dt<-2)return;
 u64*s=(u64*)(g_buf+sizeof *d+d->np*sizeof(Per)+d->nm*sizeof(Pair));int c=0;for(int i=0;i<d->ns;i++)c+=in_world(s[i]);int all=d->ns+g_ns-c;if(!all||c*2<d->ns)return;
 double sc=dt<=60?1e6*(1+(double)c/all)-dt:-dt+(double)c/all; /* within the hour the people decide: another run of the same town can have the same time */
 int later=0;const char*a=name,*b=g_bname;while(*a&&*a==*b)a++,b++;later=(u8)*a>(u8)*b;
 if(!g_best[0]||sc>g_score||(sc==g_score&&later)){g_score=sc;g_best[0]=g_bname[0]=0;cat(g_best,path);cat(g_bname,name);}
}
static void load_families(int h){
 nP=nM=0;f_boost=0;g_h=h;g_bday=g_bn=g_bwed=g_bdead=g_bdiv=0;g_best[0]=g_bname[0]=0;if(!buffer())return;world_ids();each_file(consider);
 if(!g_best[0]||!read_snap(g_best)){logs("no saved families for this game: starting new");return;}
 Head*d=(Head*)g_buf;u8*q=g_buf+sizeof *d;nP=d->np;nM=d->nm;memcpy(P,q,nP*sizeof(Per));memcpy(M,q+nP*sizeof(Per),nM*sizeof(Pair));if(!(d->spare&TOLD))for(int i=0;i<nP;i++)if(!P[i].seen)P[i].homeless=2; /* old losses of files from before mourning */f_boost=d->boost;g_h=d->h;g_bday=d->bday;g_bn=d->bn;g_bwed=d->spare&1023;g_bdead=d->spare>>10&1023;g_bdiv=d->spare>>20&1023;
 logs(g_score>=1e6?"families loaded":"families loaded from an earlier save");
}

/* ---------- reading the people ---------- */
static RV whole(i64 n){RV r=UNDEF;r.kind=10;r.i=n;return r;}
static int g_n[3],g_hungry,g_back;static u8 g_found[MAXP];
static RV soul(u64 id){RV u=UNDEF;return id?ask1(souls(),N_by_uuid,uuid_text(id)):u;}
static void see(RV o,int s){ /* one person of class s */
 u64 u=id_of(o);if(!u)return;
 if(s==2&&(val(ask1(o,N_has_tags,whole(TAG_CONTRACT)))>0.5||val(ask1(o,N_has_tags,whole(TAG_EXPIRED)))>0.5))return; /* mercenaries are left alone */
 Per*p=per(u);if(p&&g_found[p-P])return;g_n[s]++;if(!p&&!(p=add_per(u)))return;g_found[p-P]=1;
 p->age=(int)val(ask0(o,N_age));p->male=val(ask0(o,N_gender))<0.5;p->mood=(float)val(ask0(o,N_mood));
 u32 c=2166136261u;for(const char*t=str(ask0(ask0(o,N_culture),N_name));*t;t++)c=(c^(u8)*t)*16777619u;p->cul=c;
 int act=val(ask0(o,N_has_actor))>0.5;g_back+=p->seen&&p->war&&p->camp&&act;p->camp=!act;p->homeless=!isobj(ask0(o,N_home));p->wx=-1;p->wy=0;
 if(act&&p->age>=18){RV ac=ask0(o,N_actor);if(isobj(ac)){RV*v[1]={&ac};RV b=script(0xaa1610,toinst(&o),1,v);if(isobj(b)){p->wx=(int)val(get(b,N_x));p->wy=(int)val(get(b,N_y));}}}
 if(s==1)g_hungry+=val(ask1(ask0(o,N_traits),N_has_trait,text("starvation")))>0.5;
 p->war=s==2;
}
static int read_people(void){ /* 0: nothing readable now */
 RV w=OBJ(22),pf=get(get(w,N_factions),N_player);if(!isobj(pf))return 0;RV a[3];int n[3];
 for(int s=1;s<=2;s++){RV f=ask1(pf,N_by_strata,numb(s));if(!isobj(f))return 0;n[s]=(int)val(ask0(f,N_count));a[s]=ask0(f,N_to_array);if(s==1&&n[s]<=0)return 0;}
 int was=0,known=nP;for(int i=0;i<nP;i++)was+=P[i].seen&&P[i].war&&P[i].camp;
 memset(g_found,0,sizeof g_found);g_hungry=g_back=g_n[1]=g_n[2]=0;
 for(int s=1;s<=2;s++)for(int i=0;i<n[s];i++){RV o=item(a[s],i);if(K(o)==6)see(o,s);}
 /* for a while after loading the game leaves children born here out of its list: ask for them by number */
 for(int i=0;i<known;i++)if(P[i].seen&&!g_found[i]){RV o=soul(P[i].id);if(!isobj(o)||!(val(ask0(o,N_alive))>0.5))continue;
  RV f=ask0(o,N_faction);int s=(int)val(ask0(o,N_strata));if(K(f)==K(pf)&&f.i==pf.i&&(s==1||s==2))see(o,s);}
 /* children the game leaves out of its list and we do not know yet, as when the mod is added to a running town */
 {RV f=ask0(pf,N_all);if(isobj(f)){RV l=ask0(f,N_to_array);int k=(int)val(ask0(f,N_count));for(int i=0;i<k;i++){RV o=item(l,i);if(K(o)!=6||per(id_of(o))||!(val(ask0(o,N_alive))>0.5)||val(ask0(o,N_age))>=18)continue;int s=(int)val(ask0(o,N_strata));if(s==1)see(o,s);}}}
 for(int i=0;i<nP;i++)P[i].seen=g_found[i];
 if(was>0&&g_back*2>was)f_boost=g_h+4; /* the army is back, not lost */
 return 1;
}

#ifdef PROBE
static u32 g_calls[12]; /* test build only: how often each hook runs */
#define COUNT(i) g_calls[i]++
#else
#define COUNT(i) (void)0
#endif
#include "kin.h"
#include "town.h"
#include "life.h"
#include "love.h"
#include "anim.h"
#include "play.h"
#ifdef SCENE_UNIT_TEST
/* The test includes observe.h after defining its GameMaker mocks. */
static int sceneDay;
static void scene_forget(void);
static void scene_tick(int interrupt);
static void scene_sample(void);
#else
#include "scene/observe.h"
#endif

/* ---------- births ---------- */
static int bear(int mi,int h){ /* returns the number of children born */
 Per*m=&P[mi],*f=per(m->pf);u64 mid=m->id,fid=m->pf;RV ms=soul(mid),fs=soul(fid);if(!isobj(ms)){m->due=0;return 0;}
 int o=origin(m,f),g=gener(m,f),c=0;RV none=UNDEF;if(!isobj(fs))fs=none;
 for(int n=rnd()<.015?2:1;n--;){
  RV*v[2]={&fs,&ms};g_bearing=1;RV k=script(0x1be0010,toinst(&ms),2,v);g_bearing=0;if(!isobj(k)){logs("ERROR: a child was not created");break;}
  ask1(k,N_set_strata,numb(1));RV t=ask0(k,N_traits);ask1(t,N_detach,text("dummy_bastard"));ask1(t,N_attach,text(T[o].id));
  RV md=mood_type(H[g-1].id);if(isobj(md))ask1(ask0(k,N_minds),N_attach_mind,md);
  if(o==TWO_PEOPLES&&isobj(fs)){RV cu=ask0(rnd()<.5?ms:fs,N_culture);if(isobj(cu))ask1(k,N_set_culture,cu);}
  Per*q=add_per(id_of(k));if(q){q->mo=mid;q->fa=fid;q->gen=(u8)g;q->seen=1;if(f&&!f->seen&&died(f))q->kid=LOST;}
  if(g_child==2){ask1(k,N_set_age,numb(18));if(q){q->kid|=KID;q->age=18;Per*f=per(q->fa);if(m->war)q->cm=m->cmb?m->cmb:1;if(f&&f->war)q->cf=f->cmb?f->cmb:1;}}
  c++;}
 if(c){m->md+=4;Per*b=per(m->sp);if(b)b->md+=4;rejoice(m,f);if(mother_dies(m)){logs("a mother died in childbirth");die(ms);}}
 delivered(m,h);return c;
}
/* no message of our own: the game itself announces "A child is born: <name>" */

/* ---------- time ---------- */
static int famine_now(void){return g_hungry*5>=g_n[1];}
static void pass(int h){
 g_h=h;estates(1);if(!read_people())return;texts();count_from(h>>1);tidy(h);g_bdead+=g_died;read_homes();half_pass(h);int married=g_marry,born=0;g_bwed+=married;
 if(!(h&1)){int famine=famine_now();day_pass(h,famine);
  if(!famine){static int L[256];int cap=(g_n[1]+g_n[2])/20;if(cap<2)cap=2;if(cap>256)cap=256;int n=due_list(h,cap,L);for(int i=0;i<n;i++)born+=bear(L[i],h);}
  if(born){estates(1);read_people();read_homes();}
  life_day(h,famine);skills();int dead=bury();moods();grow(1);g_bn+=born;g_bdiv+=g_div;
  int cp=0;for(int i=0;i<nP;i++)cp+=P[i].seen&&P[i].sp;
  char s[400]="day ";cati(s,h>>1);cat(s,": peasants ");cati(s,g_n[1]);cat(s,", warriors ");cati(s,g_n[2]);cat(s,", veterans ");cati(s,veterans());cat(s,", couples ");cati(s,cp/2);cat(s,", new courting ");cati(s,g_court);cat(s,", broken up ");cati(s,g_part);cat(s,", talks ");cati(s,g_said);cat(s,", embraces ");cati(s,g_hugs);cat(s," (not: ");cati(s,g_nohug);cat(s,")");g_said=g_hugs=g_nohug=0;cat(s,", conceived ");cati(s,g_conc);
#ifdef PROBE
  cat(s," (of ");cati(s,g_try);cat(s,", chances add up to ");cati(s,(i64)(g_sum*100));cat(s,"%)");
#endif
  g_conc=g_try=0;g_sum=0;
  cat(s,", expected ");cati(s,expected());cat(s,", born ");cati(s,born);cat(s,", died of old age ");cati(s,dead);cat(s,", divorced ");cati(s,g_div);cat(s,", affairs ");cati(s,g_aff);if(famine)cat(s,", famine");logs(s);}
 estates(1);if(!read_people())return;read_homes();homes_pass(!(h&1));
 if(married){char s[60]="marriages: ";cati(s,married);logs(s);}
}
static Script o_step,o_save,o_load;
#ifdef PROBE
/* a pointer of our own for tests, read from family_mod.mouse, so the real one stays free */
typedef struct {int x,y;} Pt;static int (__stdcall*o_cur)(Pt*);
static int __stdcall h_cur(Pt*p){int x=(int)GetPrivateProfileIntA("t","x",-1,".\\family_mod.mouse");if(x<0)return o_cur(p);p->x=x;p->y=(int)GetPrivateProfileIntA("t","y",0,".\\family_mod.mouse");return 1;}
static void own_pointer(void){void*f=GetProcAddress(LoadLibraryA("user32.dll"),"GetCursorPos");u32 pe=*(u32*)(B+60),d=*(u32*)(B+pe+24+112+12*8),n=*(u32*)(B+pe+24+112+12*8+4),old;
 for(void**a=(void**)(B+d);(u8*)a<B+d+n;a++)if(*a==f){VirtualProtect(a,8,4,&old);o_cur=f;*a=h_cur;VirtualProtect(a,8,old,&old);logs("own pointer ready");return;}logs("own pointer: not imported");}
static void*g_box[2];static int g_nbox;static Script o_mark; /* click parts of the checkboxes of the open window, in order */
static RV* h_mark(void*self,void*other,RV*r,int n,RV**a){int k=0;while(k<g_nbox&&g_box[k]!=self)k++;if(k==g_nbox&&k<2)g_box[g_nbox++]=self;return o_mark(self,other,r,n,a);}
static void press(int k,void*other){RV r=UNDEF;if(k<g_nbox)((Script)AT(0x25af840))(g_box[k],other,&r,0,NULL);} /* what the game runs on a click */
#endif
static RV* h_step(void*self,void*other,RV*r,int n,RV**a){
 RV*x=o_step(self,other,r,n,a);static int tick,off;
#ifdef PROBE
 if(g_ready&&DeleteFileA("family_mod.open")){g_nbox=0;if(!o_mark)o_mark=hook(0x25af680,h_mark,5);cb_open(self,other,&(RV)UNDEF,0,0);}
 {static u32 k;if(g_ready&&++k%60==0){int d=(int)GetPrivateProfileIntA("t","d",0,".\\family_mod.menu");if(d&&DeleteFileA("family_mod.menu")){g_nbox=0;if(!o_mark)o_mark=hook(0x25af680,h_mark,5); /* opens the window like the menu button: with the code of the first mod */
  ((Script)((u8*)g_hub->row[0].text+d))(self,other,&(RV)UNDEF,0,0);}}}
 if(g_ready&&DeleteFileA("family_mod.ok"))cb_save(g_win,other,&(RV)UNDEF,0,0);if(g_ready&&DeleteFileA("family_mod.no"))cb_cancel(g_win,other,&(RV)UNDEF,0,0);
 if(g_ready&&DeleteFileA("family_mod.flip0"))press(0,other);if(g_ready&&DeleteFileA("family_mod.flip2"))press(1,other);
 if(g_ready&&DeleteFileA("family_mod.pass")){S_=self;O_=other;if(read_people()){read_homes();homes_pass(0);own_lines();logs("test: pass done");}}
 if(g_ready&&DeleteFileA("family_mod.save")){ROW[5].begin();ROW[5].step(1);logs(ROW[5].text());ROW[5].save();}
 {static u32 t0,k;k++;u32 t=GetTickCount();if(t-t0>10000){char s[300]="speed: steps in 10 s ";cati(s,k);cat(s,", game minute ");cati(s,g_min);cat(s,", calls");for(int i=0;i<10;i++){cat(s," ");cati(s,g_calls[i]);g_calls[i]=0;}logs(s);t0=t;k=0;
  S_=self;O_=other;static int orphaned;void*tf=g_ready&&!orphaned?CreateFileA("family_mod.orphan",0x80000000u,3,NULL,3,0x80,NULL):(void*)-1;if(tf!=(void*)-1){CloseHandle(tf); /* test only: both parents of two families die */
   for(int i=0;i<nP&&orphaned<2;i++){Per*q=&P[i];if(!q->seen||q->age>=18||!(here(q->mo)||here(q->fa)))continue;orphaned++;char z[300]="test: parents die of ";cat(z,str(ask0(soul(q->id),N_name)));logs(z);if(here(q->mo))die(soul(q->mo));if(here(q->fa))die(soul(q->fa));}}
if(g_ready)for(int i=0;i<nP;i++){Per*q=&P[i],*c;if(!q->seen||q->age>=18||here(q->mo)||here(q->fa)||!(c=carer(q)))continue; /* orphans: who raises them, and how far they are from that home */
   RV o=soul(q->id),w=soul(c->id),ac=ask0(o,N_actor);char z[300]="orphan ";cat(z,str(ask0(o,N_name)));cat(z,", raised by ");cat(z,str(ask0(w,N_name)));cat(z,kin(q,c)?" (kin), hour ":", hour ");cati(z,g_min/60%24);
   if(isobj(ac)&&q->hx>=0){double x=val(get(ac,N_x))-q->hx,y=val(get(ac,N_y))-q->hy;cat(z,", from home ");cati(z,(int)(x<0?-x:x));cat(z," ");cati(z,(int)(y<0?-y:y));}logs(z);}}}
#endif
if(++tick%6)return x;S_=self;O_=other;
 if(!alive_object(22)){g_ready=0;return x;} /* also when switched off: the next game is another one */

 RV me=STRUCT(self);int day=(int)val(get(me,N_day)),hour=(int)val(get(me,N_hour));if(hour<8)hour+=24; /* the game's day begins at 8:00: the night still belongs to the day before */
 g_day=day;g_min=hour*60+(int)val(get(me,N_minute));
 if(!g_ready){scene_forget();sceneDay=-1;}
 else if(!g_v)scene_tick(1);
 if(!g_v){if(!off){off=1;end_greetings();end_play();own_lines();}return x;}
 if(off){off=0;if(g_ready)own_lines();}
#ifdef PROBE
 if(g_ready){if(!o_bub)o_bub=hook(0x504f600,h_bub,7);watch_evening();test_hugs();test_weddings();test_family();}
#endif
 int h=day*2+(hour>=20);
 if(!g_ready){RV w=OBJ(22),pf=get(get(w,N_factions),N_player);if(!isobj(pf)||val(ask0(ask1(pf,N_by_strata,numb(1)),N_count))<1)return x;
  add_types();load_families(h);g_night=night_of;nNt=0;g_ntday=-1;nWd=nJoy=0;forget_play();g_conc=g_try=0;g_sum=0;g_ready=1;g_moods_new=1;memset(g_paid,0,sizeof g_paid);estates(1);if(read_people()){read_homes(); /* while loading, the game deals out the beds anew: bring couples together again at once */
   g_moves=0;settle();retire();orphans();kinfolk();remember(0);if(g_moves){char s[60]="after loading: moved ";cati(s,g_moves);logs(s);}grow(0);}own_lines();return x;}
 estates(0);static int shown;if(h>g_h){pass(h);own_lines();}else if(shown!=g_day)own_lines();
 night();weddings();feelings();children();
 scene_sample();
 shown=g_day;
 return x;
}
static RV* h_save(void*self,void*other,RV*r,int n,RV**a){if(g_ready){S_=self;O_=other;
 scene_tick(1);
 snapshot();}return o_save(self,other,r,n,a);}
static RV* h_load(void*self,void*other,RV*r,int n,RV**a){S_=self;O_=other;add_types();g_ready=nF=0;RV*x=o_load(self,other,r,n,a);g_ready=0;return x;} /* also when switched off, so saved traits stay */
static int mod_start(void*self){
 static const u8 a[]={0x48,0x89,0x5c,0x24,0x10,0x55},b[]={0x48,0x8b,0xc4,0x48,0x89,0x58,8},c[]={0x48,0x89,0x5c,0x24,8,0x44};
 static const struct{u32 at;u8 n;const char*b;void*to;void*from;}HK[]={
  {0x15ac130,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_enough,&o_enough},{0x2137050,7,"\x48\x8b\xc4\x48\x89\x58\x10",h_move,&o_move},{0x212bb50,5,"\x48\x89\x5c\x24\x08",h_choose,&o_choose},
  {0x1642890,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_hours,&o_hours},{0x3ce21a0,7,"\x48\x8b\xc4\x48\x89\x58\x10",h_patrol,&o_patrol},{0x5b36620,5,"\x48\x89\x5c\x24\x08",h_parents,&o_parents},{0x5b34870,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_kind,&o_kind},{0x5b37ac0,5,"\x48\x89\x5c\x24\x08",h_place,&o_place},{0x3ce0570,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_fit,&o_fit},{0x1c078a0,7,"\x48\x8b\xc4\x48\x89\x58\x10",h_scale,&o_scale},{0x489ede0,5,"\x48\x89\x5c\x24\x20",h_ill,&o_ill},
  {0x59205d0,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_tower,&o_tower},{0x1298e10,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_guard1,&o_guard1},{0x1299190,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_guard2,&o_guard2},
  {0x4892530,5,"\x48\x89\x5c\x24\x08",h_train,&o_train},{0x4d75a30,5,"\x48\x89\x5c\x24\x08",h_army,&o_army},{0x1de37c0,5,"\x48\x89\x5c\x24\x08",h_exp,&o_exp},{0x547b110,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_traits,&o_traits},{0x31769d0,5,"\x48\x89\x5c\x24\x08",h_actions,&o_actions},{0x2005410,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_news,&o_news},{0x1ca28b0,7,"\x48\x8b\xc4\x48\x89\x58\x08",h_speed,&o_speed}};
 enum{NHK=sizeof HK/sizeof*HK};
 if(!same(0x5badec0,a,6)||!same(0x2406ef0,b,7)||!same(0x240b0d0,c,6)||!name_call())return 0;for(int i=0;i<NHK;i++)if(!same(HK[i].at,(const u8*)HK[i].b,HK[i].n))return 0;
 u32 n=GetEnvironmentVariableA("LOCALAPPDATA",g_dir,400);if(!n||n>=400){logs("ERROR: no LOCALAPPDATA");return 0;}cat(g_dir,"\\Strategy\\family_mod\\");CreateDirectoryA(g_dir,NULL);
 u64 t;GetSystemTimeAsFileTime(&t);f_seed=(t^(u64)GetTickCount()<<32)*0x9e3779b97f4a7c15ull|1;
#define READ(n,key,label,num,def,...) {u32 v=(u32)GetPrivateProfileIntA("mod",key,def,g_ini);g_##n=v<num?(int)v:def;}
 SET(READ) apply();
#ifdef PROBE
 own_pointer();
#endif
 for(int i=0;i<NHK;i++)*(void**)HK[i].from=hook(HK[i].at,HK[i].to,HK[i].n);g_roof=roof;g_leave=part;g_wedded=newlyweds;g_dead=died;
 hook_names();o_step=hook(0x5badec0,h_step,5);o_save=hook(0x2406ef0,h_save,7);o_load=hook(0x240b0d0,h_load,5);
 int first=!g_hub->count;for(u32 i=0;i<sizeof ROW/sizeof*ROW;i++)add_row(&ROW[i],i?2:1,HINTS[i]);logs(first?"loaded first":"loaded after another mod");
#ifdef PROBE /* test build: also loads the test tool */
 LoadLibraryA("family_probe.dll");
#endif
 return 1;}
