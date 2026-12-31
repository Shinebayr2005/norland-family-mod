/* the rules as a plain library for town.py */
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64;
void* memcpy(void*d,const void*s,u64 n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;return d;}
void* memset(void*d,int c,u64 n){u8*a=d;while(n--)*a++=(u8)c;return d;}
#include "../family.h"
#define X __declspec(dllexport)
X Per* people(void){return P;} X int* count(void){return &nP;} X int* boost(void){return &f_boost;} X int pairs(void){return nM;}
X void reset(u64 seed){nP=nM=0;g_night=0;g_conc=0;f_boost=0;f_seed=seed*0x9e3779b97f4a7c15ull|1;}
X int add(u64 id){return (int)(add_per(id)-P);}
X void t_tidy(int h){tidy(h);} X int t_half(int h){half_pass(h);return g_marry;} X void t_day(int h,int f,int*o){day_pass(h,f);o[0]=g_court;o[1]=g_part;o[2]=g_conc;g_conc=0;}
X void t_life(int h,int f,int*o){life_day(h,f);o[0]=g_div;o[1]=g_aff;} X int t_old(int*o,int c){return old_list(o,c);} X int t_kin(int a,int b){return kin(&P[a],&P[b]);} X double t_mood(int i){return family_mood(&P[i]);} X int t_dies(int m){return mother_dies(&P[m]);}
X int t_lost(int i){return lost(&P[i]);} X double t_wound(int i){return wound(&P[i]);} X double t_ease(int i){return ease(&P[i]);}
X double t_grief(int i,int z){return grief(&P[i],&P[z]);}
X void t_set(double b,double m,double o,double d){s_split=d;s_birth=b;s_marry=m;s_old=o;}
X int t_due(int h,int cap,int*o){return due_list(h,cap,o);} X int t_origin(int m,int f){return origin(&P[m],f<0?0:&P[f]);} X int t_gen(int m,int f){return gener(&P[m],f<0?0:&P[f]);} X void t_deliver(int m,int h){delivered(&P[m],h);}
static int seen(Per*q){return q->seen;}
X int t_heirs(int i,int*o){Per*h[32];int n=heirs(&P[i],seen,h,32);for(int k=0;k<n;k++)o[k]=(int)(h[k]-P);return n;} X int t_carer(int i){Per*c=carer(&P[i]);return c?(int)(c-P):-1;}
/* nights as the game part would tell them: by day and couple, one in three each */
static int g_t;static int fake(Per*q,Per*b){int t=(int)((q->id*31+b->id*17+g_t)%3)-1;return t>0?0:t;}
/* couples together are asked at once, during the night; the morning must not ask them again */
X void t_night(int h,int f){g_t=h;g_night=fake;for(int i=0;i<nP&&!f;i++){Per*q=&P[i],*b=per(q->sp);if(q->seen&&b&&(q->id*31+b->id*17+h)%3==2)conceive(q,b,h,CONCEIVE);}}
int __stdcall DllMain(void*h,u32 w,void*r){return 1;}
