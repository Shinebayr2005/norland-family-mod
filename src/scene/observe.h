/* The normal Family Mod night owns conception. */
#include "slots.h"
_Static_assert(sizeof(Per)==168,"Family Mod save format");
static int scene_num(RV r){
 return K(r)==0||K(r)==13||K(r)==7||K(r)==10;
}
static int scene_flag(RV r){
 return scene_num(r)&&(val(r)==0||val(r)==1)?(int)val(r):-1;
}
static int scene_adult(RV s,int rank){
 if(K(s)!=6||val(ask0(s,N_strata))!=rank||scene_flag(ask0(s,N_alive))!=1||
    scene_flag(ask0(s,N_has_actor))!=1)return 0;
 RV age=ask0(s,N_age);
 return scene_num(age)&&val(age)>=18&&scene_flag(ask0(s,SC_is_kid))==0;
}
/* Experimental. Track one couple at a time. Only numeric identity keys survive
   a tick. Re-read the residence reservation before every positioning call. */
typedef struct { RV actor,render,anim,bed; } SceneSide;
static struct {
 u64 owners[2],beds[2],renders[2];
 u64 offsetId;
 u64 depthId;
 RV originalZ;
 RV originalX,originalY;
 double appliedX,appliedY;
 int day,minute,active,stopping,mask,posed,failed,missing,changed;
} pairScene;
static int equal_obj(RV a,RV b){return K(a)==6&&a.p&&K(b)==6&&a.p==b.p;}
static int scene_idle(RV a,RV empty){
 RV next=get(a,SC___animation_next);
 return equal_obj(get(a,SC___animation_current),empty)&&
  (K(next)==5||equal_obj(next,empty))&&scene_flag(get(a,SC___is_need_to_reset_animation))==0;
}
static int scene_side(u64 id,SceneSide *s){
 RV p=soul(id);if(!scene_adult(p,1)||id_of(p)!=id)return 0;
 s->actor=ask0(p,N_actor);if(!isobj(s->actor))return 0;
 s->render=get(s->actor,SC_c_render);
 RV animations=get(s->actor,SC_c_animations);
 if(!isobj(animations)||K(s->render)!=6||!s->render.p)return 0;
 s->anim=ask0(animations,SC_get_actions_animator);
 if(!equal_obj(s->anim,get(animations,SC___actions_animator)))return 0;
 RV house=ask0(p,N_home),idValue=get(s->actor,SC_id);
 s->bed=(RV)UNDEF;
 if(isobj(house)&&(scene_num(idValue)||K(idValue)==15))
  s->bed=ask1(get(house,N_res),SC_get_taken_node_by_actor,idValue);
 return 1;
}
static int at_node(SceneSide *s,RV node){return equal_obj(ask0(s->actor,SC_get_graph_node),node);}
/* ComponentRender.set_sleep looks up GraphNodeTypeBed at 1c12e3f.
   Do not touch the graph, its height, or the reservation. */
static int scene_floor(RV bed){
 if(K(bed)!=6||!bed.p||!isobj(get(bed,SC_get_attached_type_by_name)))return 0;
 RV type=ask1(bed,SC_get_attached_type_by_name,text("GraphNodeTypeBed"));
 if(K(type)!=6||!type.p)return 0;
 RV floor=get(type,SC_bed_floor);
 return scene_num(floor)&&(val(floor)==1||val(floor)==2)?(int)val(floor):0;
}
/* ActorVisualBatchStep reads relative_pos again each frame. Change only
   the selected bunk's visual offset, never the graph coordinates. */
static int scene_offset(RV bed,int restore){
 if(K(bed)!=6||!bed.p||(u64)bed.i!=pairScene.beds[0]||
    !isobj(get(bed,SC_get_attached_type_by_name)))return 0;
 RV type=ask1(bed,SC_get_attached_type_by_name,text("GraphNodeTypeBed"));
 if(K(type)!=6||!type.p)return 0;
 RV pos=get(type,SC_relative_pos);
 if(K(pos)!=6||!pos.p)return 0;
 RV x=get(pos,N_x),y=get(pos,N_y);
 if(!scene_num(x)||!scene_num(y))return 0;
 if(restore){
  if((u64)pos.i!=pairScene.offsetId)return 0;
  if(pairScene.depthId){
   if((u64)type.i!=pairScene.depthId)return 0;
   RV z=get(type,SC_additional_z);
   if(!scene_num(z))return 0;
   if(val(z)==val(pairScene.originalZ)-60){
    setvar(&type,SC_additional_z,&pairScene.originalZ);
    z=get(type,SC_additional_z);
    if(!scene_num(z)||val(z)!=val(pairScene.originalZ))return 0;
   }
   pairScene.depthId=0;
  }
  if(val(x)==pairScene.appliedX&&val(x)!=val(pairScene.originalX)){
   setvar(&pos,N_x,&pairScene.originalX);
   RV back=get(pos,N_x);
   if(!scene_num(back)||val(back)!=val(pairScene.originalX))return 0;
  }
  if(val(y)==pairScene.appliedY&&val(y)!=val(pairScene.originalY)){
   setvar(&pos,N_y,&pairScene.originalY);
   RV back=get(pos,N_y);
   if(!scene_num(back)||val(back)!=val(pairScene.originalY))return 0;
  }
  pairScene.offsetId=0;
  logs("scene bunk offset released");
  return 1;
 }
 RV dir=get(type,SC_sleep_direction);
 if(!scene_num(dir)||!(val(y)>-512&&val(y)<512))return 0;
 int lower=scene_floor(bed)==1;
 double dx=val(dir)==180?-42:val(dir)==0?42:0;
 if(!lower&&!dx)return 1;
 if(!(val(x)>-512&&val(x)<512))return 0;
 pairScene.originalX=x;
 pairScene.appliedX=val(x)+dx;
 pairScene.originalY=y;
 pairScene.offsetId=(u64)pos.i;
 pairScene.appliedY=val(y)+(lower?(dx?20:val(dir)==270?48:55):0);
 if(dx){
  RV shift=numb(pairScene.appliedX);
  setvar(&pos,N_x,&shift);
  RV back=get(pos,N_x);
  if(!scene_num(back)||val(back)!=pairScene.appliedX)return 0;
 }
 if(!lower)return 1;
 /* Keep the cap behind the upper blanket without pushing the feet out. */
 if(val(dir)==270){
  RV z=get(type,SC_additional_z);
  if(!scene_num(z)||!(val(z)>-512&&val(z)<512))return 0;
  pairScene.originalZ=z;
  pairScene.depthId=(u64)type.i;
  RV depth=numb(val(z)-60);
  setvar(&type,SC_additional_z,&depth);
  RV back=get(type,SC_additional_z);
  if(!scene_num(back)||val(back)!=val(depth))return 0;
 }
 RV shifted=numb(pairScene.appliedY);
 setvar(&pos,N_y,&shifted);
 RV check=get(pos,N_y);
 return scene_num(check)&&val(check)==pairScene.appliedY;
}
static int scene_pose(SceneSide *s,int pose,RV node){
 RV kind=numb(pose);RV*args[2]={&kind,&node};
 ask(s->render,SC_set_sleep,2,args);
 return at_node(s,node)&&scene_flag(get(s->render,SC___sleeping_in_bed))==pose;
}
static int scene_together(SceneSide *s){
 if(!at_node(s,s->bed)||!at_node(s+1,s->bed))return 0;
 for(int k=0;k<2;k++){
  u32 key=k?N_y:N_x;RV a=get(s->actor,key),b=get(s[1].actor,key);
  if(!scene_num(a)||!scene_num(b)||val(a)!=val(b))return 0;
 }
 return 1;
}
static int scene_playing(SceneSide *s,RV native){
 return equal_obj(get(s->anim,SC___animation_current),native);
}
static int scene_ok(int i,int j){
 Per *p=P+i,*q=P+j;
 return i!=j&&p->seen&&q->seen&&p->age>=18&&q->age>=18&&
  !p->camp&&!q->camp&&!p->war&&!q->war&&p->sp==q->id&&q->sp==p->id&&
  g_ho[i]>=0&&g_ho[i]<nHo&&g_ho[i]==g_ho[j]&&
  id_of(g_soul[i])==p->id&&id_of(g_soul[j])==q->id&&
  abed(i,j)&&calm(i)&&calm(j);
}
static void scene_forget(void){memset(&pairScene,0,sizeof pairScene);}
static void scene_tick(int interrupt){
 if(!pairScene.active)return;
 SceneSide s[2];int live[2],ready=1;Per *p[2];
 RV *n=global(SC___animation_sex);
 if(!n||K(*n)!=6||!n->p){
  if(pairScene.offsetId)for(int k=0;k<2;k++)
   if(scene_side(pairScene.owners[k],s+k)&&scene_offset(s[k].bed,1))break;
  pairScene.stopping=1;
  return;
 }
 for(int k=0;k<2;k++){
  p[k]=per(pairScene.owners[k]);
  live[k]=scene_side(pairScene.owners[k],s+k)&&(u64)s[k].render.i==pairScene.renders[k];
  if(!p[k]||!live[k]||K(s[k].bed)!=6||(u64)s[k].bed.i!=pairScene.beds[k]||
     !scene_playing(s+k,*n)||scene_flag(get(s[k].render,SC___is_censor_enable))!=1||
     scene_flag(get(s[k].render,SC___is_naked))!=1||
     scene_flag(get(s[k].render,SC___sleeping_in_bed))!=1)ready=0;
 }
 /* 40 game minutes approximates the measured Lord window. */
 if(!interrupt&&!pairScene.stopping&&ready&&g_day==pairScene.day&&
    g_min>=pairScene.minute&&g_min-pairScene.minute<40&&
    scene_ok((int)(p[0]-P),(int)(p[1]-P))&&scene_together(s))return;
 for(int k=0;k<2&&pairScene.offsetId;k++)if(live[k]){
  if(!scene_offset(s[k].bed,1))scene_offset(ask0(s[k].actor,SC_get_graph_node),1);
 }
 if(!pairScene.stopping){
  char line[128]="scene stopping after minutes=";cati(line,(g_day-pairScene.day)*1440+g_min-pairScene.minute);
  cat(line,interrupt?" interrupted":ready?" time or activity":" actor state changed");logs(line);
 }
 pairScene.stopping=1;
 int pending=0;
 for(int k=0;k<2;k++){
  int bit=1<<k;
  if(!(pairScene.mask&bit))continue;
  if(!live[k]){
   if(!(pairScene.missing&bit))logs("scene actor unavailable, waiting for original renderer");
   pairScene.missing|=bit;
   continue;
  }
  pairScene.missing&=~bit;
  SceneSide *v=s+k;
  /* Restore equipment while still covered, including partial starts and saves. */
  if(pairScene.changed&bit){
   if(scene_flag(get(v->render,SC___is_censor_enable))!=1)
    ask1(v->render,SC_set_censorship_state,numb(1));
   ask1(v->render,SC_set_naked,numb(0));
   if(scene_flag(get(v->render,SC___is_naked))==0){
    pairScene.changed&=~bit;
    logs("scene clothing restored");
   }
  }
  if(scene_playing(v,*n)||equal_obj(get(v->anim,SC___animation_next),*n)){
   if(scene_flag(get(v->render,SC___is_censor_enable))!=1)
    ask1(v->render,SC_set_censorship_state,numb(1));
   if(scene_playing(v,*n)&&scene_flag(get(v->anim,SC___is_need_to_reset_animation))!=1)
    ask1(v->anim,SC_stop_animation,*n);
   if(scene_playing(v,*n)||equal_obj(get(v->anim,SC___animation_next),*n))pending=1;
  }
 }
 /* Native stop is deferred. Keep both sides covered and aligned until it
    completes. Save / disable must release the temporary pose immediately. */
 if(pending&&!interrupt&&!pairScene.missing)return;
 for(int k=0;k<2;k++){
  int bit=1<<k;
  if(!(pairScene.mask&bit)||!live[k]||(pairScene.changed&bit))continue;
  SceneSide *v=s+k;
  if(pairScene.posed&bit){
   RV node=ask0(v->actor,SC_get_graph_node);
   if(K(node)==6&&(u64)node.i==pairScene.beds[0]){
    if(K(v->bed)==6&&(u64)v->bed.i==pairScene.beds[k]&&
       streq(str(ask0(get(v->actor,N_activity),N_act_name)),"sleeping")){
     if(!scene_pose(v,0,v->bed)){
      if(!pairScene.failed)logs("scene bed restore failed, retry pending");
      pairScene.failed=1;
      continue;
     }
     else logs("scene original bed restored");
    }else if(scene_flag(get(v->render,SC___sleeping_in_bed))==1)
     ask0(v->render,SC_reset_sleep);
   }
   pairScene.posed&=~bit;
  }
  if(scene_playing(v,*n)||equal_obj(get(v->anim,SC___animation_next),*n))continue;
  if(scene_flag(get(v->render,SC___is_naked))!=0)continue;
  ask1(v->render,SC_set_censorship_state,numb(0));
  if(scene_flag(get(v->render,SC___is_censor_enable))==0)pairScene.mask&=~bit;
 }
 if(!pairScene.mask&&!pairScene.offsetId){pairScene.active=0;logs("scene cleanup finished");}
}

static int sceneDay=-1;
static u8 attempted[MAXP/2];
static void scene_sample(void){
 scene_tick(0);
 if(pairScene.active||pairScene.failed||g_ntday!=g_day||g_min<1200||g_min>=1860)return;
 if(sceneDay!=g_day){memset(attempted,0,sizeof attempted);sceneDay=g_day;}
 RV *n=global(SC___animation_sex),*e=global(SC___animation_empty);
 if(!n||!e||K(*n)!=6||K(*e)!=6||!e->p||!n->p||e->p==n->p)return;
 for(int t=0;t<nNt;t++){
  Night *nightPair=Nt+t;
  if(attempted[t]||!nightPair->want||nightPair->st!=4)continue;
  Per *p=per(nightPair->a),*q=per(nightPair->b);
  if(!p||!q||!scene_ok((int)(p-P),(int)(q-P)))continue;
  SceneSide s[2];if(!scene_side(p->id,s)||!scene_side(q->id,s+1))continue;
  if(equal_obj(s[0].anim,s[1].anim)||equal_obj(s[0].render,s[1].render)||
     equal_obj(s[0].bed,s[1].bed))continue;
  int ready=1;
  for(int k=0;k<2;k++){
   RV a=s[k].anim,r=s[k].render;
   if(!at_node(s+k,s[k].bed)||!scene_idle(a,*e)||
      scene_flag(get(r,SC___sleeping_in_bed))!=0||
      scene_flag(get(r,SC___is_censor_enable))!=0||
      scene_flag(get(r,SC___is_naked))!=0||!isobj(get(r,SC_set_naked))||
      !isobj(get(r,SC_set_sleep))||!isobj(get(r,SC_reset_sleep))||
      !isobj(get(r,SC_set_censorship_state))||
      !isobj(get(a,SC_start_animation))||!isobj(get(a,SC_stop_animation)))ready=0;
  }
  if(!ready)continue;
  /* Prefer an upper reservation, otherwise use the couple's lower bunk. */
  attempted[t]=1;
  int floor0=scene_floor(s[0].bed),floor1=scene_floor(s[1].bed);
  if(!floor0&&!floor1)continue;
  if(floor1>floor0){
   SceneSide first=s[0];s[0]=s[1];s[1]=first;
   Per *owner=p;p=q;q=owner;
  }
  scene_forget();pairScene.active=1;
  pairScene.owners[0]=p->id;pairScene.owners[1]=q->id;
  pairScene.day=g_day;pairScene.minute=g_min;
  for(int k=0;k<2;k++){
   pairScene.beds[k]=(u64)s[k].bed.i;pairScene.renders[k]=(u64)s[k].render.i;
   pairScene.mask|=1<<k;
   ask1(s[k].render,SC_set_censorship_state,numb(1));
   if(scene_flag(get(s[k].render,SC___is_censor_enable))!=1)ready=0;
  }
  for(int k=0;k<2&&ready;k++){
   ask1(s[k].anim,SC_start_animation,*n);
   ready=scene_playing(s+k,*n);
  }
  for(int k=0;k<2&&ready;k++){
   pairScene.posed|=1<<k;
   ready=scene_pose(s+k,1,s[0].bed);
  }
  if(ready)ready=scene_together(s);
  if(ready)ready=scene_offset(s[0].bed,0);
  for(int k=0;k<2&&ready;k++){
   RV r=s[k].render;
   if(scene_flag(get(r,SC___is_censor_enable))!=1){ready=0;break;}
   pairScene.changed|=1<<k;
   ask1(r,SC_set_naked,numb(1));
   ready=scene_flag(get(r,SC___is_naked))==1&&scene_flag(get(r,SC___is_censor_enable))==1;
  }
  /* Recheck both reservations after set_sleep, while both animators are active. */
  for(int k=0;k<2&&ready;k++){
   SceneSide current;
   ready=scene_side(pairScene.owners[k],&current)&&equal_obj(current.bed,s[k].bed)&&
         equal_obj(current.render,s[k].render)&&equal_obj(current.anim,s[k].anim)&&
         scene_playing(&current,*n);
  }
  for(int k=0;k<2&&ready;k++)
   if(scene_flag(get(s[k].render,SC___is_censor_enable))!=1||
      scene_flag(get(s[k].render,SC___is_naked))!=1)ready=0;
  if(!ready){logs("scene setup rejected");pairScene.stopping=1;scene_tick(0);}
  else logs("scene started: both censored, same node, distinct reservations");
  return;
 }
}

