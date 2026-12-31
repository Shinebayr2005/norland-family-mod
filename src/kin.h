/* the hint of the trait Family: who this resident's relatives are. Each person shown gets a hint name of its own out of NKIN, the oldest is used again */
static int is_friend(Per*a,Per*b){return a!=b&&b->seen&&friends(a,b);}
static int has_kin(Per*q){if(per(q->sp)||per(q->mo)||per(q->fa)||per(q->fo)||per(q->ct))return 1;for(int i=0;i<nP;i++)if(child_of(&P[i],q)||raised_by(&P[i],q))return 1;return 0;}
static void named(char*s,Per*b,int age){ /* name in the colour of the sex, age or what became of the person */
 const char*n=str(ask0(soul(b->id),N_name));cat(s,b->male?BLUE:PINK);cat(s,n[0]?n:"unknown");cat(s,"</color>");
 if(!b->seen)cat(s,gone(b)?" (died)":" (left the town)");else if(age){cat(s,age>1?" ":", ");cati(s,b->age);}}
static void one(char*s,const char*what,u64 id){Per*b=per(id);if(!b)return;cat(s,s[0]?"\n$ ":"$ ");cat(s,what);cat(s,": ");named(s,b,1);}
static void many(char*s,const char*what,const char*him,const char*her,int(*is)(Per*,Per*),Per*q){ /* the oldest first, eight at most */
 static u8 used[MAXP];memset(used,0,sizeof used);int n=0,all=0,m=0;for(int i=0;i<nP;i++)if(is(q,&P[i])){all++;m=P[i].male;}if(!all)return;
 cat(s,s[0]?"\n$ ":"$ ");cat(s,all>1?what:m?him:her);cat(s,": ");
 while(n<8&&n<all){int k=-1;for(int i=0;i<nP;i++)if(!used[i]&&is(q,&P[i])&&(k<0||P[i].age>P[k].age))k=i;if(k<0)break;used[k]=1;if(n++)cat(s,", ");named(s,&P[k],all>1?2:1);}
 if(all>n){cat(s," and ");cati(s,all-n);cat(s," more");}}
static int is_child(Per*q,Per*k){return child_of(k,q);}
static int is_ward(Per*q,Per*k){return k->seen&&raised_by(k,q)&&!child_of(k,q);}
static void kin_text(char*s,Per*q){Per*b;s[0]=0;
 if((b=per(q->sp))){one(s,b->male?"Husband":"Wife",q->sp);if(b->seen&&q->pdv)cat(s," (parting)");else if(b->seen&&q->lv>=.7f)cat(s," (close)");else if(b->seen&&q->lv<.3f)cat(s," (distant)");}else if(q->ct)one(s,"Courting",q->ct);
 one(s,"Mother",q->mo);one(s,"Father",q->fa);if(q->fo!=q->mo&&q->fo!=q->fa)one(s,"Raised by",q->fo);
 many(s,"Children","Son","Daughter",is_child,q);many(s,"Taken in","Taken in","Taken in",is_ward,q);many(s,"Brothers and sisters","Brother","Sister",sibling,q);many(s,"Friends","Friend","Friend",is_friend,q);
 if(q->due&&!q->camp)cat(s,"\n$ Expecting a child.");
 if(q->cut)cat(s,"\n$ Works one hour less today to care for the children.");
 if(q->war&&!q->camp){if(q->due)cat(s,"\n$ Is not sent on patrol until the child is born.");else if(kids_of(q->id,0,1))cat(s,"\n$ Is sent on patrol only when no others are free.");}
 if(!s[0])cat(s,"No relatives in this town.");}
/* the game keeps the pointer to a text, so each hint has two places and the one shown is never written over */
#define KINLEN 2400 /* 5 single lines and 4 of 8 names, each name with its colour below 60 letters */
static struct{u64 id;u32 t;u8 at;char s[2][KINLEN];}KH[NKIN];static u32 g_kin;
static void kin_write(int k){static char s[8192];Per*q=per(KH[k].id);if(!q||!q->seen)return;kin_text(s,q);if(len(s)>=KINLEN||same_str(s,KH[k].s[KH[k].at]))return;
 RV m=get(*global(N_lexicon),N_entries);if(K(m)==5)return;char*to=KH[k].s[KH[k].at^=1];to[0]=0;cat(to,s);entry(m,KIN[k],to);redraw(KIN[k]);}
static const char* kin_hint(Per*q){int k=0;for(int i=0;i<NKIN;i++){if(KH[i].id==q->id){k=i;break;}if(KH[i].t<KH[k].t)k=i;}KH[k].id=q->id;KH[k].t=++g_kin;kin_write(k);return KH[k].s[KH[k].at][0]?KIN[k]:0;}
static void kin_refresh(void){for(int i=0;i<NKIN;i++)if(KH[i].id)kin_write(i);}
