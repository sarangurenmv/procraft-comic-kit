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

enum{C_MODE,C_SIDE,C_TOP,C_THICK,C_GAPH,C_GAPV,C_COLOUR,C_FILL,C_GUTTER,C_SNAP,NC};
static float ctl[NC]={0,48,67,5,20,40,0,0,0,1};
EXP("procraft_control") void control(int i,float v){if(i>=0&&i<NC)ctl[i]=v;}

/* canvas size, learnt by an action and kept so the layer's copy knows it */
static u32 cw,ch; static u32 keepbuf[2]; static int fresh;
EXP("procraft_kept_buffer") int kept_buffer(int len){return len<=8?(int)keepbuf:0;}
EXP("procraft_kept") void kept(int len){if(len==8){cw=keepbuf[0];ch=keepbuf[1];}}
EXP("procraft_keep") long long keep(void){if(!fresh)return -1;fresh=0;keepbuf[0]=cw;keepbuf[1]=ch;return (long long)(((u64)8<<32)|(u32)keepbuf);}

#define MP 64
#define MV 24
typedef struct{float x,y;}V;
typedef struct{float t;u32 line,fill;int filled,n;V p[MV];}P;
typedef struct{u32 magic,count,w,h;float mx,my;float last[NC];u32 lastline,lastfill;int sel,dots,np;P p[MP];}Doc;
static Doc d;

#define IN_MAX (4<<20)
static u8 in[IN_MAX]; static u8 out[1<<20]; static int olen;
EXP("procraft_layer_in") int layer_in(int len){return len>=0&&len<=IN_MAX?(int)in:0;}
EXP("procraft_layer_out") int layer_out(void){return (int)out;}

EXP("procraft_layer_load") int load(int kind,int len){
  memset(&d,0,sizeof d);d.sel=-1;
  if(len==0)return 0;
  if(len>(int)sizeof d||len<(int)((u8*)d.p-(u8*)&d))return 1;
  memcpy(&d,in,len);
  if(d.magic!=0x31434d43||d.np<0||d.np>MP)return 1;
  return 0;}
EXP("procraft_layer_save") int save(void){
  if(!d.magic)return 0;
  int len=(int)((u8*)(d.p+d.np)-(u8*)&d);memcpy(out,&d,len);return len;}

static float fabs_(float v){return v<0?-v:v;}
static float dist(V a,V b){float x=a.x-b.x,y=a.y-b.y;return __builtin_sqrtf(x*x+y*y);}
static float area(const V*p,int n){float a=0;for(int i=0;i<n;i++){V u=p[i],v=p[(i+1)%n];a+=u.x*v.y-v.x*u.y;}return a/2;}
static int inside(const P*q,V s){int in_=0;for(int i=0,j=q->n-1;i<q->n;j=i++){V a=q->p[i],b=q->p[j];
  if((a.y>s.y)!=(b.y>s.y)&&s.x<(b.x-a.x)*(s.y-a.y)/(b.y-a.y)+a.x)in_=!in_;}return in_;}
static int panel_at(V s){for(int i=d.np-1;i>=0;i--)if(inside(&d.p[i],s))return i;return -1;}

/* keeps the part of q where nx*x+ny*y >= k */
static void clip(const P*q,float nx,float ny,float k,P*r){
  *r=*q;r->n=0;
  for(int i=0;i<q->n;i++){V a=q->p[i],b=q->p[(i+1)%q->n];
    float fa=nx*a.x+ny*a.y-k,fb=nx*b.x+ny*b.y-k;
    V got[2];int m=0;
    if(fa>=0)got[m++]=a;
    if((fa>=0)!=(fb>=0)){float u=fa/(fa-fb);got[m].x=a.x+(b.x-a.x)*u;got[m].y=a.y+(b.y-a.y)*u;m++;}
    for(int j=0;j<m;j++)if(r->n<MV&&(r->n==0||dist(r->p[r->n-1],got[j])>.5f))r->p[r->n++]=got[j];}
  if(r->n>1&&dist(r->p[0],r->p[r->n-1])<=.5f)r->n--;}

/* the polygon offset inwards by t; 0 if the panel is too thin for it */
static int mitred(const P*q,float t,V*o){
  float s=area(q->p,q->n)>0?1.f:-1.f;int n=q->n;
  for(int i=0;i<n;i++){V a=q->p[(i+n-1)%n],b=q->p[i],c=q->p[(i+1)%n];
    float l1=dist(a,b),l2=dist(b,c);if(l1<.01f||l2<.01f)return 0;
    V u={(b.x-a.x)/l1,(b.y-a.y)/l1},v={(c.x-b.x)/l2,(c.y-b.y)/l2};
    V p={b.x-s*u.y*t,b.y+s*u.x*t},r={b.x-s*v.y*t,b.y+s*v.x*t};
    float den=u.x*v.y-u.y*v.x;
    if(fabs_(den)<.01f)o[i]=p;else{float k=((r.x-p.x)*v.y-(r.y-p.y)*v.x)/den;o[i].x=p.x+u.x*k;o[i].y=p.y+u.y*k;}}
  for(int i=0;i<n;i++){V a=q->p[i],b=q->p[(i+1)%n],c=o[i],e=o[(i+1)%n];
    if((b.x-a.x)*(e.x-c.x)+(b.y-a.y)*(e.y-c.y)<=0)return 0;}
  return 1;}

static int convex(const P*q){int pos=0,neg=0;for(int i=0;i<q->n;i++){V a=q->p[i],b=q->p[(i+1)%q->n],e=q->p[(i+2)%q->n];
  float z=(b.x-a.x)*(e.y-b.y)-(b.y-a.y)*(e.x-b.x);if(z>1)pos=1;if(z<-1)neg=1;}return !(pos&&neg);}
/* the panel drawn in by t: how many corners, 0 if there is no room left */
static int inset(const P*q,float t,V*o){
  if(!convex(q))return mitred(q,t,o)?q->n:0;
  float s=area(q->p,q->n)>0?1.f:-1.f;P r=*q,tmp;
  for(int i=0;i<q->n;i++){V a=q->p[i],b=q->p[(i+1)%q->n];float l=dist(a,b);if(l<.01f)continue;
    float nx=-s*(b.y-a.y)/l,ny=s*(b.x-a.x)/l;clip(&r,nx,ny,nx*a.x+ny*a.y+t,&tmp);r=tmp;if(r.n<3)return 0;}
  memcpy(o,r.p,sizeof(V)*r.n);return r.n;}

/* corners nearly on top of each other become one */
static void tidy(P*q,float near){for(int i=0;i<q->n&&q->n>3;){if(dist(q->p[i],q->p[(i+1)%q->n])<near){
    int j=(i+1)%q->n;for(int k=j;k+1<q->n;k++)q->p[k]=q->p[k+1];q->n--;i=0;}else i++;}}

static int cut(V a,V b){
  float dx=b.x-a.x,dy=b.y-a.y,l=__builtin_sqrtf(dx*dx+dy*dy);dx/=l;dy/=l;
  if(ctl[C_SNAP]>.5f){ /* within about 7 degrees of level or upright */
    V m={(a.x+b.x)/2,(a.y+b.y)/2};
    if(fabs_(dy)<.122f){dx=dx<0?-1:1;dy=0;a.y=b.y=m.y;a.x=m.x-dx*l/2;b.x=m.x+dx*l/2;}
    else if(fabs_(dx)<.122f){dy=dy<0?-1:1;dx=0;a.x=b.x=m.x;a.y=m.y-dy*l/2;b.y=m.y+dy*l/2;}}
  float nx=-dy,ny=dx,gap=ctl[C_GAPV]*dx*dx+ctl[C_GAPH]*dy*dy,k=nx*a.x+ny*a.y;
  int done=0,count=d.np;
  float small=(float)d.w*d.w/2500;
  for(int i=0;i<count&&d.np<MP;i++){
    P*q=&d.p[i];float lo=1e9f,hi=-1e9f;int hits=0;
    for(int e=0;e<q->n;e++){V u=q->p[e],v=q->p[(e+1)%q->n];
      float fu=nx*u.x+ny*u.y-k,fv=nx*v.x+ny*v.y-k;
      if((fu>=0)!=(fv>=0)){float s=fu/(fu-fv);float x=u.x+(v.x-u.x)*s,y=u.y+(v.y-u.y)*s;
        float at=(x-a.x)*dx+(y-a.y)*dy;if(at<lo)lo=at;if(at>hi)hi=at;hits++;}}
    if(hits<2||hi-lo<1)continue;
    float over=(hi<l?hi:l)-(lo>0?lo:0);
    if(over<(hi-lo)*.5f)continue;               /* the drag must go most of the way across */
    P one,two;clip(q,nx,ny,k+gap/2,&one);clip(q,-nx,-ny,-(k-gap/2),&two);
    if(one.n<3||two.n<3||fabs_(area(one.p,one.n))<small||fabs_(area(two.p,two.n))<small)continue;
    tidy(&one,d.w/150.f+2);tidy(&two,d.w/150.f+2);
    d.p[i]=one;d.p[d.np++]=two;done=1;}
  if(done)d.sel=-1;
  return done;}

static u32 rgb(const float*c){u32 r=(u32)(c[0]*255+.5f),g=(u32)(c[1]*255+.5f),b=(u32)(c[2]*255+.5f);return r<<16|g<<8|b;}
static u32 line_colour(u32 brush){u32 t[6]={0x000000,brush,0xffffff,0x808080,0xd92626,0x2659d9};int i=(int)ctl[C_COLOUR];return t[i>=0&&i<6?i:0];}
static int fill_on(void){return (int)ctl[C_FILL]!=0;}
static u32 fill_colour(u32 brush){int i=(int)ctl[C_FILL];return i==2?0x000000:i==3?brush:0xffffff;}

/* settings changed since they were last applied go to the selected panel, or to every panel */
static void apply(u32 brush,int tap){
  int th=ctl[C_THICK]!=d.last[C_THICK];
  int co=ctl[C_COLOUR]!=d.last[C_COLOUR]||(tap&&(int)ctl[C_COLOUR]==1&&brush!=d.lastline);
  int fi=ctl[C_FILL]!=d.last[C_FILL]||(tap&&(int)ctl[C_FILL]==3&&brush!=d.lastfill);
  for(int i=0;i<d.np;i++){if(d.sel>=0&&i!=d.sel)continue;P*q=&d.p[i];
    if(th)q->t=ctl[C_THICK];
    if(co)q->line=line_colour(brush);
    if(fi){q->filled=fill_on();q->fill=fill_colour(brush);}}
  if(ctl[C_SIDE]!=d.mx||ctl[C_TOP]!=d.my){
    float W=d.w,H=d.h,ox=d.mx,oy=d.my,x=ctl[C_SIDE],y=ctl[C_TOP];
    for(int i=0;i<d.np;i++)for(int j=0;j<d.p[i].n;j++){V*v=&d.p[i].p[j];
      if(fabs_(v->x-ox)<1)v->x=x;else if(fabs_(v->x-(W-ox))<1)v->x=W-x;
      if(fabs_(v->y-oy)<1)v->y=y;else if(fabs_(v->y-(H-oy))<1)v->y=H-y;}
    d.mx=x;d.my=y;}
  if(co||th)d.lastline=brush; if(fi)d.lastfill=brush;
  if(tap){d.lastline=brush;d.lastfill=brush;}
  for(int i=0;i<NC;i++)d.last[i]=ctl[i];}

static void create(u32 brush,V a,V b,float tol){
  float x0,y0,x1,y1,mx,my;
  if(cw&&ch){mx=ctl[C_SIDE];my=ctl[C_TOP];if(mx*2>cw*.8f)mx=cw*.4f;if(my*2>ch*.8f)my=ch*.4f;
    d.w=cw;d.h=ch;x0=mx;y0=my;x1=cw-mx;y1=ch-my;}
  else{if(dist(a,b)<tol)return;x0=a.x<b.x?a.x:b.x;x1=a.x<b.x?b.x:a.x;y0=a.y<b.y?a.y:b.y;y1=a.y<b.y?b.y:a.y;
    if(x1-x0<tol||y1-y0<tol)return;mx=ctl[C_SIDE];my=ctl[C_TOP];d.w=(u32)(x1+x0);d.h=(u32)(y1+y0);}
  d.magic=0x31434d43;d.mx=mx;d.my=my;d.np=1;d.sel=-1;d.dots=1;
  P*q=&d.p[0];memset(q,0,sizeof *q);q->t=ctl[C_THICK];q->line=line_colour(brush);q->filled=fill_on();q->fill=fill_colour(brush);q->n=4;
  q->p[0]=(V){x0,y0};q->p[1]=(V){x1,y0};q->p[2]=(V){x1,y1};q->p[3]=(V){x0,y1};
  for(int i=0;i<NC;i++)d.last[i]=ctl[i];d.lastline=d.lastfill=brush;}

static u32 u32at(const u8*p){return p[0]|p[1]<<8|p[2]<<16|(u32)p[3]<<24;}
static float f32at(const u8*p){float f;memcpy(&f,p,4);return f;}

EXP("procraft_layer_add") int add(int len){
  V a={0,0},b={0,0};int n=0;float far=0,col[3]={0,0,0};
  for(int at=0;at+6<=len;){int id=in[at]|in[at+1]<<8;u32 l=u32at(in+at+2);at+=6;if(l>(u32)(len-at))break;
    if(id==2){n=l/32;for(int i=0;i<n;i++){V s={f32at(in+at+i*32),f32at(in+at+i*32+4)};if(!i)a=s;b=s;float r=dist(a,s);if(r>far)far=r;}}
    if(id==3&&l>=12)for(int i=0;i<3;i++)col[i]=f32at(in+at+i*4);
    at+=l;}
  if(!n)return 1;
  u32 brush=rgb(col);
  float tol=(cw?cw:d.w?d.w:1000)/55.f;if(tol<12)tol=12;
  if(!d.magic){create(brush,a,b,tol);return 1;}

  int tap=far<tol,mode=(int)ctl[C_MODE];
  float shaky=(d.w?d.w:1000)/300.f;if(shaky<4)shaky=4;
  if(mode==1)tap=far<shaky;
  int was=(int)d.last[C_MODE];
  apply(brush,tap);
  if(mode!=1)d.dots=0;else if(was!=1)d.dots=1;
  if(mode==0){
    if(tap){int i=panel_at(a);d.sel=i==d.sel?-1:i;}else cut(a,b);
  }else if(mode==1){
    d.sel=-1;
    float reach=tol*2.2f,best=reach;int bp=-1,bv=-1,edge=0;
    for(int i=0;i<d.np;i++)for(int j=0;j<d.p[i].n;j++){float r=dist(a,d.p[i].p[j]);if(r<best){best=r;bp=i;bv=j;}}
    /* the dot in the middle of a side */
    for(int i=0;i<d.np;i++)for(int j=0;j<d.p[i].n;j++){V u=d.p[i].p[j],v=d.p[i].p[(j+1)%d.p[i].n];
      if(dist(u,v)<d.w/80.f*4.4f)continue;V c={(u.x+v.x)/2,(u.y+v.y)/2};float r=dist(a,c);if(r<best){best=r;bp=i;bv=j;edge=1;}}
    if(bp<0){best=reach;for(int i=0;i<d.np;i++)for(int j=0;j<d.p[i].n;j++){
        V u=d.p[i].p[j],v=d.p[i].p[(j+1)%d.p[i].n];float ex=v.x-u.x,ey=v.y-u.y,ll=ex*ex+ey*ey;if(ll<1)continue;
        float s=((a.x-u.x)*ex+(a.y-u.y)*ey)/ll;s=s<0?0:s>1?1:s;V c={u.x+ex*s,u.y+ey*s};float r=dist(a,c);
        if(r<best){best=r;bp=i;bv=j;edge=1;}}}
    if(tap||(bp<0&&far<tol))d.dots=was!=1?1:!d.dots;
    else if(bp>=0){P*q=&d.p[bp];P before=*q;float mx=b.x-a.x,my=b.y-a.y;
      if(edge){ /* a side slides across itself */
        V*u=&q->p[bv],*v=&q->p[(bv+1)%q->n];float l=dist(*u,*v),nx=-(v->y-u->y)/l,ny=(v->x-u->x)/l,m=mx*nx+my*ny;
        u->x+=nx*m;u->y+=ny*m;v->x+=nx*m;v->y+=ny*m;}
      else{V*v=&q->p[bv];v->x+=mx;v->y+=my;
        if(ctl[C_SNAP]>.5f)for(int j=0;j<q->n;j+=1){if(j==bv||(j!=(bv+1)%q->n&&j!=(bv+q->n-1)%q->n))continue;
          if(fabs_(q->p[j].x-v->x)<shaky)v->x=q->p[j].x;if(fabs_(q->p[j].y-v->y)<shaky)v->y=q->p[j].y;}}
      if(edge){ /* a side stops before it would cross the rest of the panel */
        float was_=area(before.p,before.n),now=area(q->p,q->n);
        if(was_*now<=0||fabs_(now)<(float)d.w*d.w/2500||(convex(&before)&&!convex(q)))*q=before;}
      d.dots=1;}
  }else if(mode==2){
    d.sel=-1;int i=panel_at(a);
    if(tap&&i>=0){for(int j=i;j+1<d.np;j++)d.p[j]=d.p[j+1];d.np--;}
  }
  return 1;}

/* ColorDrop: on a border recolours it, inside a panel fills it */
EXP("procraft_layer_fill") int fill(int len){
  V s={0,0};float col[3]={0,0,0};
  for(int at=0;at+6<=len;){int id=in[at]|in[at+1]<<8;u32 l=u32at(in+at+2);at+=6;if(l>(u32)(len-at))break;
    if(id==1)s.x=f32at(in+at);if(id==2)s.y=f32at(in+at);if(id==3)for(int i=0;i<3;i++)col[i]=f32at(in+at+i*4);at+=l;}
  if(!d.magic)return 0;
  int i=panel_at(s);if(i<0)return 0;
  P*q=&d.p[i];V o[MV];
  P wide=*q;
  int m=inset(q,q->t+d.w/150.f,o);
  if(!m){q->line=rgb(col);return 1;}
  memcpy(wide.p,o,sizeof(V)*m);wide.n=m;
  if(inside(&wide,s)){q->filled=1;q->fill=rgb(col);}else q->line=rgb(col);
  return 1;}

/* the drawn record: field 2 = an item of colour (3), opacity (6), outlines (25) */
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
static void outline(const V*p,int n){put32(n);for(int i=0;i<n;i++){putf(p[i].x);putf(p[i].y);}outlines++;}
static void end(void){set32(count_at,outlines);set32(outline_at,olen-outline_at-4);set32(item_at,olen-item_at-4);}
static void ring(const P*q,float from,float width,u32 c){
  P in_=*q;V o[MV],i2[MV];
  if(from>0){int n=inset(q,from,o);if(!n)return;memcpy(in_.p,o,sizeof(V)*n);in_.n=n;}
  int m=inset(&in_,width,i2);
  if(m){begin(c);outline(in_.p,in_.n);outline(i2,m);end();return;}
  float s=area(in_.p,in_.n)>0?1.f:-1.f; /* too thin to hollow out: stroke each side */
  for(int i=0;i<in_.n;i++){V a=in_.p[i],b=in_.p[(i+1)%in_.n];float l=dist(a,b);if(l<.5f)continue;
    float nx=-s*(b.y-a.y)/l*width/2,ny=s*(b.x-a.x)/l*width/2;V e[4]={a,b,{b.x+nx,b.y+ny},{a.x+nx,a.y+ny}};
    begin(c);outline(e,4);end();}}

EXP("procraft_layer_draw") int draw(void){
  olen=0;
  if(!d.magic)return 0;
  if(ctl[C_GUTTER]>.5f){
    V all[4]={{0,0},{(float)d.w,0},{(float)d.w,(float)d.h},{0,(float)d.h}};
    begin(0xffffff);outline(all,4);for(int i=0;i<d.np;i++)outline(d.p[i].p,d.p[i].n);end();}
  for(int i=0;i<d.np;i++){P*q=&d.p[i];
    if(q->filled){begin(q->fill);outline(q->p,q->n);end();}
    ring(q,0,q->t,q->line);}
  float w=d.w/250.f;if(w<3)w=3;
  if(d.sel>=0&&d.sel<d.np)ring(&d.p[d.sel],d.p[d.sel].t+w,w,0x1e90ff);
  if(d.dots){static const float c[12][2]={{1,0},{.866f,.5f},{.5f,.866f},{0,1},{-.5f,.866f},{-.866f,.5f},{-1,0},{-.866f,-.5f},{-.5f,-.866f},{0,-1},{.5f,-.866f},{.866f,-.5f}};
    float r=d.w/80.f;if(r<6)r=6;
    for(int i=0;i<d.np;i++)for(int j=0;j<d.p[i].n;j++){V u=d.p[i].p[j],v=d.p[i].p[(j+1)%d.p[i].n],o[12];
      for(int k=0;k<12;k++){o[k].x=u.x+c[k][0]*r;o[k].y=u.y+c[k][1]*r;}
      begin(0x1e90ff);outline(o,12);end();
      if(dist(u,v)<d.w/80.f*4.4f)continue; /* no room for a middle dot on a tiny side */
      for(int k=0;k<12;k++){o[k].x=(u.x+v.x)/2+c[k][0]*r;o[k].y=(u.y+v.y)/2+c[k][1]*r;}
      begin(0x1e90ff);outline(o,12);end();}}
  return olen;}

/* the tools panel */
static char js[2048];static int jn;
static void s_(const char*s){while(*s)js[jn++]=*s++;}
static void num(int v){char t[12];int n=0;if(v<0){js[jn++]='-';v=-v;}do t[n++]='0'+v%10;while(v/=10);while(n)js[jn++]=t[--n];}
static void choice(const char*label,const char*opts,int c){s_("{\"type\":\"choice\",\"label\":\"");s_(label);s_("\",\"options\":[");s_(opts);s_("],\"chosen\":");num((int)ctl[c]);s_("},");}
static void slider(const char*label,int lo,int hi,int c){s_("{\"type\":\"slider\",\"label\":\"");s_(label);s_("\",\"least\":");num(lo);s_(",\"most\":");num(hi);s_(",\"step\":1,\"value\":");num((int)ctl[c]);s_(",\"unit\":\" px\"},");}
static int mini;
static void panel(void){
  jn=0;s_("{\"title\":\"Comic panels\",\"rows\":[");
  if(mini){choice("My finger does","\"Cut / Select\",\"Move points\",\"Delete\"",C_MODE);
    s_("{\"type\":\"button\",\"label\":\"All settings\"}]}");show_panel(js,jn);return;}
  s_("{\"type\":\"button\",\"label\":\"Minimize\"},");
  choice("My finger does","\"Cut / Select\",\"Move points\",\"Delete\"",C_MODE);
  slider("Horizontal space (side margin)",0,300,C_SIDE);
  slider("Vertical space (top/bottom margin)",0,300,C_TOP);
  slider("Frame thickness",1,40,C_THICK);
  slider("Gap between side-by-side panels",0,120,C_GAPH);
  slider("Gap between stacked panels",0,120,C_GAPV);
  choice("Border color","\"Black\",\"Brush\",\"White\",\"Grey\",\"Red\",\"Blue\"",C_COLOUR);
  choice("Panel fill","\"None\",\"White\",\"Black\",\"Brush\"",C_FILL);
  choice("Outside the panels","\"See-through\",\"White\"",C_GUTTER);
  s_("{\"type\":\"switch\",\"label\":\"Snap nearly straight cuts\",\"on\":");s_(ctl[C_SNAP]>.5f?"true":"false");
  s_("},{\"type\":\"text\",\"text\":\"Leave this open and tap or drag on your Comic panels layer. Changes show at your next touch.\"}]}");
  show_panel(js,jn);}
static void learn(void){u64 s=(u64)canvas_size();u32 w=(u32)s,h=(u32)(s>>32);if(w&&h){cw=w;ch=h;fresh=1;}}
EXP("procraft_action") int action(int i){learn();mini=0;panel();return 0;}
EXP("procraft_panel_event") int panel_event(int row,float v){
  learn();
  if(mini){if(row==1){mini=0;panel();}else if(row==0){ctl[C_MODE]=v;set_control(C_MODE,v);}return 0;}
  if(row==0){mini=1;panel();return 0;}
  int c=row-1;if(c>=0&&c<NC){ctl[c]=v;set_control(c,v);}return 0;}
