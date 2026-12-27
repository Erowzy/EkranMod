#include <ADLX.h>
#include <IDisplays.h>
#include <IDesktops.h>
#include <IDisplaySettings.h>

#define OBJ(type, name) static type##Vtbl name##Table; static type name={&name##Table}; static long name##Release(type* self){return 1;}
OBJ(IADLXDesktopServices, ds)
OBJ(IADLXDisplayServices, vs)
OBJ(IADLXDesktopList, desktops)
OBJ(IADLXDesktop, desktop)
OBJ(IADLXDisplayList, displays)
OBJ(IADLXDisplay, output)
typedef IADLXCustomColorVtbl IADLXDisplayCustomColorVtbl;
OBJ(IADLXDisplayCustomColor, color)
static int saturation=100;
static IADLXDisplay other={&outputTable};
static IADLXDisplayList allOutputs={&displaysTable};
static IADLXDesktop alternate={&desktopTable};
static IADLXDisplayList altMembers={&displaysTable};
static int dual=0,identical=0,sameDevice=0;
void testLayout(int multi, int sameModel, int sameId) {dual=multi;identical=sameModel;sameDevice=sameId;}
static ADLX_RESULT deskService(IADLXSystem* s,IADLXDesktopServices** p){*p=&ds;return ADLX_OK;}
static ADLX_RESULT dispService(IADLXSystem* s,IADLXDisplayServices** p){*p=&vs;return ADLX_OK;}
static ADLX_RESULT list(IADLXDesktopServices* s,IADLXDesktopList** p){*p=&desktops;return ADLX_OK;}
static unsigned begin(IADLXDesktopList* s){return 0;}
static unsigned end(IADLXDesktopList* s){return 1+dual;}
static ADLX_RESULT at(IADLXDesktopList* s,unsigned i,IADLXDesktop** p){*p=i?&alternate:&desktop;return ADLX_OK;}
static ADLX_RESULT point(IADLXDesktop* s,ADLX_Point* p){p->x=0;p->y=0;return ADLX_OK;}
static ADLX_RESULT dims(IADLXDesktop* s,int* w,int* h){
    DEVMODEW d={0};d.dmSize=sizeof(d);
    if(!EnumDisplaySettingsExW(NULL,ENUM_CURRENT_SETTINGS,&d,0)) return ADLX_FAIL;
    *w=d.dmPelsWidth;*h=d.dmPelsHeight;return ADLX_OK;
}
static ADLX_RESULT type(IADLXDesktop* s,ADLX_DESKTOP_TYPE* t){return ADLX_NOT_SUPPORTED;}
static ADLX_RESULT members(IADLXDesktop* s,IADLXDisplayList** p){*p=s==&alternate?&altMembers:&displays;return ADLX_OK;}
static unsigned start(IADLXDisplayList* s){return 0;}
static unsigned size(IADLXDisplayList* s){return s==&allOutputs?1+dual:1;}
static ADLX_RESULT member(IADLXDisplayList* s,unsigned i,IADLXDisplay** p){*p=(s==&altMembers || (s==&allOutputs && dual && i==0))?&other:&output;return ADLX_OK;}
static ADLX_RESULT custom(IADLXDisplayServices* s,IADLXDisplay* d,IADLXDisplayCustomColor** p){*p=&color;return ADLX_OK;}
static ADLX_RESULT supported(IADLXDisplayCustomColor* s,adlx_bool* p){*p=1;return ADLX_OK;}
static ADLX_RESULT range(IADLXDisplayCustomColor* s,ADLX_IntRange* p){p->minValue=0;p->maxValue=200;p->step=1;return ADLX_OK;}
static ADLX_RESULT get(IADLXDisplayCustomColor* s,int* p){*p=saturation;return ADLX_OK;}
static ADLX_RESULT set(IADLXDisplayCustomColor* s,int v){saturation=v;return ADLX_OK;}
static ADLX_RESULT getDisplays(IADLXDisplayServices* d,IADLXDisplayList** p){*p=&allOutputs;return ADLX_OK;}
static ADLX_RESULT getName(IADLXDisplay* d,const char** p){*p=(d==&output || identical)?"EG220Q  ":"Other Panel";return ADLX_OK;}
static ADLX_RESULT unique(IADLXDisplay* d,adlx_size* id){*id=d==&other&&!sameDevice?2:1;return ADLX_OK;}
static ADLX_RESULT source(IADLMapping* m,IADLXDesktop* desk,int* ad,int* src,int* b,int* d,int* f){
    *src=desk==&alternate?1:0;return ADLX_OK;
}
IADLMapping* mappingTest(void) {
    static IADLMappingVtbl vt={.ADLIdsFromADLXDesktop=source};
    static IADLMapping map={&vt};
    return &map;
}
IADLXSystem* simulatedADLX(void){
    outputTable.UniqueId=unique;
    static IADLXSystemVtbl sysTable={.GetDisplaysServices=dispService,.GetDesktopsServices=deskService};
    static IADLXSystem sys={&sysTable};
    outputTable.Acquire=outputRelease;
    outputTable.Name=getName;vsTable.GetDisplays=getDisplays;displaysTable.End=size;
    dsTable.Release=dsRelease;vsTable.Release=vsRelease;
    desktopsTable.Release=desktopsRelease;desktopTable.Release=desktopRelease;
    displaysTable.Release=displaysRelease;outputTable.Release=outputRelease;colorTable.Release=colorRelease;
    dsTable.GetDesktops=list;desktopsTable.Begin=begin;desktopsTable.End=end;desktopsTable.At_DesktopList=at;
    desktopTable.TopLeft=point;desktopTable.Size=dims;desktopTable.Type=type;desktopTable.GetDisplays=members;
    displaysTable.Begin=start;displaysTable.Size=size;displaysTable.At_DisplayList=member;
    vsTable.GetCustomColor=custom;colorTable.IsSaturationSupported=supported;
    colorTable.GetSaturationRange=range;colorTable.GetSaturation=get;colorTable.SetSaturation=set;
    return &sys;
}
