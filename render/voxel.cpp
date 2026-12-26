// NextGen | Cat overflow. CPU rasterizer, Y up, camera faces -Z.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>
#include <random>
#include <omp.h>
using namespace std;
using C=unsigned;
float sat(float v){return min(1.f,max(0.f,v));}
float ease(float x){x=sat(x);return x*x*(3-2*x);}
struct V{
 float x=0,y=0,z=0;
 V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
 V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
 V operator*(float f)const{return {x*f,y*f,z*f};}
 V operator*(V f)const{return {x*f.x,y*f.y,z*f.z};}
 float dot(V v)const{return x*v.x+y*v.y+z*v.z;}
 V cross(V v)const{return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
 V unit()const{return *this*(1.f/sqrt(dot(*this)));}
};
V rgb(C c){return {(float)((c>>16)&255),(float)((c>>8)&255),(float)(c&255)};}
struct M{
 V x={1,0,0},y={0,1,0},z={0,0,1},p={};
 V rot(V a)const{return x*a.x+y*a.y+z*a.z;}
 V operator()(V a)const{return rot(a)+p;}
 M move(float a,float b,float c)const{return {x,y,z,(*this)({a,b,c})};}
 M size(float s)const{return {x*s,y*s,z*s,p};}
 M yaw(float a)const{return {x*cos(a)-z*sin(a),y,z*cos(a)+x*sin(a),p};}
 M pitch(float a)const{return {x,y*cos(a)+z*sin(a),z*cos(a)-y*sin(a),p};}
 M roll(float a)const{return {x*cos(a)+y*sin(a),y*cos(a)-x*sin(a),z,p};}
};
int W=540,H=960;
constexpr int S=1024;
struct Box{M m;V d;C col;float emit;};
struct Scene{
 vector<Box> boxes;
 float t,panic,flash,typing;
 V eye,aim,right,up,fwd;
 float focal,focus;
 M world;
 void b(M m,float x,float y,float z,float w,float h,float d,C col,float emit=0){
  boxes.push_back({m.move(x,y,z),{w*.5f,h*.5f,d*.5f},col,emit});
 }
 void room();
 void hero();
 void cat(M m,int id,float delay);
 void build(float time);
 vector<float> depth,shadow;
 vector<V> img;
 V sun=V{-.74f,1.3f,.62f}.unit(),sx=V{.62f,0,.74f}.unit(),sy=sun.cross(sx);
 V lightProj(V v){v=v-V{0,1.6f,0};return {S*.5f+sx.dot(v)*140,S*.5f+sy.dot(v)*140,sun.dot(v)};}
 V project(V v){v=v-eye;float z=1.f/fwd.dot(v);return {W*.5f+right.dot(v)*focal*z,H*.5f-up.dot(v)*focal*z,z};}
 void tri(V a,V b,V c,V col,bool light){
  float dx=b.x-a.x,dy=b.y-a.y,ex=c.x-a.x,ey=c.y-a.y;
  float det=dx*ey-dy*ex;
  if(abs(det)<1e-5)return;
  int w=light?S:W,h=light?S:H;
  int xl=max(0,(int)ceil(min({a.x,b.x,c.x}))),xr=min(w-1,(int)floor(max({a.x,b.x,c.x})));
  int yl=max(0,(int)ceil(min({a.y,b.y,c.y}))),yr=min(h-1,(int)floor(max({a.y,b.y,c.y})));
  float iz=1.f/det,ux=ey*iz,uy=-ex*iz,vx=-dy*iz,vy=dx*iz;
  float *buf=light?shadow.data():depth.data();
  for(int y=yl;y<=yr;y++){
   float ua=(y-a.y)*uy,va=(y-a.y)*vy;
   for(int x=xl;x<=xr;x++){
    float u=ua+(x-a.x)*ux,v=va+(x-a.x)*vx;
    if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
    int i=y*w+x;float q=a.z+u*(b.z-a.z)+v*(c.z-a.z);
    if(q>buf[i]){buf[i]=q;if(!light)img[i]=col;}
   }
  }
 }
 void draw(bool light){
  for(auto &o:boxes){
   M m=o.m;V p=m.p;
   if(light&&(p.z<-2.4||p.y>4.7||abs(p.x)>3))continue;
   V basis[]={m.x*o.d.x,m.y*o.d.y,m.z*o.d.z};
   V v[8];bool behind=false;
   for(int k=0;k<8;k++){
    V a=p+basis[0]*(k&1?1:-1)+basis[1]*(k&2?1:-1)+basis[2]*(k&4?1:-1);
    if(!light&&fwd.dot(a-eye)<.05f){behind=true;break;}
    v[k]=light?lightProj(a):project(a);
   }
   if(behind)continue;
   for(int j=0;j<3;j++){
    V e=basis[j];int mask=1<<j;
    int k=(light?sun:eye-p).dot(e)>0?mask:0;
    V n=e.unit()*(k?1:-1);
    if(!light&&n.dot(eye-p)<sqrt(e.dot(e)))continue;
    int l=k^(1<<((j+1)%3)),r=k^(1<<((j+2)%3)),q=l^r^k;
    V color={};
    if(!light){
     float key=max(0.f,sun.dot(n)),rim=max(0.f,n.dot({.85f,.55f,-.5f})),base=.82f+.18f*n.y;
     V tint=V{.65f,.73f,.98f}*base+V{.55f,.42f,.29f}*key+V{.11f,.28f,.38f}*rim;
     V diff=p-V{-.72f,1.53f,.52f};
     float fill=max(0.f,-n.dot(diff))/(.26f+diff.dot(diff));
     color=rgb(o.col)*(tint+V{.04f,.25f,.31f}*fill)+V{1,15,23}*fill+V{7,15,24}*rim;
     color=color+V{39,0,3}*(panic*max(0.f,n.z));
     if(o.emit>0)color=rgb(o.col)*o.emit;
    }
    tri(v[k],v[l],v[q],color,light);tri(v[k],v[q],v[r],color,light);
   }
  }
 }
 void render(unsigned char* out){
  shadow.assign(S*S,-99);depth.assign(W*H,0);img.resize(W*H);
  draw(true);draw(false);
  int w=W/6,h=H/6;
  vector<V> glow(w*h),tmp(w*h);
  int step=max(1,W/270);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   int i=y*W+x;float z=depth[i];V c=img[i];
   if(!z)continue;
   float d=1.f/z;
   if(d<focus+2.55f){
    V wp=eye+(fwd+(right*(x-W*.5f)+up*(H*.5f-y))*(1.f/focal))*d;
    V l=lightProj(wp);int a=(int)l.x,b=(int)l.y;
    float shade=0;
    if(a>=2&&b>=2&&a<S-2&&b<S-2){
     for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
      shade+=shadow[(b+dy)*S+a+dx]>l.z+.042f;
    }
    float occ=0;
    if(x>step*5&&x<W-step*5&&y>step*5&&y<H-step*5){
     for(int k:{step,step*4}){
      for(int n:{k,-k,k*W,-k*W,k*W+k,-k*W+k,k*W-k,-k*W-k}){
       float delta=(depth[i+n]-z)*d*d;
       if(delta>k*d/focal*1.35f&&delta<.26f)occ+=1-delta*3.1f;
      }
     }
    }
    float vis=1-shade*.030f;
    c=c*V{vis,vis+.006f*shade,vis+.014f*shade}*(1-occ*.037f);
   }
   img[i]=c;
   float high=max({c.x,c.y,c.z});
   if(high>205)glow[y/6*w+x/6]=glow[y/6*w+x/6]+c*(min(1.f,(high-205)/125)/36);
  }
  for(int pass=0;pass<3;pass++){
   int R=pass==0?2:W/120;
   for(int y=0;y<h;y++){
    V sum={};for(int x=-R;x<w;x++){
     if(x+R<w)sum=sum+glow[y*w+x+R];
     if(x>R)sum=sum-glow[y*w+x-R-1];
     if(x>=0)tmp[y*w+x]=sum*(1.f/(2*R+1));
    }
   }
   for(int x=0;x<w;x++){
    V sum={};for(int y=-R;y<h;y++){
     if(y+R<h)sum=sum+tmp[(y+R)*w+x];
     if(y>R)sum=sum-tmp[(y-R-1)*w+x];
     if(y>=0)glow[y*w+x]=sum*(1.f/(2*R+1));
    }
   }
  }
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   int i=y*W+x;V c=img[i];
   if(depth[i]<1.f/(focus+2.6f)&&x>step&&x<W-step&&y>step&&y<H-step){
    int a=step*W;
    c=(c+img[i+a]+img[i-a]+img[i+step]+img[i-step]+img[i+a+step]+img[i+a-step]+img[i-a+step]+img[i-a-step])*(1.f/9);
   }
   float u=(x-W*.5f)/W,v=(y-H*.5f)/H;
   c=(c+glow[(y/6)*w+x/6]*.46f)*(1.07f-.53f*(u*u+v*v))+V{3,2,6}+V{185,230,250}*flash;
   auto fit=[](float f){return (unsigned char)(f<221?max(0.f,f):255-1156/(f-187));};
   out[i*3]=fit(c.x);out[i*3+1]=fit(c.y);out[i*3+2]=fit(c.z);
  }
 }
};
void Scene::room(){
 M m;
 b(m,0,2,-9,24,17,.1,0x6451a4,1);
 mt19937 rng(154);
 for(int j=0;j<20;j++){
  float x=j*.68f-6.55f,y=1+(rng()%31)*.1f,z=-7+(rng()%20)*.093f;
  b(m,x,y-2,z,.65,4,.63,0x342f68+(rng()%3)*0x080810);
  b(m,x,y,z,.49,.06,.5,0x51d5ff,1.3);
  b(m,x,y+.17,z,.035,.3,.04,0x282e5d);
  b(m,x,y+.35,z,.06,.07,.07,0xff4271,2);
  for(int k=0;k<14;k++)for(int l=0;l<3;l++)if(rng()%3)
    b(m,x-.18+l*.18,y-.18-k*.21,z+.323,.1,.087,.013,rng()%4?0x48cbff:0xff9a55,rng()%5?.83:1.75);
 }
 for(int j=0;j<80;j++){
  float x=(int(rng()%160)-80)*.08f;
  b(m,x,2.4+(rng()%50)*.07,-8,.026,.026,.02,0xffe6ef,1.3+.5*sin(j+t*2));
 }
 for(int j=-2;j<3;j++)b(m,j*1.63+.42,2.4,-3.83,.087,13,.13,0x222141);
 for(float y:{.68f,3.8f,4.85f})b(m,0,y,-3.8,11,.105,.15,0x251f46);
 for(int j=0;j<2;j++){
  float x=j?2.25f:-2.3f;
  b(m,x,2,-2.36,1.29,5,.3,0x20203a);
  b(m,x+(j?-.64:.64),2,-2.19,.042,4.9,.05,j?0x06bedc:0xed487f,1.8);
  for(int k=0;k<5;k++){
   float y=k*.82f+.5f;
   b(m,x,y,-2.12,1.31,.08,.54,0x49446d);
   b(m,x,y-.06,-1.92,1.18,.026,.035,0x9e69fe,1.8);
   for(int a=0;a<6;a++){
    float q=.18+(rng()%10)*.038;
    C cols[]={0x266699,0x49356c,0x226585,0xe74163,0xffbb39};
    b(m,x-.5+a*.159,y+.05+q/2,-2,.136,q,.29,cols[rng()%5]);
   }
  }
 }
 for(int j=0;j<12;j++)b(m,0,.977,-.52+j*.164,5.6,.147,.162,0x64415a+(j%3)*0x040608);
 b(m,0,.866,1.33,5.6,.11,.08,0x14182f);b(m,0,.89,1.38,5.6,.016,.018,0x12d1ff,1.5);
 b(m,0,.35,1.2,5.2,.96,.16,0x20213b);
 b(m,0,1.062,.45,2.69,.019,1.12,0x111931);
 // keyboard
 b(m,-.13,1.10,.29,1.2,.065,.41,0x314662);
 for(int j=0;j<4;j++)for(int i=0;i<13;i++){
  float y=1.15-.018*typing*powf(max(0.f,sin(t*22+i+j)),6);
  b(m,-.67+i*.09,y,.155+j*.09,.078,.055,.077,i==12?0xff5944:i%3?0x96a6cb:0x42c8cf);
 }
 // tipped monitor, cooling grille, lit insignia
 auto mon=m.move(-1.04,1.61,.64).yaw(2.56).pitch(-.08);
 b(m,-1.04,1.28,.68,.08,.43,.09,0x172135);
 b(mon,0,0,0,1.08,.75,.085,0x171f38);
 b(mon,0,0,.045,1.02,.68,.02,0x0d152d);
 for(int j=0;j<8;j++){
  float w=.26+.12*(j%4)+.09*sin(t*4+j);
  b(mon,-.46+w/2,.27-.072*j,.062,w,.028,.01,j%2?0x50eefa:0xa98bff,1.4);
 }
 for(int s:{-1,1})for(int a:{-1,1})b(mon.roll(s*a*.77),s*.094,0,-.05,.121,.037,.02,0x33edf8,1.55);
 for(int i=0;i<9;i++)b(mon,-.38+i*.09,-.276,-.05,.053,.02,.02,0x3e4563);
 for(int j=0;j<2;j++){
  auto pot=m.move(j?1.48:-1.84,1.06,.08);
  b(pot,0,.145,0,.32,.29,.32,0xfb975a);
  for(int i=-2;i<=2;i++)b(pot.roll(i*.37),0,.41,0,.113,.52-.09*abs(i),.113,i%2?0x29da86:0x3cb36a);
 }
}
void Scene::hero(){
 float bob=.024*sin(4*t), shock=ease((t-4.9)*3)*(1-ease((t-9.85)*5))+ease((t-17.32)*5);
 float lean=.12*shock;
 auto body=world.move(0,1.42+bob,-.39-lean).roll(.025*sin(t*4));
 const C skin=0xffac74,teal=0x11888b;
 b(body,0,-.06,0,.89,.83,.57,teal);
 b(body,0,.235,-.05,1,.22,.71,0x20acab);
 b(body,0,.26,.25,.67,.085,.19,0x165868);
 b(body,0,.31,0,.39,.27,.39,0xde7e57);
 for(int s:{-1,1}){
  b(body,s*.205,.09,.3,.032,.27,.028,0xd4eafa);
  auto arm=body.move(s*.53,.087,.04).yaw(-s*.27).pitch(.52+.06*sin(t*3+s)+typing*.12*sin(t*22+s));
  if(t>9.25&&t<10)arm=arm.pitch(-1.1*sin((t-9.25)*4.18));
  b(arm,0,0,.18,.283,.305,.55,teal);
  auto hand=arm.move(0,0,.44).pitch(-.49);
  b(hand,0,0,.013,.27,.236,.153,0x1db1b2);
  b(hand,0,0,.17,.22,.184,.198,skin);
  for(int i=0;i<3;i++)b(hand,i*.068-.068,-.04+.026*typing*sin(t*23+s+i),.294,.064,.095,.13,skin);
 }
 float turn=-.39+.74*ease((t-3.13)*3)-.38*ease((t-5)*2)-.35*ease((t-9.5)*3)+.42*ease((t-12.65)*2);
 float pitch=.13+.086*sin(t*3)-.22*ease((t-17.45)*6);
 auto h=body.move(0,.84+.063*shock,0).yaw(turn+.072*sin(3*t)).roll(.045*sin(3*t)+.12*shock).pitch(pitch);
 C hair=0x3a1c29;
 b(h,0,0,0,1.02,.934,.878,skin);
 b(h,0,.37,-.043,1.084,.34,.99,hair);
 b(h,0,.02,-.4,1.07,.75,.24,hair);
 for(int i=0;i<9;i++){
  float q=.114*(i-4),height=.20+.058*((i*7)%4)+.115*(i<3);
  b(h,q,.528-height*.5, .45,.119,height,.131,i%2?0x542639:0x492033);
  b(h,q,.54,.12,.124,.139+.045*(i%3),.756,i%2?0x542436:hair);
 }
 b(h,-.23,.632,.19,.38,.126,.52,0x5d2739);b(h,-.37,.683,.28,.16,.108,.27,0x6a2c39);
 float open=1;
 for(float blink:{1.23f,4.22f,6.51f,10.17f,12.37f,15.46f,18.86f})open*=.07+.93*ease(abs(t-blink)*13);
 for(int s:{-1,1}){
  b(h,s*.49,.14,.245,.09,.398,.35,hair);
  b(h,s*.215,-.04,.446,.223,.201*open,.03,0xfffce9);
  float x=s*.20+turn*.09;
  b(h,x,-.04,.47,.115,.20*open,.03,0x27182b);
  b(h,x,-.097*open,.487,.107,.049*open,.01,0x75372b);
  b(h,x-.023,.008*open,.498,.044,.048*open,.01,0xffffff,1.31);
  b(h.move(s*.216,.125+shock*.04, .474).roll(s*(.087-shock*.31)),0,0,0,.235,.047,.045,hair);
  b(h,s*.344,-.197,.447,.116,.052,.025,0xf17b61);
  b(h,s*.551,.034,0,.123,.451,.48,0x20223f);
  b(h,s*.61,.032,0,.12,.357,.4,0xff8025);
  b(h,s*.677,.032,0,.016,.176,.198,0xffb93c,1.25);
  b(h,s*.551,.41,-.065,.085,.515,.15,0xff9827);
 }
 b(h,0,.652,-.065,1.13,.072,.15,0xff932d);
 b(h,0,-.16,.464,.089,.078,.058,0xf28a58);
 b(h,0,-.289,.452,.204-.07*shock,.067+.079*shock,.024,0x59202b);
 if(shock<.49){b(h,0,-.27,.47,.17,.031,.013,0xffefe3);b(h,.107,-.25,.455,.04,.031,.022,0x64212c);}
 else b(h,0,-.337,.47,.089,.028,.013,0xf05670);
}
void Scene::cat(M m,int id,float delay){
 C fur[]={0xff8821,0x8798ba,0xffeee0,0x343150,0xbd7864};
 C tab[]={0xc14418,0x485279,0xe5b99b,0x141627,0x863e2f};
 C a=fur[id%5],d=tab[id%5],w=0xffeed9;
 float s=id%2?-1:1, wig=sin(t*5+id);
 auto tail=m.move(.19*s,.136,-.092).roll(-s*(.99+.22*wig));
 b(tail,0,.116,0,.079,.26,.085,d);
 b(tail,0,.246,0,.082,.084,.085,w);
 b(m,0,.198,0,.396,.32,.377,a);
 b(m,0,.202,.191,.209,.231,.029,w);
 float blink=.12+.88*ease(abs(fmod(t+id*.43,3.55)-1.72)*13);
 auto h=m.move(0,.454+.017*wig,.035).roll(.074*wig+.20*exp(-delay*4)).yaw(.15*sin(3*t+id));
 b(h,0,0,0,.573,.418,.421,a);
 for(int j:{-1,1}){
  b(m,.145*j,.066,.148,.142,.118,.212,w);
  b(h,j*.202,.244,0,.154,.156,.23,a);
  b(h,j*.234,.342,0,.088,.07,.224,a);
  b(h,j*.2,.248,.12,.086,.093,.028,0xff8891);
  b(h,j*.142,.012,.22,.077,.113*blink,.031,0x141328);
  b(h,j*.136,.045*blink,.238,.027,.03*blink,.015,0xfffcf8,1.56);
  b(h,j*.224,-.048,.218,.064,.029,.022,0xff8480);
  b(h,j*.057,-.095,.225,.117,.088,.047,w);
  for(int k=0;k<2;k++)b(h,j*.256,-.086-k*.045,.237,.151,.012,.01,w);
  b(h,j*.077,.174,.217,.032,.075,.014,d);
 }
 b(h,0,.154,.217,.043,.115,.014,d);
 b(h,0,-.063,.26,.064,.042,.022,0xf25565);
 b(h,0,-.14,.229,.04,.034,.02,0x542639);
 b(m,0,.252,0,.42,.047,.415,0x0d807d);b(m,0,.226,.221,.053,.064,.034,0xffbe24,1.23);
}
void Scene::build(float time){
 t=time;panic=(t>6.25&&t<10)?(.65+.35*sin(t*19)):0;
 typing=t<3.12||(t>10&&t<13.64);
 flash=max(0.f,1.f-abs(t-10)*8);
 float x=0,y=1.86,z=4.18,f=1.43,tilt=0;
 if(t<2.5){x=-1.05+.47*t;y=1.99;z=4.26-.36*t;}
 else if(t<5){x=.25+.23*(t-2.5);z=4.57-.29*(t-2.5);y=1.82;}
 else if(t<8.75){x=.78-.43*(t-5);z=4.2+.49*(t-5);tilt=.04*sin(8*t)*panic;}
 else if(t<10){x=-.37;z=4.2-.8*(t-8.75);tilt=.13*sin(t*13);}
 else if(t<13.75){x=-.94+.34*(t-10);z=3.88+.20*(t-10);y=1.93;}
 else if(t<17.5){x=.55-.285*(t-13.75);y=1.59;z=4.79-.09*(t-13.75);}
 else{x=-.4+.12*(t-17.5);y=2.21;z=4.79-.19*(t-17.5);}
 eye={x,y+.37f+.07f*sin(t*2),z};aim={0,y,0};
 fwd=(aim-eye).unit();right=fwd.cross({0,1,0}).unit();up=right.cross(fwd);right=right*cos(tilt)+up*sin(tilt);up=right.cross(fwd);focal=W*f;focus=z;
 room();hero();
 auto drop=[&](float at,float px,float py,float pz,float sc,int id){
  float dt=t-at;
  if(dt<0)return;
  float u=sat(dt*3.4),h=1.3*(1-u*u)+.119*abs(sin((dt-.294)*17))*exp(-max(dt-.294,0.)*6)*u*u;
  auto m=world.move(px,py+h,pz).yaw(-.18*px).size(sc*(.12+.88*ease(u*1.35)));
  cat(m,id,dt);
  for(int j=0;j<9&&dt<.67;j++){
   float q=dt-.2;if(q<0)continue;
   float a=2.4*j,k=.049*(1-sat(q*2.15));
   b(m,.77*cos(a)*q*2,.24+1.47*sin(a)*q,.24,k,k,k,j%2?0x43faff:0xff9d36,2);
  }
 };
 if(t<10){
  drop(3.125,.64,1.075,.57,1.07,0);
  drop(4.375,-.26,1.075,.81,1.03,1);
  drop(5,-1.04,1.075,1.04,1,2);
  drop(5.625,1.23,1.075,1.06,1,3);
  drop(5.9375,.25,1.075,1.08,.89,4);
  for(int row=0;row<4;row++)for(int j=0;j<6;j++){
   int k=(j*5+row*3+2)%6;
   drop(6.25+row*.65+j*.105,(k-2.5)*.64+(row%2)*.12,1.66+.63*row,1.09+.057*row,1.03,j+row*2);
  }
  if(t>8.67){
   float q=ease((t-8.67)*1.8);
   cat(world.move(0,.46+.71*q,1.56+.21*q).size(1.33+q*.38),0,t-8.67);
  }
 }else{
  drop(13.75,-.749,1.075,.93,1.13,0);drop(14.375,0,1.075,.93,1.13,1);drop(15,.749,1.075,.93,1.13,2);
  drop(17.1875,.015,2.96+.034*sin(4*t),-.43,.9,3);
 }
}
int main(int argc,char**argv){
 if(argc!=4)return 2;
 W=atoi(argv[1]);H=W*16/9;
 if(W<270||W%54||H%6)return 2;
 int start=atoi(argv[2]),end=atoi(argv[3]);
 int threads=min(6,omp_get_max_threads());
 #pragma omp parallel for schedule(static,1) ordered num_threads(threads)
 for(int i=start;i<end;i++){
  Scene scene;scene.build(i/60.f);
  vector<unsigned char> data(W*H*3);
  scene.render(data.data());
  #pragma omp ordered
  {fwrite(data.data(),1,data.size(),stdout);}
 }
}
