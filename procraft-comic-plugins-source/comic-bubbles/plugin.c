/* Comic panels: a ProCraft plugin layer kind (version 1 interface 12) */
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64;
#define IMP(n) __attribute__((import_module("procraft"),import_name(n)))
#define EXP(n) __attribute__((export_name(n)))
IMP("canvas_size") long long canvas_size(void);
IMP("show_panel") int show_panel(const char*,int);
IMP("set_control") int set_control(int,float);
void*memcpy(void*d,const void*s,unsigned long n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;return d;}
void*memset(void*d,int c,unsigned long n){u8*a=d;while(n--)*a++=(u8)c;return d;}
void*memmove(void*d,const void*s,unsigned long n){u8*a=d;const u8*b=s;if(a<b)while(n--)*a++=*b++;else while(n--)a[n]=b[n];return d;}


enum{C_MODE,C_TYPE,C_ROUND,C_SPIKE,C_THICK,C_TAIL,C_CROOK,C_COLOUR,C_FILL,C_APPLY,C_MID,C_CONV,C_FUSE,C_TAILS,NC};
static float ctl[NC]={0,0,75,50,6,1,0,0,0,0,0,0,0,1};
EXP("procraft_control") void control(int i,float v){if(i>=0&&i<NC)ctl[i]=v;}

static u32 cw,ch; static u32 keepbuf[2]; static int fresh;
EXP("procraft_kept_buffer") int kept_buffer(int len){return len<=8?(int)keepbuf:0;}
EXP("procraft_kept") void kept(int len){if(len==8){cw=keepbuf[0];ch=keepbuf[1];}}
EXP("procraft_keep") long long keep(void){if(!fresh)return -1;fresh=0;keepbuf[0]=cw;keepbuf[1]=ch;return (long long)(((u64)8<<32)|(u32)keepbuf);}

#define PI 3.14159265f
typedef struct{float x,y;}V;
/* tip and bend are kept in the bubble's own frame, so moving and turning carry them */
typedef struct{float cx,cy,w,h,a,rnd,spike,t;int type,tail,crook,fill_i;V tip,bend;u32 line,fill;V e1,e2;int ntails;struct{V tip,bend,e1,e2;}more[3];}B;
#define MB 64
typedef struct{u32 magic,cw,ch;float last[NC];u32 lastline,lastfill;int sel,n;B b[MB];}Doc;
static Doc d;

#define IN_MAX (4<<20)
static u8 in[IN_MAX]; static u8 out[1<<20]; static int olen;
EXP("procraft_layer_in") int layer_in(int len){return len>=0&&len<=IN_MAX?(int)in:0;}
EXP("procraft_layer_out") int layer_out(void){return (int)out;}
#define HEADLEN ((int)((u8*)d.b-(u8*)&d))
EXP("procraft_layer_load") int load(int kind,int len){
  memset(&d,0,sizeof d);d.sel=-1;
  if(len==0)return 0;
  if(len<4)return 1;
  u32 magic;memcpy(&magic,in,4);
  if(magic>=0x31424243&&magic<=0x33424243){ /* 1.0.0 and 1.1.0: fewer settings, and at first smaller bubbles */
    int nc=magic==0x31424243?10:magic==0x32424243?12:13,size=magic==0x31424243?72:88,head=28+nc*4;
    if(len<head)return 1;
    int sel,n;memcpy(&sel,in+head-8,4);memcpy(&n,in+head-4,4);
    if(n<0||n>MB||sel>=n||len<head+n*size)return 1;
    memcpy(&d,in,12);memcpy(d.last,in+12,nc*4);memcpy(&d.lastline,in+12+nc*4,4);memcpy(&d.lastfill,in+16+nc*4,4);
    d.magic=0x34424243;d.sel=sel;d.n=n;d.last[C_TAILS]=1;
    for(int i=0;i<n;i++){memcpy(&d.b[i],in+head+i*size,size);d.b[i].ntails=1;}
    return 0;}
  if(len>(int)sizeof d||len<HEADLEN)return 1;
  memcpy(&d,in,len);
  if(d.magic!=0x34424243||d.n<0||d.n>MB||d.sel>=d.n)return 1;
  return 0;}
EXP("procraft_layer_save") int save(void){
  if(!d.magic)return 0;
  int len=HEADLEN+d.n*(int)sizeof(B);memcpy(out,&d,len);return len;}

static float ab(float v){return v<0?-v:v;}
static float mn(float a,float b){return a<b?a:b;}
static float mx_(float a,float b){return a>b?a:b;}
static float sq(float v){return __builtin_sqrtf(v);}
static float sn(float x){while(x>PI)x-=2*PI;while(x<-PI)x+=2*PI;
  if(x>PI/2)x=PI-x;if(x<-PI/2)x=-PI-x;float x2=x*x;
  return x*(1-x2/6*(1-x2/20*(1-x2/42*(1-x2/72))));}
static float cs(float x){return sn(x+PI/2);}
static float atn(float y,float x){
  float ax=ab(x),ay=ab(y);if(ax+ay<1e-9f)return 0;
  float z=mn(ax,ay)/mx_(ax,ay),z2=z*z;
  float r=z*(0.99997726f+z2*(-0.33262347f+z2*(0.19354346f+z2*(-0.11643287f+z2*(0.05265332f-z2*0.0117212f)))));
  if(ay>ax)r=PI/2-r;if(x<0)r=PI-r;return y<0?-r:r;}
static V v_(float x,float y){V r={x,y};return r;}
static V add_(V a,V b){return v_(a.x+b.x,a.y+b.y);}
static V sub(V a,V b){return v_(a.x-b.x,a.y-b.y);}
static V mul(V a,float k){return v_(a.x*k,a.y*k);}
static float len_(V a){return sq(a.x*a.x+a.y*a.y);}
static float dist(V a,V b){return len_(sub(a,b));}
static V unit(V a){float l=len_(a);return l>1e-6f?mul(a,1/l):v_(1,0);}
static V turn(V p,float a){float c=cs(a),s=sn(a);return v_(p.x*c-p.y*s,p.x*s+p.y*c);}
static V world(const B*b,V p){V r=turn(p,b->a);r.x+=b->cx;r.y+=b->cy;return r;}
static V local(const B*b,V p){return turn(v_(p.x-b->cx,p.y-b->cy),-b->a);}
static int inpoly(const V*p,int n,V s){int r=0;for(int i=0,j=n-1;i<n;j=i++){V a=p[i],b=p[j];
  if((a.y>s.y)!=(b.y>s.y)&&s.x<(b.x-a.x)*(s.y-a.y)/(b.y-a.y)+a.x)r=!r;}return r;}
static float area(const V*p,int n){float a=0;for(int i=0;i<n;i++){V u=p[i],v=p[(i+1)%n];a+=u.x*v.y-v.x*u.y;}return a/2;}

/* the bubble's outline, in its own frame */
#define MO 256
static int body(const B*b,V*o){
  int n=0;float w=b->w,h=b->h;
  if(b->type==1){ /* cloud: bumps round an oval */
    for(int i=0;i<198;i++){float th=2*PI*i/198,m=0.83f+0.17f*ab(sn(th*5.5f));o[n++]=v_(cs(th)*w*m,sn(th)*h*m);}}
  else if(b->type==2){ /* shout */
    static const float j[14]={1,.93f,1.04f,.9f,1,.96f,1.05f,.91f,1.02f,.95f,1,.89f,1.03f,.94f};
    float deep=0.12f+0.0040f*b->spike;
    for(int i=0;i<28;i++){float th=2*PI*i/28,m=(i&1)?1-deep:j[i/2];o[n++]=v_(cs(th)*w*m*1.08f,sn(th)*h*m*1.08f);}}
  else{ /* square to oval: each corner is a part of an ellipse */
    float k=b->rnd/100;if(k<0.01f)k=0.01f;float rx=w*k,ry=h*k;
    static const float sx[4]={1,-1,-1,1},sy[4]={1,1,-1,-1};
    for(int c=0;c<4;c++)for(int i=0;i<=36;i++){float th=c*PI/2+PI/2*i/36;
      V p=v_(sx[c]*(w-rx)+cs(th)*rx,sy[c]*(h-ry)+sn(th)*ry);if(n&&dist(o[n-1],p)<.5f)continue;o[n++]=p;}
    if(n>2&&dist(o[0],o[n-1])<.5f)n--;}
  return n;}

/* pushed outwards by t */
static void grow(const V*p,int n,float t,V*o){
  float s=area(p,n)>0?1.f:-1.f;
  for(int i=0;i<n;i++){
    V u=unit(sub(p[i],p[(i+n-1)%n])),v=unit(sub(p[(i+1)%n],p[i]));
    V n1=v_(s*u.y,-s*u.x),n2=v_(s*v.y,-s*v.x),m=add_(n1,n2);
    float k=1+n1.x*n2.x+n1.y*n2.y;if(k<0.35f)k=0.35f;
    o[i]=add_(p[i],mul(m,t/k));}}

/* the tail's middle line */
static V tail_base(const B*b){V u=unit(b->tip);float k=b->type==2?0.35f:0.5f;
  return v_(u.x*b->w*k,u.y*b->h*k);}
static V tail_at(const B*b,float s){
  V a=tail_base(b),t=b->tip,m=add_(mul(add_(a,t),0.5f),b->bend);
  float q=1-s;V p=add_(add_(mul(a,q*q),mul(m,2*q*s)),mul(t,s*s));
  /* the two pulls: a smooth line through nothing, e1, e2, nothing, so each bends its own part */
  static const float at[4]={0.28f,0.53f,0.77f,1.0f};
  if(s>at[0]&&s<1){V val[4]={{0,0},b->e1,b->e2,{0,0}},slope[4];
    slope[0]=v_(0,0);for(int i=1;i<3;i++)slope[i]=mul(sub(val[i+1],val[i-1]),1/(at[i+1]-at[i-1]));
    slope[3]=mul(sub(val[3],val[2]),1/(at[3]-at[2]));
    int i=s<at[1]?0:s<at[2]?1:2;float h=at[i+1]-at[i],u=(s-at[i])/h,u2=u*u,u3=u2*u;
    p=add_(p,add_(add_(mul(val[i],2*u3-3*u2+1),mul(slope[i],(u3-2*u2+u)*h)),add_(mul(val[i+1],3*u2-2*u3),mul(slope[i+1],(u3-u2)*h))));}
  if(b->crook){V side=unit(sub(t,a));float z=mn(mn(b->w,b->h)*0.2f,dist(t,a)*0.13f),f=0;side=v_(-side.y,side.x);
    if(s>.46f&&s<=.62f)f=(s-.46f)/.16f;else if(s>.62f&&s<=.76f)f=1-(s-.62f)/.14f*2;else if(s>.76f&&s<.92f)f=-1+(s-.76f)/.16f;
    p=add_(p,mul(side,f*z));}
  return p;}
#define NT 50
static int tail_poly(const B*b,V*o){
  V c[NT+1];for(int i=0;i<=NT;i++)c[i]=tail_at(b,(float)i/NT);
  float hw=mn(b->w,b->h)*0.27f;V l[NT+1],r[NT+1];
  for(int i=0;i<=NT;i++){V dir=unit(sub(c[i<NT?i+1:i],c[i>0?i-1:i]));if(b->crook)dir=unit(sub(b->tip,tail_base(b)));V nm=v_(-dir.y,dir.x);
    float k=hw*(1-(float)i/NT)+0.3f;l[i]=add_(c[i],mul(nm,k));r[i]=sub(c[i],mul(nm,k));}
  int n=0;for(int i=0;i<=NT;i++)o[n++]=l[i];for(int i=NT-1;i>=0;i--)o[n++]=r[i];return n;}
static int tails(const B*b){if(!b->tail)return 0;return b->ntails<1?1:b->ntails>4?4:b->ntails;}
/* a copy of the bubble carrying tail k as its own */
static const B*as_tail(const B*b,int k){static B v[4];v[k]=*b;
  if(k){v[k].tip=b->more[k-1].tip;v[k].bend=b->more[k-1].bend;v[k].e1=b->more[k-1].e1;v[k].e2=b->more[k-1].e2;}return &v[k];}
/* tails not yet placed go to their own corner */
static void place(B*b){static const float x[3]={.55f,.55f,-.55f},y[3]={1.75f,-1.75f,-1.75f},k[3]={.10f,.10f,-.10f};
  for(int i=0;i<3;i++)if(b->more[i].tip.x==0&&b->more[i].tip.y==0){b->more[i].tip=v_(b->w*x[i],b->h*y[i]);b->more[i].bend=v_(b->w*k[i],0);}}

/* the three puffs of a thought bubble's tail */
static int puffs(const B*b,V*c,float*r){
  float exit=0.3f;for(int i=0;i<=40;i++){V p=tail_at(b,i/40.f);float x=p.x/b->w,y=p.y/b->h;if(x*x+y*y<1)exit=i/40.f;}
  float u=mn(b->w,b->h);static const float at[3]={.2f,.55f,.92f},sz[3]={.19f,.13f,.085f};
  if(exit>.95f)return 0;
  for(int i=0;i<3;i++){c[i]=tail_at(b,exit+(1-exit)*at[i]);r[i]=u*sz[i];}return 3;}

static u32 rgb(const float*c){u32 r=(u32)(c[0]*255+.5f),g=(u32)(c[1]*255+.5f),b=(u32)(c[2]*255+.5f);return r<<16|g<<8|b;}
static u32 line_colour(u32 brush){int i=(int)ctl[C_COLOUR];return i==1?0xffffff:i==2?brush:0x000000;}
static u32 fill_colour(u32 brush){int i=(int)ctl[C_FILL];return i==1?0x000000:i==2?brush:0xffffff;}

/* settings changed since last time go to the selected bubble, or to all */
static void apply(u32 brush,int tap){
  int all=ctl[C_APPLY]!=d.last[C_APPLY];
#define CH(c) (all||ctl[c]!=d.last[c])
  for(int i=0;i<d.n;i++){if(d.sel>=0&&i!=d.sel)continue;B*b=&d.b[i];
    if(d.sel>=0&&ctl[C_CONV]!=d.last[C_CONV])b->type=(int)ctl[C_TYPE];
    if(CH(C_ROUND))b->rnd=ctl[C_ROUND];
    if(CH(C_SPIKE))b->spike=ctl[C_SPIKE];
    if(CH(C_THICK))b->t=ctl[C_THICK];
    if(CH(C_TAIL))b->tail=ctl[C_TAIL]>.5f;
    if(CH(C_TAILS)){b->ntails=(int)ctl[C_TAILS];place(b);}
    if(CH(C_CROOK))b->crook=ctl[C_CROOK]>.5f;
    if(CH(C_COLOUR)||(tap&&(int)ctl[C_COLOUR]==2&&brush!=d.lastline))b->line=line_colour(brush);
    if(CH(C_FILL)||(tap&&(int)ctl[C_FILL]==2&&brush!=d.lastfill))b->fill=fill_colour(brush);}
  for(int i=0;i<NC;i++)d.last[i]=ctl[i];
  if(tap){d.lastline=brush;d.lastfill=brush;}}

static void stamp(V c,float w,float h,u32 brush){
  if(d.n>=MB)return;
  B*b=&d.b[d.n++];memset(b,0,sizeof *b);
  b->cx=c.x;b->cy=c.y;b->w=w;b->h=h;b->type=(int)ctl[C_TYPE];b->rnd=ctl[C_ROUND];b->spike=ctl[C_SPIKE];b->t=ctl[C_THICK];
  b->tail=ctl[C_TAIL]>.5f;b->crook=ctl[C_CROOK]>.5f;b->line=line_colour(brush);b->fill=fill_colour(brush);
  b->tip=v_(-w*0.55f,h*1.75f);b->bend=v_(-w*0.10f,0);
  b->ntails=(int)ctl[C_TAILS];place(b);}

static float tolerance(void){float t=(cw?cw:1000)/40.f;return t<14?14:t;}
static float rot_off(void){return tolerance()*2.2f;}
/* handles: 0-7 resize, 8 turn, 9 tail tip, 10 tail bend */
static const float HX[8]={-1,0,1,1,1,0,-1,-1},HY[8]={-1,-1,-1,0,1,1,1,0};
/* 9+3k: tail k's tip, 10+3k its curve, 11+3k its middle */
static V handle(const B*b,int i){
  if(i<8)return world(b,v_(HX[i]*b->w,HY[i]*b->h));
  if(i==8)return world(b,v_(0,-b->h-rot_off()));
  const B*v=as_tail(b,(i-9)/3);int part=(i-9)%3;
  if(part==0)return world(b,v->tip);
  return world(b,tail_at(v,part==1?0.53f:0.77f));}
static int grab(const B*b,V s){
  float best=tolerance()*1.6f;int got=-1;
  for(int k=0;k<tails(b);k++)for(int p=0;p<3;p++){int i=9+3*k+(p==0?0:p==1?2:1);
    if(i==11+3*k&&ctl[C_MID]<.5f)continue;float r=dist(s,handle(b,i));if(r<best){best=r;got=i;}}
  static const int order[9]={8,0,2,4,6,1,3,5,7};
  for(int k=0;k<9;k++){int i=order[k];float r=dist(s,handle(b,i));if(r<best){best=r;got=i;}}
  return got;}

static int over(const B*b,V s){
  static V o[MO],t[2*NT+2];
  V p=local(b,s);int n=body(b,o);
  if(inpoly(o,n,p))return 1;
  for(int k=0;k<tails(b);k++){const B*v=as_tail(b,k);
    if(b->type==1){V c[3];float r[3];int m=puffs(v,c,r);for(int i=0;i<m;i++)if(dist(p,c[i])<r[i]+tolerance()/2)return 1;continue;}
    int nt=tail_poly(v,t);if(inpoly(t,nt,p))return 1;
    for(int i=8;i<=NT;i++)if(dist(p,tail_at(v,(float)i/NT))<tolerance()*0.6f)return 1;}
  return 0;}
static int bubble_at(V s){for(int i=d.n-1;i>=0;i--)if(over(&d.b[i],s))return i;return -1;}

static u32 u32at(const u8*p){return p[0]|p[1]<<8|p[2]<<16|(u32)p[3]<<24;}
static float f32at(const u8*p){float f;memcpy(&f,p,4);return f;}

static void drag(B*b,int h,V a,V s){
  V move=sub(s,a),m=turn(move,-b->a);
  if(h>8){int k=(h-9)/3,part=(h-9)%3;
    V*tip=k?&b->more[k-1].tip:&b->tip,*bend=k?&b->more[k-1].bend:&b->bend,*e1=k?&b->more[k-1].e1:&b->e1,*e2=k?&b->more[k-1].e2:&b->e2;
    if(part==0)*tip=add_(*tip,m);
    else if(part==2)*e2=add_(*e2,m);
    else if(ctl[C_MID]<.5f)*bend=add_(*bend,mul(m,2)); /* a curve goes about half as far as its pull point */
    else *e1=add_(*e1,m);}
  else if(h==8){V q=sub(add_(handle(b,8),move),v_(b->cx,b->cy));b->a=atn(q.y,q.x)+PI/2;
    if(b->a>PI)b->a-=2*PI;float near=(int)(b->a/(PI/2)+(b->a<0?-.5f:.5f))*(PI/2);if(ab(b->a-near)<0.07f)b->a=near;}
  else if(h>=0){float min=tolerance()*1.5f;V shift=v_(0,0);
    if(HX[h]){float w=mx_(min,b->w+HX[h]*m.x/2);shift.x=HX[h]*(w-b->w);b->w=w;}
    if(HY[h]){float hh=mx_(min,b->h+HY[h]*m.y/2);shift.y=HY[h]*(hh-b->h);b->h=hh;}
    V r=turn(shift,b->a);b->cx+=r.x;b->cy+=r.y;}
  else{b->cx+=move.x;b->cy+=move.y;}}

EXP("procraft_layer_add") int layer_add(int len){
  V a={0,0},z={0,0};int n=0;float far=0,col[3]={0,0,0};
  for(int at=0;at+6<=len;){int id=in[at]|in[at+1]<<8;u32 l=u32at(in+at+2);at+=6;if(l>(u32)(len-at))break;
    if(id==2){n=l/32;for(int i=0;i<n;i++){V s={f32at(in+at+i*32),f32at(in+at+i*32+4)};if(!i)a=s;z=s;float r=dist(a,s);if(r>far)far=r;}}
    if(id==3&&l>=12)for(int i=0;i<3;i++)col[i]=f32at(in+at+i*4);
    at+=l;}
  if(!n)return 1;
  u32 brush=rgb(col);int tap=far<tolerance(),mode=(int)ctl[C_MODE];
  int fused=d.magic&&ctl[C_FUSE]!=d.last[C_FUSE];
  /* moving needs only a few pixels of travel: less than that is a tap */
  if(mode==1){float least=(cw?cw:1000)/300.f;tap=far<(least<4?4:least);}
  if(!d.magic){d.magic=0x34424243;d.sel=-1;d.cw=cw;d.ch=ch;for(int i=0;i<NC;i++)d.last[i]=ctl[i];d.lastline=d.lastfill=brush;}
  else apply(brush,tap);
  if(mode==0){
    int i=bubble_at(a);
    if(tap){
      if(i>=0)d.sel=i==d.sel?-1:i;
      else if(d.sel>=0)d.sel=-1;
      else if(fused){}
      else{float w=(cw?cw:1000)*0.17f;stamp(a,w,w*0.62f,brush);}}
    else if(i<0){float w=ab(z.x-a.x)/2,h=ab(z.y-a.y)/2,min=tolerance()*1.5f;
      d.sel=-1;stamp(mul(add_(a,z),0.5f),mx_(w,min),mx_(h,min),brush);}
  }else if(mode==1){
    int h=-1;if(d.sel>=0&&!tap)h=grab(&d.b[d.sel],a);
    if(h>=0)drag(&d.b[d.sel],h,a,z);
    else{int i=bubble_at(a);
      if(tap)d.sel=i==d.sel?-1:i;
      else if(i>=0){d.sel=i;drag(&d.b[i],-1,a,z);}
      else if(far<tolerance())d.sel=-1;} /* a shaky tap on nothing still deselects */
  }else{
    d.sel=-1;int i=tap?bubble_at(a):-1;
    if(i>=0){for(int j=i;j+1<d.n;j++)d.b[j]=d.b[j+1];d.n--;}
  }
  return 1;}

/* ---- drawing ---- */
static void put16(u32 v){out[olen++]=v;out[olen++]=v>>8;}
static void put32(u32 v){put16(v);put16(v>>16);}
static void putf(float f){u32 v;memcpy(&v,&f,4);put32(v);}
static int item_at,outline_at,count_at,outlines;
static void set32(int at,u32 v){for(int i=0;i<4;i++)out[at+i]=v>>(8*i);}
static void begin(u32 c){
  put16(2);item_at=olen;put32(0);
  put16(3);put32(12);putf((c>>16&255)/255.f);putf((c>>8&255)/255.f);putf((c&255)/255.f);
  put16(6);put32(4);putf(1);
  put16(25);outline_at=olen;put32(0);count_at=olen;put32(0);outlines=0;}
static void end(void){set32(count_at,outlines);set32(outline_at,olen-outline_at-4);set32(item_at,olen-item_at-4);
  if(!outlines)olen=item_at-2;}
/* an outline given in the bubble's frame (or the canvas's, with none) */
static void outline(const B*b,const V*p,int n){put32(n);for(int i=0;i<n;i++){V q=b?world(b,p[i]):p[i];putf(q.x);putf(q.y);}outlines++;}
static void shape(const B*b,const V*p,int n,u32 c){begin(c);outline(b,p,n);end();}
static int circle(V*o,V c,float r){for(int i=0;i<40;i++){float th=2*PI*i/40;o[i]=v_(c.x+cs(th)*r,c.y+sn(th)*r);}return 40;}

/* dashes of width t along the closed line p, left out inside `skip` */
/* every bubble's shape, worked out once a drawing, for Fuse */
static V sb[MB][MO],st[MB][4][2*NT+2];static int sbn[MB],stn[MB][4];
static void shapes(void){for(int i=0;i<d.n;i++){const B*b=&d.b[i];sbn[i]=body(b,sb[i]);
  for(int k=0;k<4;k++)stn[i][k]=k<tails(b)&&b->type!=1?tail_poly(as_tail(b,k),st[i][k]):0;}}
static int covered(int self,V s){
  for(int i=0;i<d.n;i++){if(i==self)continue;const B*b=&d.b[i];V p=local(b,s);
    if(inpoly(sb[i],sbn[i],p))return 1;
    for(int k=0;k<tails(b);k++){
      if(stn[i][k]&&inpoly(st[i][k],stn[i][k],p))return 1;
      if(b->type==1){V c[3];float r[3];int m=puffs(as_tail(b,k),c,r);for(int j=0;j<m;j++)if(dist(p,c[j])<r[j])return 1;}}}
  return 0;}

/* the outlines a broken line stays out of: the body and tails, but not the one being drawn */
static V own[5][2*MO];static int ownn[5];
static int hidden(int drawing,V p){for(int i=0;i<5;i++)if(i!=drawing&&ownn[i]&&inpoly(own[i],ownn[i],p))return 1;return 0;}

static void dashes(const B*b,const V*p,int n,float t,int drawing){
  int self=ctl[C_FUSE]>.5f?(int)(b-d.b):-1;
  float on=t*3.5f,off=t*2.5f;if(on<10)on=10;if(off<8)off=8;
  float total=0;for(int i=0;i<n;i++)total+=dist(p[i],p[(i+1)%n]);
  int count=(int)(total/(on+off));if(count<6)count=6;if(count>120)count=120;
  float period=total/count,dash=period*on/(on+off),gone=0;
  for(int i=0;i<n;i++){V u=p[i],v=p[(i+1)%n];float l=dist(u,v);if(l<1e-3f)continue;
    V dir=mul(sub(v,u),1/l),nm=v_(-dir.y*t/2,dir.x*t/2);float x=0;
    while(x<l-1e-3f){float ph=gone+x;ph-=period*(int)(ph/period);
      float step=ph<dash?dash-ph:period-ph;if(step<0.05f)step=0.05f;float e=mn(l,x+step);
      if(ph<dash){V s=add_(u,mul(dir,x)),f=add_(u,mul(dir,e)),mid=mul(add_(s,f),.5f);
        if(!hidden(drawing,mid)&&!(self>=0&&covered(self,world(b,mid)))){V q[4]={add_(s,nm),add_(f,nm),sub(f,nm),sub(s,nm)};outline(b,q,4);}}
      x=e;}
    gone+=l;}}

/* pass: 1 the lines, 2 the fills, 4 the broken lines */
static void bubble(const B*b,int pass){
  static V o[MO],g[MO],t[4][2*NT+2],tg[2*NT+2],c[40];
  int n=body(b,o),m=tails(b),nt[4]={0,0,0,0},np[4]={0,0,0,0};V pc[4][3];float pr[4][3];
  for(int k=0;k<m;k++){if(b->type==1)np[k]=puffs(as_tail(b,k),pc[k],pr[k]);else nt[k]=tail_poly(as_tail(b,k),t[k]);}
  float th=b->t;
  if(b->type!=3){
    if(pass&1){
      grow(o,n,th,g);shape(b,g,n,b->line);
      for(int k=0;k<m;k++){if(nt[k]){grow(t[k],nt[k],th,tg);shape(b,tg,nt[k],b->line);}
        for(int i=0;i<np[k];i++){circle(c,pc[k][i],pr[k][i]+th);shape(b,c,40,b->line);}}}
    if(pass&2){
      shape(b,o,n,b->fill);
      for(int k=0;k<m;k++){if(nt[k])shape(b,t[k],nt[k],b->fill);
        for(int i=0;i<np[k];i++){circle(c,pc[k][i],pr[k][i]);shape(b,c,40,b->fill);}}}
  }else{ /* whisper: a thinner, broken line */
    float w=th*0.75f;if(w<1.5f)w=1.5f;
    if(pass&2){shape(b,o,n,b->fill);for(int k=0;k<m;k++)if(nt[k])shape(b,t[k],nt[k],b->fill);}
    if(pass&4){
      memcpy(own[0],o,sizeof(V)*n);ownn[0]=n;
      for(int k=0;k<4;k++){ownn[k+1]=nt[k];if(nt[k])memcpy(own[k+1],t[k],sizeof(V)*nt[k]);}
      begin(b->line);dashes(b,o,n,w,0);for(int k=0;k<m;k++)if(nt[k])dashes(b,t[k],nt[k],w,k+1);end();}}}

static void stroke_line(V p,V q,float w,u32 col){V dir=unit(sub(q,p)),nm=v_(-dir.y*w/2,dir.x*w/2);
  V r[4]={add_(p,nm),add_(q,nm),sub(q,nm),sub(p,nm)};shape(0,r,4,col);}
static void handles(const B*b){
  const u32 blue=0x1e90ff;float r=tolerance()*0.55f,w=mx_(2,tolerance()/8);V c[40];
  for(int i=0;i<4;i++)stroke_line(handle(b,i*2),handle(b,(i*2+2)%8),w,blue);
  stroke_line(handle(b,1),handle(b,8),w,blue);
  for(int i=0;i<9+3*tails(b);i++){if(i>8&&(i-9)%3==2&&ctl[C_MID]<.5f)continue;V p=handle(b,i);u32 col=i>8?0xff8c00:blue;
    circle(c,p,r);shape(0,c,40,col);circle(c,p,r*0.5f);shape(0,c,40,0xffffff);}}

EXP("procraft_layer_draw") int draw(void){
  olen=0;if(!d.magic)return 0;
  if(ctl[C_FUSE]>.5f){
    shapes();
    for(int pass=1;pass<=4;pass*=2)for(int i=0;i<d.n;i++)bubble(&d.b[i],pass);
  }else for(int i=0;i<d.n;i++)bubble(&d.b[i],7);
  if(d.sel>=0&&d.sel<d.n)handles(&d.b[d.sel]);
  return olen;}

/* ---- the tools panel: only what matters to the type being edited ---- */
static char js[3000];static int jn;static int rows[16],nr,mini;
#define R_MINI (-2)
static void s_(const char*s){while(*s)js[jn++]=*s++;}
static void num(int v){char t[12];int n=0;if(v<0){js[jn++]='-';v=-v;}do t[n++]='0'+v%10;while(v/=10);while(n)js[jn++]=t[--n];}
static void row(int c){if(nr)s_(",");rows[nr++]=c;}
static void choice(const char*label,const char*opts,int c){row(c);s_("{\"type\":\"choice\",\"label\":\"");s_(label);s_("\",\"options\":[");s_(opts);s_("],\"chosen\":");num((int)ctl[c]);s_("}");}
static void slider(const char*label,int lo,int hi,const char*unit,int c){row(c);s_("{\"type\":\"slider\",\"label\":\"");s_(label);s_("\",\"least\":");num(lo);s_(",\"most\":");num(hi);s_(",\"step\":1,\"value\":");num((int)ctl[c]);s_(",\"unit\":\"");s_(unit);s_("\"}");}
static void flip(const char*label,int c){row(c);s_("{\"type\":\"switch\",\"label\":\"");s_(label);s_("\",\"on\":");s_(ctl[c]>.5f?"true":"false");s_("}");}
static void panel(void){
  int type=(int)ctl[C_TYPE];jn=0;nr=0;s_("{\"title\":\"Comic bubbles\",\"rows\":[");
  if(mini){choice("My finger does","\"Stamp / Select\",\"Move handles\",\"Delete\"",C_MODE);
    row(R_MINI);s_("{\"type\":\"button\",\"label\":\"All settings\"}]}");show_panel(js,jn);return;}
  row(R_MINI);s_("{\"type\":\"button\",\"label\":\"Minimize\"}");
  choice("My finger does","\"Stamp / Select\",\"Move handles\",\"Delete\"",C_MODE);
  choice("I'm editing","\"Normal\",\"Cloud\",\"Shout\",\"Whisper\"",C_TYPE);
  row(C_CONV);s_("{\"type\":\"buttons\",\"label\":\"Change selected bubble to\",\"buttons\":[\"Normal\",\"Cloud\",\"Shout\",\"Whisper\"]}");
  if(type==0||type==3)slider("Roundness (square to oval)",0,100,"",C_ROUND);
  if(type==2)slider("Spikiness",0,100,"",C_SPIKE);
  slider("Line thickness",1,30," px",C_THICK);
  flip("Tail",C_TAIL);
  if(ctl[C_TAIL]>.5f){slider("Number of tails",1,4,"",C_TAILS);flip("Crooked tail",C_CROOK);flip("Middle curve handle",C_MID);}
  flip("Fuse overlapping bubbles",C_FUSE);
  choice("Border color","\"Black\",\"White\",\"Brush\"",C_COLOUR);
  choice("Fill color","\"White\",\"Black\",\"Brush\"",C_FILL);
  row(C_APPLY);s_("{\"type\":\"button\",\"label\":\"Apply all of these at next tap\"}");
  row(-1);s_("{\"type\":\"text\",\"text\":\"Changes go to the selected bubble, or to all if none is selected. You can leave this open and tap the canvas.\"}]}");
  show_panel(js,jn);}
static void learn(void){u64 s=(u64)canvas_size();u32 w=(u32)s,h=(u32)(s>>32);if(w&&h){cw=w;ch=h;fresh=1;}}
EXP("procraft_action") int action(int i){learn();mini=0;panel();return 0;}
EXP("procraft_panel_event") int panel_event(int r,float v){
  learn();if(r<0||r>=nr)return 0;
  if(rows[r]==R_MINI){mini=!mini;panel();return 0;}
  if(rows[r]<0)return 0;int c=rows[r];
  if(c==C_APPLY)v=(float)(((int)ctl[c]+1)%1000);
  if(c==C_CONV){ /* one of the four buttons: its place is the type */
    ctl[C_TYPE]=v;set_control(C_TYPE,v);v=(float)(((int)ctl[c]+1)%1000);}
  ctl[c]=v;set_control(c,v);
  if(c==C_TYPE||c==C_TAIL||c==C_CONV)panel();
  return 0;}
