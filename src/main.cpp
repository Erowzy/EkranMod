#include "system.hpp"
#include <numeric>
#include "art.hpp"
#include <windowsx.h>


namespace ekran {
using namespace art;
Backend& platform();
constexpr int width = 656, height = 548, maxRows = 6;
constexpr unsigned white = 0xf6f7fc, light = 0xb5bccc, muted = 0x979fb4, edge = 0x303644;
constexpr unsigned accent = 0x7ee7de, lilac = 0xc3a5ff;
enum Control { none, selector, normal, gaming, refresh, minimize, closeApp, undo, keep,
    updatePage, addProfile, previousPage, nextPage, editLeft, editRight, back, save, removeProfile,
    lakeArt, neonArt, slider, autoCheck, autoInstall, checkNow, installNow, updateBack, firstRow=100 };
enum class Page { home, editor, updates };
const RectF controls[] = {{},{24,69,608,76},{24,229,296,233},{336,229,296,233},
    {496,13,38,36},{544,13,38,36},{592,13,40,36},{398,488,103,40},{511,488,121,40},
    {330,13,155,36},{484,166,148,42},{183,168,36,36},{281,168,36,36},
    {216,326,90,28},{528,326,90,28},{363,484,120,42},{496,484,136,42},{24,484,120,42},
    {360,370,128,44},{500,370,132,44},{126,373,198,38},
    {24,237,608,76},{24,324,608,76},{24,484,214,42},{251,484,381,42},{518,65,114,40}};
const RectF fields[]={{24,155,608,44},{24,245,184,44},{220,245,184,44},{416,245,216,44},{24,370,86,44}};
struct PendingInstall {
    Package package;
    bool restart=false;
};
PendingInstall pendingInstall;

void label(Graphics& g,const wstring& text,RectF area,float size,unsigned color,
           bool bold=false,StringAlignment align=StringAlignmentNear,bool multiline=false) {
    FontFamily family(L"Segoe UI");
    Font font(family.IsAvailable()?&family:FontFamily::GenericSansSerif(),size,
              bold?FontStyleBold:FontStyleRegular,UnitPixel);
    SolidBrush brush(rgb(color));
    StringFormat format(StringFormat::GenericTypographic());
    format.SetAlignment(align);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetTrimming(StringTrimmingEllipsisCharacter);
    format.SetFormatFlags(multiline ? 0 : StringFormatFlagsNoWrap);
    g.DrawString(text.c_str(),-1,&font,area,&format,&brush);
}

void check(Graphics& g,float x,float y,Color c) {
    line(g,x,y,x+3,y+3,c,1.8f);
    line(g,x+3,y+3,x+9,y-3.5f,c,1.8f);
}
void screenIcon(Graphics& g,float x,float y) {
    rounded(g,{x,y,26,18},3,rgb(0,0),rgb(0xced5e7),1.8f);
    line(g,x+13,y+18,x+13,y+23,rgb(0xced5e7),1.8f);
    line(g,x+7,y+23,x+19,y+23,rgb(0xced5e7),1.8f);
}

class Window {
    HWND hwnd;
    Backend& backend;
    Switch transaction;
    vector<Screen> screens;
    wstring selected, message;
    bool all=false, busy=false, warning=false, menu=false;
    int hover=none, pressed=none, focus=none, scroll=0, cursor=0;
    ULONGLONG deadline=0;
    int lastSecond=0;
    float scale=1;
    Settings settings;
    bool writable=true;
    Page page=Page::home;
    int first=0, editing=0;
    bool neon=false;
    HWND edits[5]{};
    HFONT editFont=nullptr;
    HBRUSH editBrush=CreateSolidBrush(RGB(26,30,42));
    wstring validation;
    std::shared_ptr<Job> job;
    Package package;
    wstring updateStatus=L"Henüz kontrol edilmedi.";
    bool updateError=false, downloading=false;

    int count() const { return int(settings.profiles.size()); }
    bool ready() const { return !package.exe.empty(); }
    bool available() const { return package.release.version>currentVersion; }
    bool hot(int id) const { return hover==id || focus==id; }
    int rows() const { return int(screens.size()) + (screens.size()>1); }
    int visible() const { return std::min(maxRows,rows()); }
    int seconds() const {
        auto now=GetTickCount64();
        return now<deadline?int((deadline-now+999)/1000):0;
    }
    vector<wstring> keys() const {
        vector<wstring> result;
        for (const auto& s : screens) if (all || selected==s.key) result.push_back(s.key);
        return result;
    }
    bool active(const Profile& p) const {
        if (screens.empty()) return false;
        for (const auto& s : screens)
            if ((all || selected==s.key) && !s.matches(p)) return false;
        return true;
    }
    wstring summary(const Screen& s) const {
        wstring desc=dimensions(s.mode.width,s.mode.height);
        if (s.mode.hz>1) desc+=L"   ·   "+to_wstring(s.mode.hz)+L" Hz";
        if (s.color.value>=0) desc+=L"   ·   Doygunluk "+to_wstring(s.color.value);
        return desc;
    }

    void title(Graphics& g) const {
        logo(g,23,16);
        label(g,L"Ekran Modu",{66,12,300,36},20,white,true);
        label(g,versionText(currentVersion),{196,14,70,36},13,muted);
        if (page==Page::home && !transaction.pending()) {
            if (hot(updatePage) || available()) rounded(g,controls[updatePage],9,rgb(0x232d39));
            label(g,ready()?L"Güncelleme hazır":available()?L"Yeni sürüm var":L"Güncellemeler",
                controls[updatePage],14,available()?accent:light,true,StringAlignmentCenter);
        }
        for (int i=refresh;i<=closeApp;++i) {
            if (hover==i || focus==i)
                rounded(g,controls[i],8,rgb(i==closeApp?0xb53251:0x282e3d));
        }
        if (page==Page::home) {
        Pen pen(rgb(light),1.7f);
        g.DrawArc(&pen,507.5f,23.5f,15.f,15.f,-12.f,330.f);
        line(g,521,20.9f,521,26.5f,rgb(light),1.6f);
        line(g,521,26.5f,515.5f,26.5f,rgb(light),1.6f);
        }
        line(g,539,22,539,40,rgb(edge));
        line(g,556,32,570,32,rgb(light),1.6f);
        line(g,606,25,618,37,rgb(white),1.7f);
        line(g,618,25,606,37,rgb(white),1.7f);
    }

    void monitor(Graphics& g) const {
        bool hot=hover==selector || focus==selector || menu;
        rounded(g,controls[selector],14,rgb(hot?0x212634:0x1a1e2a),rgb(hot?0x707c9b:edge));
        screenIcon(g,44,95);
        const auto current=findScreen(screens,selected);
        wstring name=L"Monitör bulunamadı", info=L"Yenilemek için F5 tuşuna bas.";
        if (all) {
            name=L"Tüm monitörler";
            info=to_wstring(screens.size())+L" ekran birlikte değişecek";
        } else if (current) {
            name=current->name+(current->primary?L"  (Ana ekran)":L"");
            info=summary(*current);
        }
        label(g,name,{89,82,485,24},16,white,true);
        label(g,info,{89,108,485,22},14,light);
        if (rows()>1) {
            float y=menu?110:104,dy=menu?-6:6;
            line(g,595,y,601,y+dy,rgb(light),1.9f);
            line(g,601,y+dy,607,y,rgb(light),1.9f);
        }
    }
    void card(Graphics& g,int id,const Profile& p) const {
        bool play=p.neon, hot=hover==id || focus==id, on=active(p);
        auto r=controls[id];
        float x=r.X,y=r.Y;
        unsigned tint=play?lilac:accent;
        auto state=g.Save();
        g.TranslateTransform(x,y);
        rounded(g,{0,0,296,233},16,rgb(hot?(play?0x2c243e:0x1d2d3b):0x1a1e2a));
        auto clip=g.Save();
        GraphicsPath scene;
        roundedPath(scene,{0,0,296,159},16);
        g.SetClip(&scene,CombineModeIntersect);
        g.SetClip(RectF(0,0,296,136),CombineModeIntersect);
        if (play) arcade(g); else lake(g);
        if (pressed==id) box(g,{0,0,296,136},rgb(0x0a0b13,55));
        g.Restore(clip);
        int d=std::gcd(p.width,p.height);
        wstring badge=to_wstring(p.width/d)+L":"+to_wstring(p.height/d);
        if (p.hz) badge+=L"  ·  "+to_wstring(p.hz)+L" Hz";
        float badgeWidth=std::min(182.f,std::max(52.f,19.f+badge.size()*7.6f));
        rounded(g,{14,14,badgeWidth,24},7,rgb(0x080d20,190),rgb(0xffffff,45));
        label(g,badge,{14,14,badgeWidth,24},13,white,true,StringAlignmentCenter);
        if (first+id-normal>0 && !transaction.pending()) {
            int edit=id==normal?editLeft:editRight;
            rounded(g,{192,97,90,28},8,rgb(this->hot(edit)?0x38364e:0x0c1122,235),rgb(this->hot(edit)?tint:0x565772));
            label(g,L"Düzenle",{192,97,90,28},14,this->hot(edit)?tint:white,true,StringAlignmentCenter);
        }
        if (on) {
            rounded(g,{208,14,74,24},12,rgb(0x0a1121,225));
            check(g,219,26,rgb(tint));
            label(g,L"Etkin",{234,14,47,24},13,tint,true);
        }
        label(g,p.title,{19,150,230,34},22,white,true);
        Color arrow=rgb(hot?tint:muted);
        line(g,260,167,274,167,arrow,2);
        line(g,268,161,274,167,arrow,2);
        line(g,268,173,274,167,arrow,2);
        label(g,dimensions(p.width,p.height),{20,190,103,24},15,light);
        line(g,126,194,126,210,rgb(0x43495a));
        Pen drop(rgb(tint),1.6f);
        GraphicsPath path;
        path.AddBezier(150.f,194.f,148.f,198.f,144.f,201.f,144.f,204.f);
        path.AddBezier(144.f,204.f,144.f,212.f,156.f,212.f,156.f,204.f);
        path.AddBezier(156.f,204.f,156.f,201.f,152.f,198.f,150.f,194.f);
        path.CloseFigure();
        g.DrawPath(&drop,&path);
        label(g,L"Doygunluk "+to_wstring(p.saturation),{163,190,124,24},15,light);
        rounded(g,{0,0,296,233},16,rgb(0,0),rgb(on||hot?tint:edge),hot?2:on?1.6f:1);
        g.Restore(state);
    }
    void button(Graphics& g,int id,const wstring& text,bool primary=false,bool danger=false,bool enabled=true) const {
        unsigned bg=primary?(hot(id)?0xaffaf0:accent):(hot(id)?0x353e50:0x222837);
        unsigned fg=danger?0xff9d9d:primary?0x111827:white;
        rounded(g,controls[id],10,rgb(enabled?bg:0x191e29),rgb(hot(id)&&enabled?accent:primary&&enabled?bg:edge));
        label(g,text,controls[id],15,enabled?fg:muted,true,StringAlignmentCenter);
    }
    void home(Graphics& g) const {
        monitor(g);
        label(g,L"Profiller  ·  "+to_wstring(count()),{24,166,157,42},18,white,true);
        if (count()>2) {
            for (int id:{previousPage,nextPage}) {
                float x=controls[id].X+18,dx=id==previousPage?-3:3;
                if (hot(id)) rounded(g,controls[id],9,rgb(0x2d3446));
                line(g,x-dx,180,x+dx,186,rgb(light),1.7f);
                line(g,x-dx,192,x+dx,186,rgb(light),1.7f);
            }
            label(g,to_wstring(1+first/2)+L" / "+to_wstring((count()+1)/2),{219,168,62,36},13,light,true,StringAlignmentCenter);
        }
        button(g,addProfile,L"+  Yeni profil",true,false,count()<maxProfiles && !transaction.pending());
        card(g,normal,settings.profiles[first]);
        if (first+1<count()) card(g,gaming,settings.profiles[first+1]);
        else {
            rounded(g,controls[gaming],16,rgb(hot(gaming)?0x202937:0x161b25),rgb(hot(gaming)?accent:edge));
            circle(g,484,327,22,rgb(0x233943));
            line(g,474,327,494,327,rgb(accent),2);
            line(g,484,317,484,337,rgb(accent),2);
            label(g,L"Yeni profil oluştur",{336,357,296,30},16,light,true,StringAlignmentCenter);
        }
        footer(g);
    }
    wstring field(int i) const {
        wchar_t value[64]{};
        GetWindowTextW(edits[i],value,64);
        return value;
    }
    int number(int i) const {
        auto value=field(i);
        if (value.empty() || value.size()>5 || value.find_first_not_of(L"0123456789")!=wstring::npos) return -1;
        return int(wcstol(value.c_str(),nullptr,10));
    }
    void editor(Graphics& g) const {
        label(g,editing==count()?L"Yeni profil":L"Profili düzenle",{24,65,608,40},25,white,true);
        const wchar_t* captions[]={L"Profil adı",L"Genişlik (px)",L"Yükseklik (px)",L"Yenileme hızı (Hz)",L"AMD doygunluğu"};
        for (int i=0;i<5;i++) {
            auto r=fields[i];
            label(g,captions[i],{r.X,r.Y-32,240,25},15,light,true);
            rounded(g,r,10,rgb(0x1a1e2a),rgb(GetFocus()==edits[i]?accent:edge),1.4f);
        }
        label(g,L"0 = Otomatik",{416,293,216,23},13,muted);
        float pos=132+std::clamp(number(4),0,200)*0.93f;
        line(g,132,392,318,392,rgb(0x414959),5);
        if (pos>132) line(g,132,392,pos,392,rgb(accent),5);
        circle(g,pos,392,hot(slider)?9:7,rgb(accent));
        label(g,L"0",{126,403,32,22},12,muted);
        label(g,L"200",{290,403,39,22},12,muted,false,StringAlignmentFar);
        label(g,L"Kart görünümü",{360,338,250,25},15,light,true);
        for (int id:{lakeArt,neonArt}) {
            bool chosen=(id==neonArt)==neon;
            auto r=controls[id];
            unsigned c=id==neonArt?lilac:accent;
            rounded(g,r,10,rgb(hot(id)?0x313547:0x1a1e2a),rgb(chosen?c:edge),1.5f);
            circle(g,r.X+22,392,5,rgb(c));
            label(g,id==neonArt?L"Neon":L"Göl",{r.X+39,370,85,44},15,chosen?c:light,true);
        }
        label(g,validation.empty()?L"Kaydettiğin profili ana menüden uygulayabilirsin.":validation,
            {24,430,608,39},14,validation.empty()?muted:0xffb88b,false,StringAlignmentNear,true);
        if (editing<count()) button(g,removeProfile,L"Profili sil",false,true);
        button(g,back,L"Vazgeç");
        button(g,save,L"Kaydet",true);
    }
    void updates(Graphics& g) const {
        label(g,L"Güncellemeler",{24,65,608,40},25,white,true);
        rounded(g,{24,118,608,102},14,rgb(0x1a1e2a),rgb(edge));
        label(g,L"Ekran Modu  "+versionText(currentVersion),{44,128,260,30},17,white,true);
        label(g,L"GitHub  ·  Erowzy/EkranMod",{291,128,320,30},14,muted,false,StringAlignmentFar);
        label(g,updateStatus,{44,158,565,54},15,updateError?0xffbc91:accent,false,StringAlignmentNear,true);
        for (int id:{autoCheck,autoInstall}) {
            bool check=id==autoCheck, value=check?settings.check:settings.automatic;
            auto r=controls[id];
            rounded(g,r,14,rgb(hot(id)?0x242c3b:0x1a1e2a),rgb(hot(id)?0x606a81:edge));
            label(g,check?L"Otomatik kontrol":L"Otomatik güncelleme",{44,r.Y+11,490,27},16,white,true);
            label(g,check?L"Açılışta ve her 6 saatte bir yeni sürüm ara.":L"Yeni sürümü indir ve programı kapattığımda kur.",
                {44,r.Y+38,495,25},14,light);
            rounded(g,{558,r.Y+24,52,28},14,rgb(value?accent:0x424a5d));
            circle(g,value?596:572,r.Y+38,10,rgb(value?0x101921:white));
        }
        label(g,!validation.empty()?validation:ready()&&settings.automatic?L"Güncelleme çıkışta kurulacak. Profillerin korunacak.":
            L"Yalnızca kararlı sürümler yüklenir. İndirilen dosyanın SHA-256 değeri doğrulanır.",
            {24,406,608,64},14,validation.empty()?light:0xffbc91,false,StringAlignmentNear,true);
        button(g,checkNow,job?(downloading?L"İndiriliyor…":L"Kontrol ediliyor…"):L"Şimdi kontrol et",false,false,!job);
        if (!job && available()) button(g,installNow,ready()?L"Kur ve yeniden başlat":L"Güncellemeyi indir",true);
        button(g,updateBack,L"Geri");
    }
    void footer(Graphics& g) const {
        if (transaction.pending() && !busy) {
            label(g,L"Bu ayarlar korunsun mu?",{24,482,355,25},16,white,true);
            label(g,to_wstring(seconds())+L" saniye sonra geri alınacak.",{24,508,360,21},14,light);
            for (int id : {undo,keep}) {
                bool hot=hover==id || focus==id, yes=id==keep;
                rounded(g,controls[id],10,rgb(yes?(hot?0xabf7ef:accent):(hot?0x383f52:0x222734)));
                label(g,yes?L"Koru":L"Geri al",controls[id],15,yes?0x111827:white,true,StringAlignmentCenter);
            }
            return;
        }
        wstring status=message;
        bool error=warning;
        if (status.empty()) {
            for (const auto& s:screens) {
                if ((all || s.key==selected) && !s.color.error.empty()) {
                    status=(all?s.name+L" — ":L"")+s.color.error;
                    error=true;
                    break;
                }
            }
        }
        if (hover==refresh && !busy) {
            status=L"Monitör listesini ve geçerli ayarları yenile (F5)";
            error=false;
        }
        if (status.empty()) status=all?L"Seçtiğin profil tüm monitörlere uygulanır.":
            L"Seçtiğin profil yalnızca bu monitöre uygulanır.";
        unsigned c=error?0xffc68e:busy?lilac:message.empty()?muted:accent;
        Pen pen(rgb(c),1.5f);
        g.DrawEllipse(&pen,25.f,496.f,18.f,18.f);
        if (!message.empty() && !error && !busy && hover!=refresh) check(g,29.5f,505,rgb(c));
        else label(g,error?L"!":L"i",{25,495,18,19},13,c,true,StringAlignmentCenter);
        label(g,status,{55,469,579,72},14,error?c:light,false,StringAlignmentNear,true);
    }
    void dropdown(Graphics& g) const {
        box(g,{0,149,width,height-149},rgb(0x0d1018,175));
        rounded(g,{24,151,608,float(visible()*47+12)},12,rgb(0x222735),rgb(0x444c63));
        for (int i=scroll;i<scroll+visible();++i) {
            float y=157+47.f*(i-scroll);
            bool group=i==int(screens.size());
            const auto* s=group?nullptr:&screens[i];
            bool selectedRow=group?all:!all && selected==s->key;
            if (i==cursor || hover==firstRow+i)
                rounded(g,{30,y,590,45},8,rgb(0x343c51));
            if (selectedRow) check(g,45,y+22,rgb(accent));
            label(g,group?L"Tüm monitörler":s->name+(s->primary?L"  (Ana ekran)":L""),
                  {70,y,340,45},15,white,selectedRow);
            label(g,group?to_wstring(screens.size())+L" ekran":dimensions(s->mode.width,s->mode.height),
                  {426,y,174,45},14,light,false,StringAlignmentFar);
        }
        if (rows()>visible()) {
            float unit=visible()*47.f/rows();
            rounded(g,{623,157+scroll*unit,4,visible()*unit},2,rgb(muted));
        }
    }
    void paint() const {
        PAINTSTRUCT ps;
        HDC hdc=BeginPaint(hwnd,&ps);
        RECT bounds{}; GetClientRect(hwnd,&bounds);
        if (bounds.right>0 && bounds.bottom>0) {
            // A 2x surface keeps fine lines and text smooth at 100% scaling.
            int factor=scale<1.5f ? 2 : 1;
            int w=bounds.right,h=bounds.bottom,tw=w*factor,th=h*factor;
            vector<unsigned> pixels(tw*th);
            {
                Bitmap buffer(tw,th,tw*4,PixelFormat32bppRGB,reinterpret_cast<BYTE*>(pixels.data()));
                Graphics g(&buffer);
                g.Clear(rgb(0x10131c));
                g.SetSmoothingMode(SmoothingModeAntiAlias);
                g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                g.ScaleTransform(scale*factor,scale*factor);
                title(g);
                if (page==Page::editor) editor(g);
                else if (page==Page::updates) updates(g);
                else home(g);
                if (menu) dropdown(g);
                Pen outline(rgb(0x343b4c));
                g.DrawRectangle(&outline,0.f,0.f,width-1.f,height-1.f);
            }
            if (factor==2) {
                for (int y=0;y<h;y++) for (int x=0;x<w;x++) {
                    auto p=pixels.data()+2*(y*tw+x);
                    unsigned rb=(p[0]&0xff00ff)+(p[1]&0xff00ff)+(p[tw]&0xff00ff)+(p[tw+1]&0xff00ff);
                    unsigned green=(p[0]&0xff00)+(p[1]&0xff00)+(p[tw]&0xff00)+(p[tw+1]&0xff00);
                    pixels[y*w+x]=((rb>>2)&0xff00ff)|((green>>2)&0xff00);
                }
            }
            BITMAPINFO bitmap{};
            auto& header=bitmap.bmiHeader;
            header.biSize=sizeof(header);
            header.biWidth=w; header.biHeight=-h;
            header.biPlanes=1; header.biBitCount=32;
            SetDIBitsToDevice(hdc,0,0,w,h,0,0,0,h,pixels.data(),&bitmap,DIB_RGB_COLORS);
        }
        EndPaint(hwnd,&ps);
    }
    int hit(LPARAM pos) const {
        float x=GET_X_LPARAM(pos)/scale,y=GET_Y_LPARAM(pos)/scale;
        if (busy) return none;
        if (menu) {
            if (x>=30 && x<622 && y>=157 && y<157+visible()*47)
                return firstRow+scroll+int((y-157)/47);
            return none;
        }
        for (int id:buttons()) if (controls[id].Contains(x,y)) return id;
        return none;
    }
    vector<int> buttons() const {
        vector<int> ids;
        if (transaction.pending()) return {undo,keep,closeApp};
        if (page==Page::editor) {
            ids={slider,lakeArt,neonArt,save,back};
            if (editing<count()) ids.push_back(removeProfile);
        } else if (page==Page::updates) {
            ids={autoCheck,autoInstall};
            if (!job) {
                ids.push_back(checkNow);
                if (available()) ids.push_back(installNow);
            }
            ids.push_back(updateBack);
        } else {
            if (rows()>1) ids.push_back(selector);
            if (first) ids.push_back(editLeft);
            if (first+1<count()) ids.push_back(editRight);
            ids.push_back(normal); ids.push_back(gaming);
            if (count()<maxProfiles) ids.push_back(addProfile);
            if (count()>2) { ids.push_back(previousPage); ids.push_back(nextPage); }
            ids.push_back(updatePage);
            ids.push_back(refresh);
        }
        ids.push_back(minimize); ids.push_back(closeApp);
        return ids;
    }
    void layoutEdits() {
        if (!edits[0]) return;
        auto font=CreateFontW(-int(18*scale),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        for (int i=0;i<5;++i) {
            auto r=fields[i];
            SetWindowPos(edits[i],nullptr,int((r.X+12)*scale),int((r.Y+11)*scale),
                int((r.Width-24)*scale),int(25*scale),SWP_NOZORDER|SWP_NOACTIVATE);
            SendMessageW(edits[i],WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        }
        if (editFont) DeleteObject(editFont);
        editFont=font;
    }
    void goHome() {
        page=Page::home;
        for (auto& e:edits) if (e) { DestroyWindow(e); e=nullptr; }
        SetFocus(hwnd);
        hover=focus=pressed=none;
        validation.clear();
        load();
    }
    void openEditor(int index) {
        if (index<=0 || index>=maxProfiles || index>count()) return;
        editing=index;
        Profile p=index<count()?settings.profiles[index]:game;
        if (index==count()) {
            p.title.clear();
            if (auto m=findScreen(screens,selected); m && !all) {
                p.width=m->mode.width; p.height=m->mode.height;
                p.saturation=m->color.value>=0?m->color.value:100;
            }
        }
        page=Page::editor;
        neon=p.neon;
        validation.clear();
        wstring values[]={p.title,to_wstring(p.width),to_wstring(p.height),to_wstring(p.hz),to_wstring(p.saturation)};
        for (int i=0;i<5;++i) {
            edits[i]=CreateWindowExW(0,L"EDIT",values[i].c_str(),WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL|(i?ES_NUMBER:0),
                0,0,1,1,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
            if (!edits[i]) { goHome(); warning=true; message=L"Profil düzenleyici açılamadı."; return; }
            SendMessageW(edits[i],EM_SETLIMITTEXT,i==0?maxName:5,0);
        }
        layoutEdits();
        SetFocus(edits[0]);
        SendMessageW(edits[0],EM_SETSEL,0,-1);
    }
    void setSlider(int value) {
        SetWindowTextW(edits[4],to_wstring(std::clamp(value,0,200)).c_str());
        redraw();
    }
    bool persist(Settings next) {
        if (!writable || !saveSettings(next)) {
            validation=L"Ayarlar yazılamadı. %LOCALAPPDATA%\\EkranModu\\settings.json dosyasını kontrol et.";
            return false;
        }
        settings=std::move(next);
        validation.clear();
        return true;
    }
    void changeProfile(bool deleting) {
        auto next=settings;
        if (deleting) {
            if (editing<=0 || editing>=count()) return;
            auto prompt=L"“"+next.profiles[editing].title+L"” profili silinsin mi?\nMevcut ekran ayarların değişmeyecek.";
            if (MessageBoxW(hwnd,prompt.c_str(),L"Profili sil",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return;
            next.profiles.erase(next.profiles.begin()+editing);
        } else {
            wstring name=field(0);
            name.erase(0,name.find_first_not_of(L" \t"));
            name.erase(name.find_last_not_of(L" \t")+1);
            Profile p{name,number(1),number(2),number(4),number(3),neon};
            validation=profileError(next.profiles,editing,p);
            if (!validation.empty()) return;
            if (editing==count()) next.profiles.push_back(p);
            else next.profiles[editing]=p;
        }
        if (!persist(std::move(next))) return;
        first=std::min(editing,count()-1)/2*2;
        goHome();
        message=deleting?L"Profil silindi. Ekran ayarları değişmedi.":L"Profil kaydedildi. Uygulamak için kartına tıkla.";
        warning=false;
    }
    void cycle(int direction) {
        int pages=(count()+1)/2;
        first=((first/2+pages+direction)%pages)*2;
        hover=focus=none;
        message.clear();
        warning=false;
        redraw();
    }
    void beginCheck(bool download) {
        if (job) return;
        downloading=download;
        updateStatus=download?L"Yeni sürüm indiriliyor ve doğrulanıyor…":L"GitHub’da yeni sürüm aranıyor…";
        updateError=false;
        job=startJob(download);
        SetTimer(hwnd,3,250,nullptr);
        redraw();
    }
    void pollCheck() {
        if (!job || !job->done) return;
        KillTimer(hwnd,3);
        updateError=!job->error.empty();
        if (updateError) updateStatus=job->error;
        else {
            if (!ready() || !job->result.exe.empty() || job->result.release.version!=package.release.version)
                package=std::move(job->result);
            updateStatus=!available()?L"En güncel sürümü kullanıyorsun.":
                versionText(package.release.version)+(ready()?L" indirildi ve doğrulandı.":L" yayımlandı. Güncellemeyi indirebilirsin.");
        }
        job.reset();
        if (settings.automatic && !downloading && !updateError && available() && !ready()) beginCheck(true);
        redraw();
    }
    void toggle(int id) {
        auto next=settings;
        if (id==autoCheck) {
            next.check=!settings.check;
            if (!next.check) next.automatic=false;
        } else {
            next.automatic=!settings.automatic;
            if (next.automatic) next.check=true;
        }
        if (!persist(std::move(next))) return;
        if (settings.check && !ready() && (!available() || settings.automatic)) beginCheck(settings.automatic);
    }
    void redraw() { InvalidateRect(hwnd,nullptr,FALSE); }
    void load() {
        screens=backend.scan();
        if (!findScreen(screens,selected))
            selected=screens.empty()?L"":screens.front().key;
        if (screens.size()<2) all=false;
        warning=screens.empty();
        message=warning?L"Etkin monitör bulunamadı. Ekran bağlantısını kontrol et.":L"";
        if (!writable) {
            warning=true;
            message=L"Ayarlar okunamadı. settings.json dosyası korunuyor. Profil kaydı kapalı.";
        }
        hover=pressed=none;
        menu=false;
        redraw();
    }
    void showBusy(const wchar_t* msg) {
        busy=true; hover=focus=none;
        message=msg; warning=false;
        SetCursor(LoadCursorW(nullptr,IDC_WAIT)); redraw(); UpdateWindow(hwnd);
    }
    void done(const wstring& msg,bool error) {
        busy=false;
        SetCursor(LoadCursorW(nullptr,IDC_ARROW));
        load();
        message=msg; warning=error;
        redraw();
    }
    void revert() {
        KillTimer(hwnd,1);
        showBusy(L"Önceki ayarlara dönülüyor…");
        bool ok=transaction.rollback();
        done(ok?L"Önceki ayarlara dönüldü.":L"Geri alma doğrulanamadı. Windows ve AMD ekran ayarlarını kontrol et.",!ok);
    }
    void apply(const Profile& profile) {
        showBusy(L"Ekran ayarları kontrol ediliyor…");
        auto error=transaction.apply(keys(),profile);
        done(error.empty()?wstring(profile.title)+L" uygulandı.":error,!error.empty());
        if (transaction.pending()) {
            deadline=GetTickCount64()+15000;
            lastSecond=15;
            if (!SetTimer(hwnd,1,200,nullptr)) { revert(); return; }
            // Keep the confirmation within the work area after a resolution reduction.
            arrange(nullptr);
            SetForegroundWindow(hwnd);
        }
    }
    void reveal() {
        scroll=std::clamp(scroll,std::max(0,cursor-visible()+1),cursor);
        scroll=std::min(scroll,rows()-visible());
    }
    void activate(int id) {
        if (busy) return;
        focus=hover=none;
        if (menu) {
            if (id>=firstRow && id<firstRow+rows()) {
                all=id-firstRow==int(screens.size());
                if (!all) selected=screens[id-firstRow].key;
                load();
            }
            menu=false;
        } else if (id==closeApp) { SendMessageW(hwnd,WM_CLOSE,0,0); return; }
        else if (transaction.pending()) {
            if (id==undo || !seconds()) revert();
            else if (id==keep) {
                KillTimer(hwnd,1);
                transaction.keep();
                done(L"Yeni ekran ayarları korundu.",false);
            }
        } else if (id==minimize) ShowWindow(hwnd,SW_MINIMIZE);
        else if (id==back || id==updateBack) goHome();
        else if (page==Page::editor) {
            if (id==save || id==removeProfile) changeProfile(id==removeProfile);
            else if (id==lakeArt || id==neonArt) neon=id==neonArt;
        } else if (page==Page::updates) {
            if (id==autoCheck || id==autoInstall) toggle(id);
            else if (id==checkNow) beginCheck(false);
            else if (id==installNow && !job && available()) {
                if (ready()) {
                    pendingInstall.restart=true;
                    SendMessageW(hwnd,WM_CLOSE,0,0);
                    return;
                }
                beginCheck(true);
            }
        } else if (id==updatePage) {
            validation.clear(); page=Page::updates;
        } else if (id==addProfile || (id==gaming && first+1==count())) openEditor(count());
        else if (id==editLeft || id==editRight) openEditor(first+(id==editRight));
        else if (id==previousPage || id==nextPage) cycle(id==nextPage?1:-1);
        else if (id==selector && rows()>1) {
            menu=true;
            cursor=0;
            for (int i=0;i<int(screens.size());++i) if (screens[i].key==selected) cursor=i;
            if (all) cursor=int(screens.size());
            scroll=0; reveal();
        } else if (id==refresh) load();
        else if (id==normal || id==gaming) apply(settings.profiles[first+id-normal]);
        redraw();
    }
    void key(int k) {
        if (busy) return;
        hover=none;
        if (menu) {
            if (k==VK_ESCAPE || k==VK_TAB) { menu=false; focus=selector; }
            else if (k==VK_RETURN || k==VK_SPACE) activate(firstRow+cursor);
            else if (k==VK_DOWN || k==VK_UP) {
                cursor=(cursor+rows()+(k==VK_DOWN?1:-1))%rows(); reveal();
            }
        } else if (transaction.pending()) {
            if (k==VK_ESCAPE) activate(undo);
            else if (k==VK_TAB || k==VK_LEFT || k==VK_RIGHT) focus=focus==undo?keep:undo;
            else if (k==VK_RETURN || k==VK_SPACE) activate(focus==undo?undo:keep);
        } else if (k==VK_ESCAPE) {
            activate(page==Page::home?closeApp:back);
            return;
        } else if (k==VK_TAB) {
            auto ids=buttons();
            if (page==Page::editor) ids.insert(ids.begin(),{-1,-2,-3,-4,-5});
            int current=focus;
            for (int i=0;i<5;i++) if (edits[i] && GetFocus()==edits[i]) current=-i-1;
            auto it=std::find(ids.begin(),ids.end(),current);
            bool reverse=GetKeyState(VK_SHIFT)<0;
            int i=it==ids.end()?(reverse?int(ids.size())-1:0):
                (int(it-ids.begin())+(reverse?-1:1)+int(ids.size()))%int(ids.size());
            if (ids[i]<0) {
                auto e=edits[-1-ids[i]];
                SetFocus(e); SendMessageW(e,EM_SETSEL,0,-1); focus=none;
            } else { SetFocus(hwnd); focus=ids[i]; }
        } else if (page==Page::editor && k==VK_RETURN && GetFocus()!=hwnd) activate(save);
        else if (page==Page::editor && focus==slider && (k==VK_LEFT || k==VK_RIGHT))
            setSlider(number(4)+(k==VK_LEFT?-1:1));
        else if ((k==VK_RETURN || k==VK_SPACE) && focus) { activate(focus); return; }
        else if (page==Page::home) {
            if (k==VK_F5) load();
            else if (k==VK_LEFT || k==VK_RIGHT) focus=k==VK_LEFT?normal:gaming;
            else if (k==VK_NEXT || k==VK_PRIOR) cycle(k==VK_NEXT?1:-1);
            else if (k==VK_DOWN || k==VK_UP) activate(selector);
            else if (k=='N' && GetKeyState(VK_CONTROL)<0) activate(addProfile);
        }
        redraw();
    }
public:
    explicit Window(HWND h) : hwnd(h),backend(platform()),transaction(backend) {
        writable=loadSettings(settings);
        if (!writable) settings.check=settings.automatic=false;
        load();
        if (settings.check) beginCheck(settings.automatic);
        SetTimer(hwnd,4,6*60*60*1000,nullptr);
    }
    ~Window() {
        if (editFont) DeleteObject(editFont);
        DeleteObject(editBrush);
    }
    void arrange(const RECT* desired) {
        RECT old{};
        GetWindowRect(hwnd,&old);
        auto monitor=MonitorFromRect(desired?desired:&old,MONITOR_DEFAULTTONEAREST);
        MONITORINFO info{};
        info.cbSize=sizeof(info);
        GetMonitorInfoW(monitor,&info);
        auto r=info.rcWork;
        int w=r.right-r.left,h=r.bottom-r.top;
        scale=std::min({GetDpiForWindow(hwnd)/96.f,(w-8.f)/width,(h-8.f)/height});
        if (scale<=0) scale=1;
        int cx=int(std::round(width*scale)),cy=int(std::round(height*scale));
        int x=desired?desired->left:r.left+(w-cx)/2;
        int y=desired?desired->top:r.top+(h-cy)/2;
        SetWindowPos(hwnd,nullptr,std::clamp(x,int(r.left),int(r.right)-cx),
            std::clamp(y,int(r.top),int(r.bottom)-cy),cx,cy,SWP_NOZORDER|SWP_NOACTIVATE);
        layoutEdits();
        redraw();
    }
    LRESULT handle(UINT msg,WPARAM wp,LPARAM lp) {
        switch(msg) {
        case WM_PAINT: paint(); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_DPICHANGED: arrange(reinterpret_cast<const RECT*>(lp)); return 0;
        case WM_CTLCOLOREDIT:
            SetBkColor(reinterpret_cast<HDC>(wp),RGB(26,30,42));
            SetTextColor(reinterpret_cast<HDC>(wp),RGB(246,247,252));
            return reinterpret_cast<LRESULT>(editBrush);
        case WM_COMMAND:
            if (page==Page::editor) {
                if (HIWORD(wp)==EN_CHANGE) validation.clear();
                if (HIWORD(wp)==EN_SETFOCUS) focus=none;
                redraw();
            }
            return 0;
        case WM_SETCURSOR:
            if (reinterpret_cast<HWND>(wp)!=hwnd) break;
            SetCursor(LoadCursorW(nullptr,busy?IDC_WAIT:hover?IDC_HAND:IDC_ARROW)); return TRUE;
        case WM_MOUSEMOVE: {
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0};
            TrackMouseEvent(&track);
            if (pressed==slider) {
                setSlider(int(std::round((GET_X_LPARAM(lp)/scale-132)/0.93f))); return 0;
            }
            int h=hit(lp);
            if (hover!=h) {
                hover=h; focus=none;
                if (menu && h>=firstRow) cursor=h-firstRow;
                SetCursor(LoadCursorW(nullptr,busy?IDC_WAIT:h?IDC_HAND:IDC_ARROW));
                redraw();
            }
            return 0;
        }
        case WM_MOUSELEAVE: hover=none; redraw(); return 0;
        case WM_LBUTTONDOWN:
            if (busy) return 0;
            pressed=hit(lp);
            if (pressed==slider) setSlider(int(std::round((GET_X_LPARAM(lp)/scale-132)/0.93f)));
            if (!pressed && page==Page::editor) {
                for (int i=0;i<5;i++) if (fields[i].Contains(GET_X_LPARAM(lp)/scale,GET_Y_LPARAM(lp)/scale))
                    SetFocus(edits[i]);
            }
            if (!pressed && menu) { menu=false; redraw(); return 0; }
            if (!pressed && GET_Y_LPARAM(lp)<60*scale && !transaction.pending())
                return SendMessageW(hwnd,WM_NCLBUTTONDOWN,HTCAPTION,GetMessagePos());
            if (pressed) SetCapture(hwnd);
            redraw(); return 0;
        case WM_LBUTTONUP: {
            int id=pressed;
            pressed=none;
            if (GetCapture()==hwnd) ReleaseCapture();
            if (id && hit(lp)==id) activate(id);
            return 0;
        }
        case WM_CAPTURECHANGED: pressed=none; redraw(); return 0;
        case WM_MOUSEWHEEL:
            if (menu) {
                scroll=std::clamp(scroll+(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1),0,rows()-visible());
                cursor=std::clamp(cursor,scroll,scroll+visible()-1);
                hover=none; redraw();
            } else if (!busy && !transaction.pending() && page==Page::home && count()>2)
                cycle(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1);
            return 0;
        case WM_KEYDOWN:
            if (!(lp & (1L<<30)) || wp==VK_UP || wp==VK_DOWN) key(int(wp));
            return 0;
        case WM_KILLFOCUS: menu=false; focus=none; redraw(); return 0;
        case WM_DISPLAYCHANGE:
            if (!busy && !transaction.pending()) SetTimer(hwnd,2,600,nullptr);
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wp)!=WA_INACTIVE && !busy && !transaction.pending()) load();
            break;
        case WM_TIMER:
            if (wp==3) pollCheck();
            if (wp==4 && settings.check && !ready()) beginCheck(settings.automatic);
            if (wp==1 && transaction.pending() && !busy) {
                int remaining=seconds();
                if (!remaining) revert();
                else if (remaining!=lastSecond) {
                    lastSecond=remaining;
                    RECT footerRect{0,LONG(468*scale),LONG(width*scale),LONG(height*scale)};
                    InvalidateRect(hwnd,&footerRect,FALSE);
                }
            }
            if (wp==2) {
                KillTimer(hwnd,2);
                if (!busy && !transaction.pending()) load();
            }
            return 0;
        case WM_CLOSE:
            if (!busy) {
                if (transaction.pending()) revert();
                if (ready() && (settings.automatic || pendingInstall.restart))
                    pendingInstall.package=std::move(package);
                DestroyWindow(hwnd);
            }
            return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
};
LRESULT CALLBACK dispatch(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    auto window=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if (msg==WM_CREATE) {
        window=new Window(h);
        SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(window));
        window->arrange(nullptr);
        return 0;
    }
    if (msg==WM_NCDESTROY) {
        SetWindowLongPtrW(h,GWLP_USERDATA,0);
        delete window;
        window=nullptr;
    }
    return window?window->handle(msg,wp,lp):DefWindowProcW(h,msg,wp,lp);
}
} // namespace ekran

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    constexpr auto cls=L"EkranModu.Native.1";
    if (auto prev=FindWindowW(cls,nullptr)) {
        ShowWindow(prev,SW_RESTORE); SetForegroundWindow(prev); return 0;
    }
    ULONG_PTR token{};
    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 1;
    WNDCLASSW wc{};
    wc.hInstance=instance; wc.lpfnWndProc=ekran::dispatch;
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    wc.lpszClassName=cls; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if (!RegisterClassW(&wc)) return 1;
    auto hwnd=CreateWindowExW(WS_EX_APPWINDOW,cls,L"Ekran Modu",WS_POPUP|WS_CLIPCHILDREN|WS_SYSMENU|WS_MINIMIZEBOX,
        0,0,ekran::width,ekran::height,nullptr,nullptr,instance,nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd,SW_SHOWNORMAL);
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        if (msg.message==WM_KEYDOWN && IsChild(hwnd,msg.hwnd) &&
            (msg.wParam==VK_TAB || msg.wParam==VK_RETURN || msg.wParam==VK_ESCAPE)) {
            SendMessageW(hwnd,WM_KEYDOWN,msg.wParam,msg.lParam);
            continue;
        }
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    Gdiplus::GdiplusShutdown(token);
    auto& pending=ekran::pendingInstall;
    if (!pending.package.exe.empty()) {
        auto error=ekran::install(pending.package,pending.restart);
        if (!error.empty()) MessageBoxW(nullptr,error.c_str(),L"Ekran Modu",MB_ICONWARNING);
    }
    return int(msg.wParam);
}
