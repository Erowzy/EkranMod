#include "profiles.hpp"
#include "art.hpp"
#include <windowsx.h>


namespace ekran {
using namespace art;
Backend& platform();
constexpr int width = 656, height = 484, maxRows = 6;
constexpr unsigned white = 0xf6f7fc, light = 0xb5bccc, muted = 0x979fb4, edge = 0x303644;
constexpr unsigned accent = 0x7ee7de, lilac = 0xc3a5ff;
enum Control { none, selector, normal, gaming, refresh, minimize, closeApp, undo, keep, firstRow=100 };
const RectF controls[] = {{},{24,69,608,76},{24,165,296,233},{336,165,296,233},
    {496,13,38,36},{544,13,38,36},{592,13,40,36},{398,424,103,40},{511,424,121,40}};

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
        label(g,L"v1.1",{196,14,55,36},13,muted);
        for (int i=refresh;i<=closeApp;++i) {
            if (hover==i || focus==i)
                rounded(g,controls[i],8,rgb(i==closeApp?0xb53251:0x282e3d));
        }
        Pen pen(rgb(light),1.7f);
        g.DrawArc(&pen,507.5f,23.5f,15.f,15.f,-12.f,330.f);
        line(g,521,20.9f,521,26.5f,rgb(light),1.6f);
        line(g,521,26.5f,515.5f,26.5f,rgb(light),1.6f);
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
        bool play=id==gaming, hot=hover==id || focus==id, on=active(p);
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
        rounded(g,{14,14,51,24},7,rgb(0x080d20,190),rgb(0xffffff,45));
        label(g,play?L"4:3":L"16:9",{14,14,51,24},13,white,true,StringAlignmentCenter);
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
    void footer(Graphics& g) const {
        if (transaction.pending() && !busy) {
            label(g,L"Bu ayarlar korunsun mu?",{24,418,355,25},16,white,true);
            label(g,to_wstring(seconds())+L" saniye sonra geri alınacak.",{24,444,360,21},14,light);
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
        g.DrawEllipse(&pen,25.f,432.f,18.f,18.f);
        if (!message.empty() && !error && !busy && hover!=refresh) check(g,29.5f,441,rgb(c));
        else label(g,error?L"!":L"i",{25,431,18,19},13,c,true,StringAlignmentCenter);
        label(g,status,{55,405,579,72},14,error?c:light,false,StringAlignmentNear,true);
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
                title(g); monitor(g); card(g,normal,reset); card(g,gaming,game); footer(g);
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
        for (int id=selector;id<=keep;++id) {
            if (id==selector && rows()<2) continue;
            if (id!=closeApp && (transaction.pending()!=(id>=undo))) continue;
            if (controls[id].Contains(x,y)) return id;
        }
        return none;
    }
    void redraw() { InvalidateRect(hwnd,nullptr,FALSE); }
    void load() {
        screens=backend.scan();
        if (!findScreen(screens,selected))
            selected=screens.empty()?L"":screens.front().key;
        if (screens.size()<2) all=false;
        warning=screens.empty();
        message=warning?L"Etkin monitör bulunamadı. Ekran bağlantısını kontrol et.":L"";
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
        } else if (id==selector && rows()>1) {
            menu=true;
            cursor=0;
            for (int i=0;i<int(screens.size());++i) if (screens[i].key==selected) cursor=i;
            if (all) cursor=int(screens.size());
            scroll=0; reveal();
        } else if (id==refresh) load();
        else if (id==minimize) ShowWindow(hwnd,SW_MINIMIZE);
        else if (id==normal || id==gaming) apply(id==normal?reset:game);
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
        } else if (k==VK_F5) load();
        else if (k==VK_ESCAPE) { activate(closeApp); return; }
        else if (k==VK_TAB) {
            int begin=rows()>1?selector:normal;
            bool reverse=GetKeyState(VK_SHIFT)<0;
            if (reverse) focus=focus<=begin?closeApp:focus-1;
            else focus=focus<begin || focus>=closeApp?begin:focus+1;
        } else if (k==VK_LEFT || k==VK_RIGHT) focus=k==VK_LEFT?normal:gaming;
        else if (k==VK_DOWN || k==VK_UP) activate(selector);
        else if ((k==VK_RETURN || k==VK_SPACE) && focus) { activate(focus); return; }
        redraw();
    }
public:
    explicit Window(HWND h) : hwnd(h),backend(platform()),transaction(backend) { load(); }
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
        redraw();
    }
    LRESULT handle(UINT msg,WPARAM wp,LPARAM lp) {
        switch(msg) {
        case WM_PAINT: paint(); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_DPICHANGED: arrange(reinterpret_cast<const RECT*>(lp)); return 0;
        case WM_SETCURSOR:
            SetCursor(LoadCursorW(nullptr,busy?IDC_WAIT:hover?IDC_HAND:IDC_ARROW)); return TRUE;
        case WM_MOUSEMOVE: {
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0};
            TrackMouseEvent(&track);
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
            }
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
            if (wp==1 && transaction.pending() && !busy) {
                int remaining=seconds();
                if (!remaining) revert();
                else if (remaining!=lastSecond) {
                    lastSecond=remaining;
                    RECT footerRect{0,LONG(404*scale),LONG(width*scale),LONG(height*scale)};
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
    auto hwnd=CreateWindowExW(WS_EX_APPWINDOW,cls,L"Ekran Modu",WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX,
        0,0,ekran::width,ekran::height,nullptr,nullptr,instance,nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd,SW_SHOWNORMAL);
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    Gdiplus::GdiplusShutdown(token);
    return int(msg.wParam);
}
