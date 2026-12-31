/* Host-only test. Never launch the game or call the GameMaker runtime. */
#define SCENE_UNIT_TEST
#include "../mod.c"
#include "../scene/slots.h"
static RV fake_obj(int i){RV v=UNDEF;v.kind=6;v.i=i;return v;}
static RV emptyAnim,nativeAnim,cur[2],bed[2],node[2];
static int cens[2],pose[2],stop[2],interrupt,refuse,minor,rank3,startCount,unsafe;
static int levels[2];
static int shiftFail,dir;
static double displayX,displayY,depth;
static void mock_setvar(RV *o,u32 key,RV *v){
 if((o->i==40||o->i==41)&&key==SC_additional_z){depth=val(*v);return;}
 if(o->i==60&&key==N_x){displayX=val(*v);return;}
 if(o->i!=60||key!=N_y){unsafe++;return;}
 if(!shiftFail)displayY=val(*v);
}
static int queued,missing,failRestore;
static int naked[2],rejectDress,rejectChange,rejectCensor;
static RV mock_get(RV o,u32 key){
 int k=o.i&1;
 switch(key){
 case SC_additional_z:return numb(depth);
 case SC_bed_floor:return numb(levels[k]);
 case SC_relative_pos:return fake_obj(60);
 case SC_sleep_direction:return numb(dir);
 case SC_id:return numb(k);
 case SC___animation_current:return cur[k];
 case SC___animation_next:{RV v=UNDEF;return queued&&k?nativeAnim:v;}
 case SC___is_need_to_reset_animation:return numb(stop[k]);
 case SC___sleeping_in_bed:return numb(pose[k]);
 case SC___is_censor_enable:return numb(cens[k]);
 case SC___is_naked:return numb(naked[k]);
 case N_x:return numb(o.i==60?displayX:node[k].i);
 case N_y:return numb(o.i==60?displayY:node[k].i);
 default:return fake_obj(20+k);
 }
}
static RV zero_arg(RV o,u32 key){
 int k=o.i&1;
 switch(key){
 case N_strata:return numb(rank3&&k?3:1);
 case N_age:return numb(minor&&k?17:25);
 case SC_is_kid:return numb(0);
 case N_alive:case N_has_actor:return numb(!(k&&missing));
 case SC_get_graph_node:return node[k];
 case SC_reset_sleep:pose[k]=2;break;
 }
 return fake_obj(20+k);
}
static RV one_arg(RV o,u32 key,RV v){
 int k=o.i&1;
 switch(key){
 case SC_get_taken_node_by_actor:return bed[(int)val(v)];
 case SC_set_censorship_state:
  if(!val(v)&&(cur[k].i==nativeAnim.i||naked[k]))unsafe++;
  if(rejectCensor&&k&&val(v))break;
  cens[k]=(int)val(v);break;
 case SC_set_naked:
  if(!cens[k]||(val(v)&&(!cens[0]||!cens[1])))unsafe++;
  if(val(v)&&(pose[0]!=1||pose[1]!=1||node[0].i!=node[1].i))unsafe++;if(k&&(val(v)?rejectChange:rejectDress))break;
  naked[k]=(int)val(v);break;
 case SC_start_animation:
  if(!cens[0]||!cens[1]||naked[0]||naked[1]||pose[0]||pose[1])unsafe++;
  startCount++;if(!refuse||!k)cur[k]=v;break;
 case SC_stop_animation:stop[k]=1;break;
 }
 return o;
}
static RV set_pose(RV o,u32 key,int count,RV**args){
 int k=o.i&1;
 if(failRestore&&k&&!val(*args[0]))return o;
 if(naked[k]||(val(*args[0])&&(!cens[k]||cur[k].i!=nativeAnim.i)))unsafe++;
 node[k]=*args[1];pose[k]=(int)val(*args[0]);return o;
}
#define text(s) fake_obj(50)
#define get mock_get
#define setvar mock_setvar
#define ask0 zero_arg
#define ask1 one_arg
#define ask set_pose
#define global(key) ((key)==SC___animation_sex?&nativeAnim:&emptyAnim)
#define soul(id) fake_obj((int)(id))
#define id_of(o) ((u64)(o).i)
#define abed(i,j) (!interrupt)
#define calm(i) 1
#define str(v) "sleeping"
#define logs(s) ((void)0)
#include "../scene/observe.h"
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static int run_case(int mode){
 depth=-80;
 displayX=7;displayY=-107;dir=mode==19||mode==26||mode==27?180:mode==25?0:270;shiftFail=mode==23||mode==27;
 levels[0]=(mode==16||mode==18||mode==19)?1:mode>=20?0:2;
 levels[1]=(mode==18||mode==20)?0:(mode==17||mode==19)?1:2;
 if(mode>=22){levels[0]=levels[1]=1;}
 if(mode==26)levels[0]=2;
 scene_forget();sceneDay=-1;g_day=g_ntday=81;g_min=1500;
 nP=2;nHo=nNt=1;Nt[0]=(Night){2,3,1490,1,4};
 emptyAnim=fake_obj(30);nativeAnim=fake_obj(32);
 startCount=unsafe=interrupt=0;minor=mode==1;rank3=mode==2;refuse=mode==3;
 for(int k=0;k<2;k++){
  P[k].id=2+k;P[k].sp=3-k;P[k].age=25;P[k].seen=1;
  g_soul[k]=fake_obj(2+k);g_ho[k]=0;
  cur[k]=emptyAnim;bed[k]=node[k]=fake_obj(40+k);
  cens[k]=stop[k]=pose[k]=0;
 }
 if(mode==4)cens[1]=1;
 if(mode==5)node[1]=node[0];
 if(mode==6)P[1].sp=0;
 naked[0]=0;naked[1]=mode==12;rejectChange=mode==13;rejectCensor=mode==14;rejectDress=mode==15;
 scene_sample();
 if(mode==20){
  CHECK(attempted[0]&&!pairScene.active&&!startCount&&!unsafe);
  for(int k=0;k<2;k++)CHECK(!pose[k]&&!naked[k]&&!cens[k]&&node[k].i==bed[k].i);
  CHECK(Nt[0].want&&Nt[0].st==4);
  return 0;
 }
 if(mode==12||mode==14){
  CHECK(!unsafe&&!startCount&&!pairScene.active&&!cens[0]&&!cens[1]&&!naked[0]&&naked[1]==(mode==12));
  return 0;
 }
 if(minor||rank3||(mode>=4&&mode<=6)){CHECK(!startCount&&!pairScene.active);return 0;}
 CHECK(startCount==2&&!unsafe);
 if(mode>=16)CHECK(node[0].i==bed[mode==16||mode==21].i&&node[1].i==node[0].i);
 if(mode==26)CHECK(displayY==-107);
 else if(mode==18||mode==19||mode>=22)CHECK(displayY==(shiftFail?-107:dir==270?-59:-87));
 CHECK(displayX==(shiftFail?7:dir==180?-35:dir==0?49:7));
 CHECK(depth==(displayY==-59?-140:-80));
 if(!refuse&&!rejectChange&&!shiftFail){
  g_min+=39;scene_sample();CHECK(!stop[0]&&!stop[1]&&cens[0]&&cens[1]);
  if(mode==7||mode==24)interrupt=1;else if(mode==8||mode==22)scene_tick(1);else g_min++;
  scene_sample();CHECK(stop[0]&&stop[1]&&cens[0]&&cens[1]);
 }
 CHECK(depth==-80&&!pairScene.depthId&&displayX==7&&displayY==-107&&!pairScene.offsetId);
 if(refuse){CHECK(!pose[0]&&!pose[1]&&stop[0]);}else if(mode!=8&&mode!=22)CHECK(node[0].i==node[1].i&&pose[0]==1&&pose[1]==1);
 else CHECK(node[1].i==bed[1].i&&!pose[1]);
 queued=mode==9;missing=mode==10;failRestore=mode==11;
 cur[0]=emptyAnim;stop[0]=0;scene_sample();
 if(!refuse&&!missing)CHECK(cens[0]&&cens[1]);
 if(missing){CHECK(pairScene.active&&cens[1]&&!cens[0]);missing=0;}
 cur[1]=emptyAnim;stop[1]=0;scene_sample();
 if(rejectDress){CHECK(cens[1]&&naked[1]&&pairScene.active);rejectDress=0;scene_sample();}
 if(queued){CHECK(cens[0]&&cens[1]&&pose[1]);queued=0;scene_sample();}
 if(failRestore){CHECK(pairScene.active&&cens[1]);failRestore=0;scene_sample();}
 for(int k=0;k<2;k++)CHECK(node[k].i==bed[k].i&&!pose[k]);
 CHECK(!unsafe&&!pairScene.active&&!cens[0]&&!cens[1]&&!naked[0]&&!naked[1]&&startCount==2);
 return 0;
}
int scene_test_entry(void){for(int m=0;m<28;m++){int r=run_case(m);if(r)return r;}return 0;}
