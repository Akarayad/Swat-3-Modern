/* SWAT 3 modernisation: in-memory hooks only. Nothing on disk is altered. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#define TC __attribute__((thiscall))
#define U32(p,o) (*(DWORD*)((BYTE*)(p)+(o)))
#define PTR(p,o) (*(BYTE**)((BYTE*)(p)+(o)))
#define APP   (*(BYTE**)0x6b0448)
static FILE*lf; static char dir[MAX_PATH];
void lg(const char*f,...){ if(!lf)return; va_list a; va_start(a,f); vfprintf(lf,f,a); va_end(a); fputc('\n',lf); fflush(lf); }
/* Hook only if the original bytes match, so an unexpected exe is left alone. */
static void*hook(DWORD at,const char*sig,int n,void*to){
  if(memcmp((void*)at,sig,n)){ lg("SIGNATURE MISMATCH %lx",at); return 0; }
  BYTE*t=VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE); DWORD o;
  memcpy(t,(void*)at,n); t[n]=0xE9; *(DWORD*)(t+n+1)=at+n-(DWORD)(t+n+5);
  VirtualProtect((void*)at,n,PAGE_EXECUTE_READWRITE,&o);
  memset((void*)at,0x90,n); *(BYTE*)at=0xE9; *(DWORD*)(at+1)=(DWORD)to-(at+5);
  VirtualProtect((void*)at,n,o,&o); FlushInstructionCache(GetCurrentProcess(),(void*)at,n); return t; }
static struct{int menu,cross,scale,lean,crouch,radial,light,native; int tabclose; float cone,smooth,deadzone,walk;} cf;
static int ini(const char*k,int d){ char p[MAX_PATH]; sprintf(p,"%s\\swat3modern.ini",dir); return GetPrivateProfileIntA("SWAT3Modern",k,d,p); }
static int SW(void){return U32(APP,0x6c);} static int SH(void){return U32(APP,0x70);}
static int hudscale(void){ if(cf.scale>0)return cf.scale; int s=(SH()+360)/720; return s<1?1:s; }
/* the crosshair is drawn by the held item's component (0x65-0x73), centred on screen; it has its own percentage on top of the HUD scale */
static int isreticle(BYTE*c,int w){ DWORD t=U32(c,0x40); return t>=0x65&&t<=0x73&&w<=128; }
typedef int (TC*Disp)(BYTE*,int,int); static Disp oDisp;
typedef void(TC*V0)(BYTE*); static V0 oDraw;
typedef int (TC*Blit)(BYTE*,BYTE*,RECT*,RECT*);
static BYTE*cur; static HWND gw; static int blurtest;

/* ---- radial equipment menu: lays the game's own item cells on a wheel ---- */
enum{A_FIRE=0,A_CROUCH=3,A_TOGGLE=5,A_LLEAN=7,A_RLEAN=8,A_NOLEAN=9,A_STATUS=0x20,A_COLLAPSE=0x35};
static struct{int open,n,hover,pend; float mx,my; BYTE*it[16]; int sx[16],sy[16],px[16],py[16],vis[16];} rd;
/* a cell caches its position three times: layout, image, tint panel */
static void place(BYTE*c,int x,int y){ U32(c,0x28)=x;U32(c,0x2c)=y;U32(c,0x88)=x;U32(c,0x8c)=y;U32(c,0xdc)=x;U32(c,0xe0)=y; }
static int isammo(BYTE*c){ DWORD a=U32(c,0x44); return a==0x17||a==0x18; }
static int alive(BYTE*c){ BYTE*p=PTR(c,0x48); return p&&p[0xdf0]!=3&&p[0xdf0]!=4; }
static void rclose(BYTE*c,int pick){ if(!rd.open)return; int act=(pick&&rd.hover>=0)?(int)U32(rd.it[rd.hover],0x44):-1;
  for(int i=0;i<rd.n;i++){ place(rd.it[i],rd.sx[i],rd.sy[i]); U32(rd.it[i],0x24)=rd.vis[i]; if(isammo(rd.it[i]))rd.it[i][0x118]=0; }
  rd.open=0; rd.hover=-1; if(act>=0){ oDisp(c,act,1); rd.pend=act; } }
static void ropen(BYTE*c){ static const int order[]={0x1f,0x1b,0x1c,0x1d,0x1e,0x18,0x17,0x1a,0x19,0x16,0x15};
  if(rd.open||!alive(c)||!U32(c,0x24))return; rd.n=0; rd.hover=-1; rd.mx=rd.my=0; int n=U32(c,0x38); BYTE**v=(BYTE**)PTR(c,0x34);
  int gun=((int(TC*)(BYTE*))0x5e9cc0)(PTR(c,0x48)),k=0,cnt=0; BYTE*sel[11]={0};
  for(int o=0;o<11;o++){ for(int i=0;i<n;i++){ DWORD t=U32(v[i],0x40); if(t<0x65||t>0x7f||U32(v[i],0x44)!=(DWORD)order[o])continue;
      int sl=*(short*)(v[i]+0x48); if(order[o]==0x17||order[o]==0x18){ if(sl!=gun||U32(v[i],0x44)!=(DWORD)order[o])continue; } else if(!sl)continue;
      sel[o]=v[i];break;} if(sel[o])cnt++; }
  for(int o=0;o<11;o++) if(sel[o]){ double a=-1.5707963+6.2831853*k/cnt; rd.it[k]=sel[o]; rd.sx[k]=U32(sel[o],0x28); rd.sy[k]=U32(sel[o],0x2c); rd.vis[k]=U32(sel[o],0x24);
      rd.px[k]=SW()/2+(int)lround(cos(a)*150)-39; rd.py[k]=SH()/2+(int)lround(sin(a)*112)-15;
      place(sel[o],rd.px[k],rd.py[k]); U32(sel[o],0x24)=1; if(isammo(sel[o]))sel[o][0x118]=1; k++; }
  rd.n=k; rd.open=k>0; }
static void raim(float dx,float dy){ rd.mx+=dx; rd.my+=dy; float r=sqrtf(rd.mx*rd.mx+rd.my*rd.my); if(r>140){rd.mx*=140/r;rd.my*=140/r;r=140;}
  if(r<cf.deadzone){rd.hover=-1;return;} double a=atan2(rd.my,rd.mx)+1.5707963; int i=(int)lround(a/6.2831853*rd.n); rd.hover=((i%rd.n)+rd.n)%rd.n; }
static int TC hDisp(BYTE*c,int a,int d){ BYTE*p=PTR(c,0x48);
  if(cf.radial&&a==A_STATUS){ if(d==1)ropen(c); else rclose(c,1); return 0; }
  if(rd.open){ if(a==A_FIRE){ if(d==1)rclose(c,1); return 0; } if(a>=0x15&&a<=0x1f)rclose(c,0); }
  if(d==1&&cf.tabclose){ BYTE*m=0; for(DWORD i=0;i<U32(c,0x38);i++){BYTE*v=((BYTE**)PTR(c,0x34))[i]; if(U32(v,0)==0x65ff9c)m=v;} /* command menu */
    if(m){ static BYTE*hid; if(U32(m,0x24))hid=0;
      if(a==A_COLLAPSE&&U32(m,0x24)&&*(WORD*)(m+0x140)==1){ U32(m,0x24)=0; hid=m; } /* top list: put the menu away */
      else if(hid==m&&a>=0x37&&a<=0x40){ U32(m,0x24)=1; hid=0; } } } /* a number key brings it back */
  if(d==1&&p&&alive(c)){
    if(cf.lean&&a==A_LLEAN&&((int(TC*)(BYTE*))0x5e32f0)(p)) a=A_NOLEAN;
    else if(cf.lean&&a==A_RLEAN&&((int(TC*)(BYTE*))0x5e3310)(p)) a=A_NOLEAN;
    else if(cf.crouch&&a==A_CROUCH) a=A_TOGGLE; }
  return oDisp(c,a,d); }
/* cell state (0 idle, 1 gold, 2 unavailable) is set before the engine renders labels, tint and icon */
typedef int(TC*Cell)(BYTE*,void*,void*); static Cell oCell;
static int TC hCell(BYTE*c,void*a,void*b){ if(rd.open&&rd.hover>=0) for(int i=0;i<rd.n;i++) if(rd.it[i]==c&&U32(c,0x108)!=2) U32(c,0x108)=(i==rd.hover); return oCell(c,a,b); }
/* mouse look is suspended while the wheel is open; movement steers the wheel */
typedef int(TC*Look)(BYTE*); static Look oLook;
static int TC hLook(BYTE*c){ static int was; if(!rd.open){was=0;return oLook(c);}
  POINT q; int cx=SW()/2,cy=SH()/2; GetCursorPos(&q); if(was&&(q.x!=cx||q.y!=cy)) raim((float)(q.x-cx),(float)(q.y-cy)); was=1; SetCursorPos(cx,cy); return 0; }
/* ---- flashlight: true cone. The engine drops a fixed 20-unit light at the ray hit. ---- */
static int ncm; typedef void(TC*LSet)(BYTE*,float*,float*,float,float*); static LSet oLSet;
static struct{BYTE*h;float d;DWORD t;} ls[64];
static void TC hLSet(BYTE*h,float*pos,float*col,float rad,float*org){
  if(!cf.light||(DWORD)__builtin_return_address(0)!=0x624507){ oLSet(h,pos,col,rad,org); return; }
  float v[3]={pos[0]-org[0],pos[1]-org[1],pos[2]-org[2]}; float d=sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]); if(d<1){oLSet(h,pos,col,rad,org);return;}
  for(int i=0;i<3;i++)v[i]/=d; float hit=d+6; DWORD now=GetTickCount(); int k=((DWORD)h>>2)&63; 
  if(ls[k].h!=h||now-ls[k].t>250){ls[k].h=h;ls[k].d=hit;} else if(hit>ls[k].d){ float f=1-expf(-(float)(now-ls[k].t)/cf.smooth); ls[k].d+=(hit-ls[k].d)*f; } else ls[k].d=hit;
  ls[k].t=now; float e=ls[k].d,r=e*cf.cone; if(r<rad)r=rad; if(r>260)r=260; float off=r*0.30f; if(off<6)off=6; if(off>e*0.5f)off=e*0.5f;
  float np[3]; for(int i=0;i<3;i++)np[i]=org[i]+v[i]*(e-off);
  if(ncm) lg("light h=%p hit=%.0f r %.1f->%.1f col %.2f %.2f %.2f",h,hit,rad,r,col[0],col[1],col[2]); oLSet(h,np,col,r,org); }
/* ---- smooth character movement. In single player the engine snaps every AI character to whole-unit positions (0x5ea40a) and only
   online clients get smoothing, so at high frame rates they visibly shake. Ease the position used to pose the model, for the
   duration of that call only; the position used by AI, collision and networking is never changed. ---- */
typedef void(TC*Pose)(BYTE*); static Pose oPose;
static struct{BYTE*o;float p[3],v[3],t;} sm[64];
static int isai(BYTE*o){ return o[0xfb8]!=1&&!(((int(*)(int))0x4300f0)(o[0xaf4])&0xff)&&((int(*)(void))0x42e360)(); }
static void TC hPose(BYTE*o){ float*pos=(float*)(o+0x1c),raw[3]; memcpy(raw,pos,12); if(cf.walk<=0||!isai(o)){ oPose(o); return; }
  float now=*(float*)0x6b044c; int k=-1; for(int i=0;i<64&&k<0;i++)if(sm[i].o==o)k=i; int fresh=k<0;
  if(fresh){ k=0; for(int i=1;i<64;i++)if(sm[i].t<sm[k].t||!sm[i].o){k=i; if(!sm[i].o)break;} sm[k].o=o; }
  float d[3]; for(int i=0;i<3;i++)d[i]=raw[i]-sm[k].p[i]; float dt=now-sm[k].t;
  if(fresh||dt<0||dt>0.5f||d[0]*d[0]+d[1]*d[1]+d[2]*d[2]>48*48){ memcpy(sm[k].p,raw,12); memset(sm[k].v,0,12); }
  else if(dt>0){ float w=2/cf.walk,e=expf(-w*dt); /* critically damped spring, exact for any frame time */
    for(int i=0;i<3;i++){ float x=-d[i],j=(sm[k].v[i]+w*x)*dt; sm[k].p[i]=raw[i]+(x+j)*e; sm[k].v[i]=(sm[k].v[i]-w*j)*e; } }
  sm[k].t=now; memcpy(pos,sm[k].p,12); oPose(o); memcpy(pos,raw,12); }
/* ---- native resolution, before the engine reads its settings ---- */
typedef int(WINAPI*WM)(HINSTANCE,HINSTANCE,LPSTR,int); static WM oWM;
static int WINAPI hWM(HINSTANCE a,HINSTANCE b,LPSTR c,int d){ SetProcessDPIAware(); if(cf.native){ *(int*)0x6c0d60=GetSystemMetrics(0); *(int*)0x6c0d64=GetSystemMetrics(1); lg("native %dx%d",*(int*)0x6c0d60,*(int*)0x6c0d64);} return oWM(a,b,c,d); }

static void dump(BYTE*c){ int n=U32(c,0x38); BYTE**v=(BYTE**)PTR(c,0x34);
  lg("app=%p screen=%lux%lu back=%p ctrl=%p pawn=%p comps=%d",APP,U32(APP,0x6c),U32(APP,0x70),PTR(PTR(APP,0),0x424),c,PTR(c,0x48),n);
  for(int i=0;i<n;i++) lg(" comp %2d vt=%lx type=%lx vis=%ld pos=%ld,%ld act=%lx slot=%d",i,U32(v[i],0),U32(v[i],0x40),U32(v[i],0x24),U32(v[i],0x28),U32(v[i],0x2c),U32(v[i],0x44),*(short*)(v[i]+0x48)); }

/* ---- scripted self-test (only active when swat3modern.test exists) ---- */
typedef struct{int t,k,a,b;char s[40];}Cmd; static Cmd cm[200]; static int icm; static DWORD t0; static int logblt;
static void loadtest(void){ char p[MAX_PATH],l[128],w[16]; sprintf(p,"%s\\swat3modern.test",dir); FILE*f=fopen(p,"r"); if(!f)return;
  while(ncm<200&&fgets(l,128,f)){ Cmd*c=&cm[ncm]; memset(c,0,sizeof*c); int t; if(sscanf(l,"%d %15s",&t,w)!=2)continue; c->t=t;
    if(!strcmp(w,"act")){c->k=1;sscanf(l,"%*d %*s %x %d",&c->a,&c->b);} else if(!strcmp(w,"shot")){c->k=2;sscanf(l,"%*d %*s %39s",c->s);}
    else if(!strcmp(w,"aim")){c->k=6;sscanf(l,"%*d %*s %d %d",&c->a,&c->b);} else if(!strcmp(w,"done"))c->k=3; else if(!strcmp(w,"dump"))c->k=4; else if(!strcmp(w,"st"))c->k=7; else if(!strcmp(w,"view")){c->k=8;sscanf(l,"%*d %*s %d %d",&c->a,&c->b);} else if(!strcmp(w,"cam")){c->k=9;sscanf(l,"%*d %*s %d %d %39s",&c->a,&c->b,c->s);} else if(!strcmp(w,"light")){c->k=10;sscanf(l,"%*d %*s %d",&c->a);} else if(!strcmp(w,"cone")){c->k=14;sscanf(l,"%*d %*s %d",&c->a);} else if(!strcmp(w,"move")){c->k=15;sscanf(l,"%*d %*s %d %d",&c->a,&c->b);} else if(!strcmp(w,"click")){c->k=16;sscanf(l,"%*d %*s %d %d",&c->a,&c->b);} else if(!strcmp(w,"cam?"))c->k=17; else if(!strcmp(w,"freeze"))c->k=12; else if(!strcmp(w,"thaw")){c->k=12;c->a=1;} else if(!strcmp(w,"win"))c->k=13; else if(!strcmp(w,"mates"))c->k=11; else if(!strcmp(w,"blt")){c->k=5;} else continue; ncm++; } fclose(f); }
static void shot(const char*n){ BYTE*app=PTR(APP,0); BYTE*sf=0; 
  for(int o=0x424;o<=0x424&&!sf;o+=4) sf=PTR(app,o); if(!sf){lg("no surface");return;}
  HDC dc=0; HRESULT r=((HRESULT(WINAPI*)(void*,HDC*))PTR(PTR(sf,0),0x44))(sf,&dc); if(r){lg("GetDC %lx",r);return;}
  int w=U32(APP,0x6c),h=U32(APP,0x70); BITMAPINFO bi={{sizeof(BITMAPINFOHEADER),w,h,1,24,BI_RGB}}; void*px; HDC m=CreateCompatibleDC(dc);
  HBITMAP b=CreateDIBSection(m,&bi,DIB_RGB_COLORS,&px,0,0); HGDIOBJ old=SelectObject(m,b); BitBlt(m,0,0,w,h,dc,0,0,SRCCOPY); GdiFlush();
  ((HRESULT(WINAPI*)(void*,HDC))PTR(PTR(sf,0),0x68))(sf,dc);
  int st=(w*3+3)&~3; BITMAPFILEHEADER fh={0x4D42,54+st*h,0,0,54}; bi.bmiHeader.biSizeImage=st*h; char p[MAX_PATH]; sprintf(p,"%s\\%s.bmp",dir,n);
  FILE*f=fopen(p,"wb"); if(f){fwrite(&fh,14,1,f);fwrite(&bi.bmiHeader,40,1,f);fwrite(px,st,h,f);fclose(f);} SelectObject(m,old);DeleteObject(b);DeleteDC(m); lg("SHOT %s",n); }
static void winst(const char*n){ HWND hw=(HWND)PTR(PTR(APP,0),0x10); RECT q; GetWindowRect(hw,&q); lg("WIN %s iconic=%d fg=%d visible=%d rect=%ld,%ld,%ld,%ld",n,IsIconic(hw),GetForegroundWindow()==hw,IsWindowVisible(hw),q.left,q.top,q.right,q.bottom); }
static DWORD WINAPI blur(void*x){ HWND hw=(HWND)PTR(PTR(APP,0),0x10); winst("before"); blurtest=1; SetForegroundWindow(GetShellWindow()); Sleep(1200); winst("away"); DWORD ft=GetWindowThreadProcessId(GetForegroundWindow(),0),me=GetCurrentThreadId(); AttachThreadInput(me,ft,TRUE); BringWindowToTop(hw); SetForegroundWindow(hw); AttachThreadInput(me,ft,FALSE); Sleep(600); winst("back"); return 0; }
static int hold; static float hy,hp;
static void runtest(BYTE*c){ DWORD n=GetTickCount(); if(!t0)t0=n; if(logblt&&++logblt>5)logblt=0; if(hold)for(DWORD q=0;q<U32(c,0x38);q++){BYTE*v=((BYTE**)PTR(c,0x34))[q]; if(U32(v,0x40)==1){*(float*)(v+0x50)=hy;*(float*)(v+0x54)=hp;}}
  while(icm<ncm&&(int)(n-t0)>=cm[icm].t){ Cmd*k=&cm[icm++]; if(k->k==1)hDisp(c,k->a,k->b); if(k->k==2)shot(k->s); if(k->k==4)dump(c); if(k->k==7){BYTE*p=PTR(c,0x48); {BYTE*r=PTR(APP,0xc);lg("proj cx=%g cy=%g fx=%g fy=%g",*(float*)(r+0x44),*(float*)(r+0x48),*(float*)(r+0x4c),*(float*)(r+0x50));} lg("STATE t=%d lean=%.2f crouch=%d item=%d radial=%d hover=%d",k->t,*(float*)(p+0x9ec),*(float*)(p+0x9f0)==*(float*)(p+0x834),((int(TC*)(BYTE*))0x5e9cc0)(p),rd.open,rd.hover);} if(k->k==5)logblt=1; if(k->k==6&&rd.open)raim((float)k->a,(float)k->b); if(k->k==3)lg("DONE");
    BYTE*v1=0; for(DWORD q=0;q<U32(c,0x38);q++) if(U32(((BYTE**)PTR(c,0x34))[q],0x40)==1)v1=((BYTE**)PTR(c,0x34))[q];
    if(k->k==8&&v1){ hold=1; hy=k->a*0.0174533f; hp=k->b*0.0174533f; lg("view was %.3f %.3f",*(float*)(v1+0x50),*(float*)(v1+0x54)); *(float*)(v1+0x50)=k->a*0.0174533f; *(float*)(v1+0x54)=k->b*0.0174533f; }
    if(k->k==12){ static float sv; float*q=(float*)(*(BYTE**)0x6c0ddc+0x4e4); if(!k->a){sv=*q;*q=0;}else *q=sv; }
    if(k->k==13)CloseHandle(CreateThread(0,0,blur,0,0,0));
    if(k->k==14)cf.cone=tanf(k->a*0.0174533f);
    if(k->k==15&&GetForegroundWindow()==gw)SetCursorPos(k->a,k->b);
    if(k->k==16&&GetForegroundWindow()==gw){ if(k->a)mouse_event(MOUSEEVENTF_LEFTDOWN,0,0,0,0); else mouse_event(MOUSEEVENTF_LEFTUP,0,0,0,0); }
    if(k->k==17)for(DWORD q=0;q<U32(c,0x38);q++){BYTE*v=((BYTE**)PTR(c,0x34))[q]; if(U32(v,0x40)>=0x19&&U32(v,0x40)<=0x22) lg("CAM type=%lx vis=%ld pos=%ld,%ld act=%lx grp=%d(%d) view=%ld,%ld,%ld,%ld b8=%ld,%ld cc=%ld label=%ld,%ld alive=%d",U32(v,0x40),U32(v,0x24),U32(v,0x28),U32(v,0x2c),U32(v,0x12c),v[0x130],c[0xa2],U32(v,0x68),U32(v,0x6c),U32(v,0x70),U32(v,0x74),U32(v,0xb8),U32(v,0xbc),U32(v,0xcc),U32(v,0x154),U32(v,0x158),PTR(v,0x128)?PTR(v,0x128)[0x278]:-1);}
    if(k->k==10)cf.light=k->a;
    if(k->k==9&&v1){ BYTE*o=k->a<0?0:((BYTE*(TC*)(BYTE*,int,int))0x41df90)(PTR(*(BYTE**)0x6c0ddc,0x4d4),k->a,1); if(!o)v1[0x58]=0; else { float y=k->b*0.0174533f,ds=(float)atof(k->s),pt=0.08f; v1[0x58]=1; *(float*)(v1+0x5c)=y; *(float*)(v1+0x60)=pt; float cp=cosf(pt);
      *(float*)(v1+0x64)=*(float*)(o+0x1c)-sinf(y)*cp*ds; *(float*)(v1+0x68)=*(float*)(o+0x20)+12+sinf(pt)*ds; *(float*)(v1+0x6c)=*(float*)(o+0x24)-cosf(y)*cp*ds; for(int q=0;q<3;q++)*(float*)(v1+0x70+4*q)=*(float*)(v1+0x64+4*q)-*(float*)(PTR(c,0x48)+0x1c+4*q); } }
    if(k->k==11){ float*me=(float*)(PTR(c,0x48)+0x1c); lg("me %.0f %.0f %.0f",me[0],me[1],me[2]); for(int m=0;m<10;m++){ BYTE*o=((BYTE*(TC*)(BYTE*,int,int))0x41df90)(PTR(*(BYTE**)0x6c0ddc,0x4d4),m,1); if(o)lg(" mate %d %p %.0f %.0f %.0f",m,o,*(float*)(o+0x1c),*(float*)(o+0x20),*(float*)(o+0x24)); } } } }
static Blit oBlit;
static int isback(BYTE*d){ BYTE*a=PTR(APP,0),*f=PTR(d,4); static BYTE*seen; int k=f==PTR(a,0x424)?1:f==PTR(a,0x428)?2:0; if(seen!=f){seen=f;lg("menu target %p: 420=%p 424=%p 428=%p",f,PTR(a,0x420),PTR(a,0x424),PTR(a,0x428));} return k; }
enum{PW=152,PH=108}; /* half size of the pause panel */
/* In-mission pause menu: the engine draws a frozen full-screen image (scene + panel), then buttons and cursor, all 1:1.
   Enlarge panel, buttons and cursor about the centre, and map the mouse back so hit areas match. */
static DWORD menut; static int menuon(void){ return menut&&GetTickCount()-menut<250; }
static LPARAM unscale(LPARAM l){ int s=hudscale(),cx=SW()/2,cy=SH()/2; return MAKELPARAM(cx+((short)LOWORD(l)-cx)/s,cy+((short)HIWORD(l)-cy)/s); }
static int stretch(BYTE*d,RECT*o,BYTE*sc,RECT*q){ BYTE*ds=PTR(d,4),*ss=PTR(sc,4); return ((HRESULT(WINAPI*)(void*,RECT*,void*,RECT*,DWORD,void*))PTR(PTR(ds,0),0x14))(ds,o,ss,q,0x1000200|((sc[0x16]&1)?0x8000:0),0); }
/* dgVoodoo also minimises on deactivation. Veto any minimise that directly follows losing focus; a deliberate one (WM_SYSCOMMAND) passes. */
static WNDPROC below; static int stay; static DWORD lost; static int asked; 
static LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l){
  if((m==WM_ACTIVATEAPP&&!w)||(m==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE)||m==WM_KILLFOCUS){ lost=GetTickCount(); if(ncm&&!blurtest)return 0; }
  if(ncm&&m>=WM_MOUSEMOVE&&m<=WM_LBUTTONUP)lg("mouse %x at %d,%d menu=%d",m,(short)LOWORD(l),(short)HIWORD(l),menuon());
  if(m>=WM_MOUSEMOVE&&m<=WM_MBUTTONDBLCLK&&menuon()) l=unscale(l);
  if(m==WM_SYSCOMMAND&&(w&0xfff0)==SC_MINIMIZE){ asked=1; LRESULT q=CallWindowProcA(below,h,m,w,l); asked=0; return q; }
  return CallWindowProcA(below,h,m,w,l); }
static LRESULT CALLBACK cbt(int c,WPARAM w,LPARAM l){
  if(c==HCBT_MINMAX&&(HWND)w==gw&&!asked){ int k=LOWORD(l); if((k==SW_SHOWMINIMIZED||k==SW_MINIMIZE||k==SW_SHOWMINNOACTIVE||k==SW_FORCEMINIMIZE)&&(GetTickCount()-lost<700||GetForegroundWindow()!=gw)){ lg("minimise vetoed (%d)",k); return 1; } }
  return CallNextHookEx(0,c,w,l); }
/* dgVoodoo reinstates its own procedure on every mode change, so check each frame */
static void subclass(void){ static HHOOK k; if((!stay&&!cf.menu)||!PTR(APP,0)||!PTR(PTR(APP,0),0x424))return; HWND h=(HWND)PTR(PTR(APP,0),0x10); if(!h)return;
  WNDPROC now=(WNDPROC)GetWindowLongA(h,GWL_WNDPROC); if(now==wnd)return; below=now; gw=h; SetWindowLongA(h,GWL_WNDPROC,(LONG)wnd);
  if(stay&&!k)k=SetWindowsHookExA(WH_CBT,cbt,0,GetWindowThreadProcessId(h,0)); lg("window hooked, below=%p",below); }
static void anchor(int*ax,int*ay){ int x=U32(cur,0x28),y=U32(cur,0x2c),w=SW(),h=SH(); *ax=x<w/3?0:x>w*2/3?w:w/2; *ay=y<h/3?0:y>h*2/3?h:h/2; }
static int TC hBlit(BYTE*d,BYTE*sc,RECT*p,RECT*r){ subclass(); if(logblt&&!cur)lg("  raw d=%p s=%p ret=%p,%p %dx%d -> %ld,%ld on %dx%d",d,sc,__builtin_return_address(0),((void**)__builtin_frame_address(0))[0],*(WORD*)(sc+0x10),*(WORD*)(sc+0x12),p?p->left:-1,p?p->top:-1,*(WORD*)(d+0x10),*(WORD*)(d+0x12)); float s=hudscale(); int w=*(WORD*)(sc+0x10),h=*(WORD*)(sc+0x12);
  if(!cur&&cf.menu&&s>1&&*(WORD*)(d+0x10)==SW()&&*(WORD*)(d+0x12)==SH()&&isback(d)){ int cx=SW()/2,cy=SH()/2,k=(int)s;
    if(!p&&!r&&w==SW()&&h==SH()){ int z=oBlit(d,sc,p,r); RECT q={cx-PW,cy-PH,cx+PW,cy+PH},o={cx-PW*k,cy-PH*k,cx+PW*k,cy+PH*k}; stretch(d,&o,sc,&q); menut=GetTickCount(); return z; }
    if(p&&menuon()){ RECT q; if(r)q=*r; else SetRect(&q,0,0,w,h); RECT o={cx+(p->left-cx)*k,cy+(p->top-cy)*k,0,0}; o.right=o.left+(q.right-q.left)*k; o.bottom=o.top+(q.bottom-q.top)*k;
      RECT scr={0,0,SW(),SH()},v; if(!IntersectRect(&v,&o,&scr))return 0; q.left+=(v.left-o.left)/k; q.top+=(v.top-o.top)/k; q.right-=(o.right-v.right)/k; q.bottom-=(o.bottom-v.bottom)/k; return stretch(d,&v,sc,&q); } }
  if(!cur||!p||*(WORD*)(d+0x10)!=SW()||*(WORD*)(d+0x12)!=SH()) return oBlit(d,sc,p,r);
  RECT q; if(r)q=*r; else SetRect(&q,0,0,w,h); int ax,ay,cell=-1; anchor(&ax,&ay);
  if(rd.open) for(int i=0;i<rd.n;i++) if(p->left==rd.px[i]&&p->top==rd.py[i]) cell=i;
  if(cell>=0){ ax=SW()/2; ay=SH()/2; }
  else if(isreticle(cur,w)&&ax==SW()/2&&ay==SH()/2) s*=cf.cross/100.0f;
  if(s==1&&cell<0) return oBlit(d,sc,p,r);
  RECT o={lroundf(ax+(p->left-ax)*s),lroundf(ay+(p->top-ay)*s),0,0}; o.right=o.left+lroundf((q.right-q.left)*s); o.bottom=o.top+lroundf((q.bottom-q.top)*s);
  RECT scr={0,0,SW(),SH()},v; if(!IntersectRect(&v,&o,&scr))return 0; /* clip in source texels */
  q.left+=(v.left-o.left)/s; q.top+=(v.top-o.top)/s; q.right-=(o.right-v.right)/s; q.bottom-=(o.bottom-v.bottom)/s;
  BYTE*ds=PTR(d,4),*ss=PTR(sc,4); DWORD fl=0x1000200|((sc[0x16]&1)?0x8000:0);
  if(logblt)lg("  hud type=%lx %dx%d -> %ld,%ld,%ld,%ld",U32(cur,0x40),w,h,v.left,v.top,v.right,v.bottom);
  return ((HRESULT(WINAPI*)(void*,RECT*,void*,RECT*,DWORD,void*))PTR(PTR(ds,0),0x14))(ds,&v,ss,&q,fl,0); }
/* picture-in-picture 3D views (officer cameras, optiwand): scale the viewport exactly like the frame around it */
typedef int(TC*VP)(void*,RECT*,float,float,float); static VP oVP; static int in3d;
static int TC hVP(void*a,RECT*q,float n,float f,float fov){ int s=hudscale(); if(!cur||U32(cur,0x40)==1)return oVP(a,q,n,f,fov);
  in3d=1; if(s<2||(q->right-q->left>=SW()&&q->bottom-q->top>=SH()))return oVP(a,q,n,f,fov);
  int ax,ay; anchor(&ax,&ay); RECT o={ax+(q->left-ax)*s,ay+(q->top-ay)*s,ax+(q->right-ax)*s,ay+(q->bottom-ay)*s},scr={0,0,SW(),SH()},v; if(!IntersectRect(&v,&o,&scr))return oVP(a,q,n,f,fov);
  if(logblt)lg("  view type=%lx %ld,%ld,%ld,%ld -> %ld,%ld,%ld,%ld",U32(cur,0x40),q->left,q->top,q->right,q->bottom,v.left,v.top,v.right,v.bottom);
  return oVP(a,&v,n,f,fov); }
/* transformed 2D quads (panel tints etc.) get the same anchor transform as the images */
typedef int(TC*DP)(void*,DWORD,DWORD,void*,DWORD,DWORD); static DP oDP;
static int TC hDP(void*dv,DWORD pt,DWORD fvf,void*vb,DWORD n,DWORD fl){ if(logblt&&!cur)lg("  rawquad ret=%p fvf=%lx n=%lu %.0f,%.0f",__builtin_return_address(0),fvf,n,*(float*)vb,((float*)vb)[1]); float s=hudscale();
  if(rd.open&&fvf==0x1c4&&n==4){ /* wheel panels are flushed late, possibly inside another view: match them by position */
    float x=1e9,y=1e9; for(int i=0;i<4;i++){float*v=(float*)((BYTE*)vb+i*32); if(v[0]<x)x=v[0]; if(v[1]<y)y=v[1];}
    for(int i=0;i<rd.n;i++) if(fabsf(x-rd.px[i])<1&&fabsf(y-rd.py[i])<1){ BYTE t[128]; memcpy(t,vb,128); int cx=SW()/2,cy=SH()/2;
      for(int j=0;j<4;j++){float*v=(float*)(t+j*32); v[0]=cx+(v[0]-cx)*s; v[1]=cy+(v[1]-cy)*s;} return oDP(dv,pt,fvf,t,n,fl); } }
  if(cur&&!in3d&&(fvf&0xe)==4&&n<=64){ int ax,ay,cell=-1; anchor(&ax,&ay); int st=16+((fvf&0x40)?4:0)+((fvf&0x80)?4:0)+8*((fvf>>8)&15); float mnx=1e9,mxx=-1e9,mny=1e9;
    for(DWORD i=0;i<n;i++){float*v=(float*)((BYTE*)vb+i*st); if(v[0]<mnx)mnx=v[0]; if(v[0]>mxx)mxx=v[0]; if(v[1]<mny)mny=v[1];}
    int world=U32(cur,0x40)==1; /* component 1 renders the 3D scene: only touch the wheel cells there */
    if(world){ if(rd.open&&fvf==0x1c4&&n==4) for(int i=0;i<rd.n;i++) if(fabsf(mnx-rd.px[i])<1&&fabsf(mny-rd.py[i])<1)cell=i; if(cell<0)return oDP(dv,pt,fvf,vb,n,fl); ax=SW()/2;ay=SH()/2; }
    else if(isreticle(cur,(int)(mxx-mnx))&&ax==SW()/2&&ay==SH()/2) s*=cf.cross/100.0f;
    if(st*n<=4096&&(cell>=0||mxx-mnx<SW()*0.8f)){ BYTE t[4096]; memcpy(t,vb,st*n);
      for(DWORD i=0;i<n;i++){ float*v=(float*)(t+i*st); v[0]=ax+(v[0]-ax)*s; v[1]=ay+(v[1]-ay)*s; } return oDP(dv,pt,fvf,t,n,fl); } }
  return oDP(dv,pt,fvf,vb,n,fl); }
static void hookdev(void){ if(oDP)return; BYTE*r=PTR(APP,0xc); DWORD*sl=(DWORD*)(PTR(r,0)+0x14),o; lg("renderer=%p dp=%lx cx=%g cy=%g fx=%g fy=%g",r,*sl,*(float*)(r+0x44),*(float*)(r+0x48),*(float*)(r+0x4c),*(float*)(r+0x50));
  oDP=(DP)*sl; VirtualProtect(sl,4,PAGE_READWRITE,&o); *sl=(DWORD)hDP; VirtualProtect(sl,4,o,&o); }
static void TC hDraw(BYTE*c){ hookdev(); subclass(); if(rd.open&&!alive(c))rclose(c,0); if(rd.pend>=0){ static int w; if(++w>2){w=0;int q=rd.pend;rd.pend=-1;oDisp(c,q,0);} } if(ncm)runtest(c);
  if(!U32(c,0x24)){oDraw(c);return;}
  for(DWORD i=0;i<U32(c,0x38);i++){ cur=((BYTE**)PTR(c,0x34))[i]; in3d=0; ((V0)U32(PTR(cur,0),0x60))(cur); } cur=0; }
static LONG CALLBACK veh(EXCEPTION_POINTERS*e){ if(e->ExceptionRecord->ExceptionCode==0xC0000005) lg("AV at %p addr %lx",e->ExceptionRecord->ExceptionAddress,(DWORD)e->ExceptionRecord->ExceptionInformation[1]); return EXCEPTION_CONTINUE_SEARCH; }
/* the engine rejects textures over 256 texels; lift the check to 1024 */
static void limit(DWORD at){ DWORD o; if(*(DWORD*)at!=0x100&&*(DWORD*)at!=0x400){lg("limit mismatch %lx",at);return;} VirtualProtect((void*)at,4,PAGE_EXECUTE_READWRITE,&o); *(DWORD*)at=0x400; VirtualProtect((void*)at,4,o,&o); }
static void limit16(DWORD at){ DWORD o; if(*(WORD*)at!=0x100&&*(WORD*)at!=0x400){lg("limit mismatch %lx",at);return;} VirtualProtect((void*)at,2,PAGE_EXECUTE_READWRITE,&o); *(WORD*)at=0x400; VirtualProtect((void*)at,2,o,&o); }
/* the window procedure minimises the game whenever it loses focus; a borderless window should stay put */
typedef BOOL(WINAPI*Show)(HWND,int); static Show oShow;
static BOOL WINAPI hShow(HWND w,int c){ if(c==SW_SHOWMINIMIZED&&(DWORD)__builtin_return_address(0)==0x5581ad){lg("minimise suppressed");return TRUE;} return oShow(w,c); }
/* the pause menu polls the pointer directly, so it is mapped here */
typedef BOOL(WINAPI*GCP)(POINT*); static GCP oGCP;
static BOOL WINAPI hGCP(POINT*q){ BOOL z=oGCP(q); if(ncm&&menuon()){ static void*last; if(last!=__builtin_return_address(0)){last=__builtin_return_address(0);lg("cursor read by %p: %ld,%ld",last,q->x,q->y);} }
  if(z&&menuon()){ int s=hudscale(),cx=SW()/2,cy=SH()/2; q->x=cx+(q->x-cx)/s; q->y=cy+(q->y-cy)/s; } return z; }
static void hookcursor(void){ DWORD*p=(DWORD*)0x65d234,o; FARPROC f=GetProcAddress(GetModuleHandleA("user32"),"GetCursorPos"); if(*p!=(DWORD)f){lg("GetCursorPos import mismatch");return;} oGCP=(GCP)f; VirtualProtect(p,4,PAGE_READWRITE,&o); *p=(DWORD)hGCP; VirtualProtect(p,4,o,&o); }
static void hookshow(void){ DWORD*p=(DWORD*)0x65d260,o; FARPROC f=GetProcAddress(GetModuleHandleA("user32"),"ShowWindow"); if(*p!=(DWORD)f){lg("ShowWindow import mismatch");return;} oShow=(Show)f; VirtualProtect(p,4,PAGE_READWRITE,&o); *p=(DWORD)hShow; VirtualProtect(p,4,o,&o); }
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID x){ if(r!=DLL_PROCESS_ATTACH)return TRUE; DisableThreadLibraryCalls(h);
  GetModuleFileNameA(h,dir,MAX_PATH); *strrchr(dir,'\\')=0; char p[MAX_PATH]; sprintf(p,"%s\\swat3modern.log",dir); lf=fopen(p,"w");
  if(*(DWORD*)0x400000!=0x00905a4d){lg("not swat.exe");return TRUE;}
  AddVectoredExceptionHandler(1,veh);
  cf.scale=ini("HudScale",0); cf.menu=ini("ScalePauseMenu",1); cf.cross=ini("CrosshairScale",100); if(cf.cross<25)cf.cross=25; if(cf.cross>400)cf.cross=400; cf.lean=ini("ToggleLean",1); cf.crouch=ini("ToggleCrouch",1); cf.radial=ini("RadialEquipment",1); cf.light=ini("Flashlight",1); cf.native=ini("NativeResolution",1);
  cf.cone=tanf(ini("FlashlightHalfAngle",17)*0.0174533f); cf.smooth=(float)ini("FlashlightSmoothMs",70); cf.deadzone=25; cf.walk=ini("SmoothMovement",1)?ini("SmoothMovementMs",70)/1000.0f:0; cf.tabclose=ini("TabClosesMenu",1); rd.pend=-1; rd.hover=-1;
  limit(0x565f82);limit(0x565f8a);limit(0x566278);limit(0x566280);limit16(0x5844b4);limit16(0x5844c4);
  stay=ini("StayOnFocusLoss",1); if(stay)hookshow(); if(cf.menu)hookcursor();
  oVP=hook(0x55ac30,"\x56\x8b\x74\x24\x08",5,hVP);
  oDisp=hook(0x499730,"\x57\x8b\xf9\x8b\x47\x24",6,hDisp);
  oDraw=hook(0x4999c0,"\x56\x57\x8b\xf9\x8b\x47\x24",7,hDraw);
  oBlit=hook(0x56b1f0,"\x83\xec\x4c\x53\x55",5,hBlit); oLSet=hook(0x472f70,"\x53\x55\x8b\x5c\x24\x14",6,hLSet); oCell=hook(0x4870c0,"\x56\x8b\xf1\x8b\x46\x24",6,hCell); oLook=hook(0x495870,"\x83\xec\x1c\x56\x8b\xf1",6,hLook); oPose=hook(0x5e9fa0,"\x83\xec\x64\x53\x55",5,hPose); oWM=hook(0x4034d0,"\x55\x8b\xec\x6a\xff",5,hWM); loadtest();
  lg("hooks: disp=%p draw=%p",oDisp,oDraw); return TRUE; }
