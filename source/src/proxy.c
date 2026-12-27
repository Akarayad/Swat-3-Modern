/* dsound.dll pass-through: every call goes to the real system DLL. */
#include <windows.h>
static HMODULE real;
static FARPROC get(const char*n){
  if(!real){ char p[MAX_PATH]; UINT k=GetSystemDirectoryA(p,MAX_PATH-16); lstrcpyA(p+k,"\\dsound.dll"); real=LoadLibraryA(p); }
  return real?GetProcAddress(real,n):0; }
#define F(name,args,call) __declspec(dllexport) HRESULT WINAPI p_##name args { HRESULT (WINAPI*f)args=(void*)get(#name); return f?f call:E_FAIL; }
#define V void*
F(DirectSoundCreate,(V a,V b,V c),(a,b,c))
F(DirectSoundEnumerateA,(V a,V b),(a,b))
F(DirectSoundEnumerateW,(V a,V b),(a,b))
F(DllCanUnloadNow,(void),())
F(DllGetClassObject,(V a,V b,V c),(a,b,c))
F(DirectSoundCaptureCreate,(V a,V b,V c),(a,b,c))
F(DirectSoundCaptureEnumerateA,(V a,V b),(a,b))
F(DirectSoundCaptureEnumerateW,(V a,V b),(a,b))
F(GetDeviceID,(V a,V b),(a,b))
F(DirectSoundFullDuplexCreate,(V a,V b,V c,V d,V e,V f1,V g,V h,V i,V j),(a,b,c,d,e,f1,g,h,i,j))
F(DirectSoundCreate8,(V a,V b,V c),(a,b,c))
F(DirectSoundCaptureCreate8,(V a,V b,V c),(a,b,c))
