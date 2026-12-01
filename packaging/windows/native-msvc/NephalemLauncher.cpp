// SPDX-License-Identifier: GPL-2.0-only
// Native GUI entry for the existing, validated development preparation pipeline.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <dwmapi.h>
#include <filesystem>
#include <string>
#include <stdexcept>
#include <vector>
#include <fstream>
#include <iterator>
#include <cwchar>
#include <initializer_list>
#include <set>
#include "NephalemAppIcon.h"
#include "NephalemControls.h"
#include "NephalemGameSettings.h"
#include "NephalemSliderVisual.h"
#include "NephalemPython.h"
#include <cwctype>
namespace fs = std::filesystem;
static fs::path exeDir, root, logPath;
static HWND folderEdit, play, status, modeBox, presetBox,
    controllerBox, visibilityBox, restoreBox, errorsBox, logModeBox, heading, subtitle, gameReadiness;
static std::array<HWND,Nephalem::count> bindingEdits{};
static constexpr int pageCount=7;
static constexpr int navBaseId=600, exitId=607, bannerResourceId=101;
static constexpr int clientWidth=1040, clientHeight=716, pageOffsetX=180, pageOffsetY=90;
static constexpr const wchar_t* pageNames[pageCount]={L"Home",L"Controls",L"Settings",L"Graphics",L"Performance",L"Overlay",L"Gameplay Mods"};
static std::array<HWND,pageCount> navigation{};
static int currentPage=0;
static HBITMAP bannerBitmap=nullptr;
static std::vector<HWND> pages[pageCount];
static std::vector<HWND> gameEdits, gameValueLabels;
static std::set<std::string> gameDefaultsStaged;
static NephalemGame::Values gameLoaded;
static constexpr int applyGameId=500, reloadGameId=501, resetGameId=502, resetAllGameId=503;
static void loadGameSettings();
static void refreshGameSettings();
static void saveGameSettings();
static bool gameSettingsChanged();
static int capture=-1;
static HWND mainWindow;
static HANDLE child=nullptr, job=nullptr, gameProcess=nullptr;
static bool gameSeen=false, gameFailed=false, changedVisibility=false;
static DWORD childCode=0;
static Nephalem::Settings settings=Nephalem::defaults();
static fs::path configPath;
static constexpr UINT_PTR pollId=1, saveTimerId=2, gameRefreshId=3;
static constexpr int playId=101, logId=102, browseId=103, presetId=104, resetId=105,
    openLocalId=106, captureId=200;
static bool updatingControls=true, dirty=false;
// Reaper of Souls-inspired palette; preserve contrast for dense settings pages.
static constexpr COLORREF bg=RGB(13,19,20), panel=RGB(23,33,33), field=RGB(29,39,39),
    line=RGB(96,91,75), ink=RGB(232,227,211), muted=RGB(165,174,169),
    gold=RGB(202,181,141), accent=RGB(21,76,66), spectral=RGB(117,231,197),
    outer=RGB(7,12,13), edge=RGB(56,70,65);
static HBRUSH bgBrush, fieldBrush;
static HFONT uiFont, titleFont, subtitleFont;
static void paintRect(HDC dc, const RECT& r, COLORREF color) {
    SetDCBrushColor(dc,color); FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
static void outline(HDC dc, const RECT& r, COLORREF color) {
    SetDCBrushColor(dc,color); FrameRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
static std::wstring windowText(HWND h) {
    std::wstring value((size_t)GetWindowTextLengthW(h)+1,L'\0');
    value.resize(GetWindowTextW(h,value.data(),(int)value.size())); return value;
}

// Correct Windows argv quoting, including a trailing backslash in a directory.
static std::wstring quote(const std::wstring& s) {
    std::wstring r=L"\""; size_t slashes=0;
    for (wchar_t c:s) {
        if(c==L'\\') { ++slashes; continue; }
        r.append(c==L'\"' ? slashes*2+1 : slashes,L'\\');
        r+=c; slashes=0;
    }
    r.append(slashes*2,L'\\'); return r+L'\"';
}
static bool support(const fs::path& p) {
    return fs::is_regular_file(p/L"run.py") &&
           fs::is_regular_file(p/L"packaging/windows/native-msvc/Launch-NativeGame.py");
}
static fs::path python() {
    auto bundled=exeDir/L"python/python.exe";
    if(fs::is_regular_file(bundled)) return bundled;
    // Distributed builds must not depend on the developer's absolute Python path or PATH.
    if(root==exeDir || root==exeDir/L"Support") return {};
    fs::path configured=NEPHALEM_BUILD_PYTHON;
    if(fs::is_regular_file(configured)) return configured;
    // Search the explicit PATH, not the current working directory.
    DWORD n=GetEnvironmentVariableW(L"PATH",nullptr,0);
    if(!n) return {};
    std::vector<wchar_t> path(n), found(32768);
    if(!GetEnvironmentVariableW(L"PATH",path.data(),n)) return {};
    DWORD length=SearchPathW(path.data(),L"python.exe",nullptr,(DWORD)found.size(),found.data(),nullptr);
    if(length && length<found.size()) {
        fs::path result=found.data();
        if(result.wstring().find(L"WindowsApps")==std::wstring::npos) return result;
    }
    return {};
}
static bool gameFilesPresent(const fs::path& p) {
    std::error_code ec;
    if(fs::is_regular_file(p/L"eboot.bin",ec)) return true;
    if(!fs::is_directory(p,ec)) return false;
    for(fs::directory_iterator it(p,ec), end; !ec && it!=end; it.increment(ec)) {
        auto ext=it->path().extension().wstring();
        for(auto& c:ext) c=static_cast<wchar_t>(std::towlower(c));
        std::error_code fileError;
        if(ext==L".pkg" && it->is_regular_file(fileError)) return true;
    }
    return false;
}
static bool cachedImportPresent(const fs::path& imports) {
    std::error_code ec;
    for(fs::directory_iterator it(imports,ec), end; !ec && it!=end; it.increment(ec)) {
        std::error_code check;
        if(fs::is_regular_file(it->path()/L"complete.json",check) &&
           gameFilesPresent(it->path()/L"CUSA00242")) return true;
    }
    return false;
}
static void refreshReadiness() {
    if(!gameReadiness || job) return;
    const auto selected=windowText(folderEdit);
    fs::path found;
    if(!selected.empty()) {
        auto p=fs::path(selected);
        if(p.is_relative()) p=exeDir/p;
        if(gameFilesPresent(p)) found=p;
    } else {
        for(const auto& p: {exeDir/L"Game/CUSA00242",exeDir/L"Game",exeDir/L"CUSA00242",exeDir}) {
            if(gameFilesPresent(p)) { found=p; break; }
        }
        if(found.empty() && cachedImportPresent(exeDir/L"Game/Imports")) {
            SetWindowTextW(gameReadiness,L"Local import detected. Play checks completion, game version and executable.");
            return;
        }
        if(found.empty() && (cachedImportPresent(root/L"out/native-pkg/imports") ||
                             cachedImportPresent(exeDir/L"out/native-pkg/imports"))) {
            SetWindowTextW(gameReadiness,L"Legacy import detected. Play validates and migrates it locally.");
            return;
        }
        if(found.empty() && root!=exeDir && root!=exeDir/L"Support") {
            for(const auto& p: {root/L"CUSA00242",root.parent_path()/L"CUSA00242"})
                if(gameFilesPresent(p)) { found=p; break; }
        }
    }
    if(found.empty()) SetWindowTextW(gameReadiness,L"Game not detected. Drop CUSA00242 beside Launcher.exe (or in Game). Select Play to validate.");
    else SetWindowTextW(gameReadiness,L"Game files detected. Play verifies the title, update, executable and local cache.");
}
static std::wstring wide(const std::string& s) { return {s.begin(),s.end()}; }
static std::string ascii(HWND w) {
    std::wstring value((size_t)GetWindowTextLengthW(w)+1,L'\0');
    int n=GetWindowTextW(w,value.data(),(int)value.size()); value.resize(n);
    std::string result; for(wchar_t c:value) {
        if(c>127) throw std::runtime_error("Use supported ASCII input.");
        result+=static_cast<char>(c);
    } return result;
}
static bool checked(HWND w) { return SendMessageW(w,BM_GETCHECK,0,0)==BST_CHECKED; }
static int selected(HWND w) { return (int)SendMessageW(w,CB_GETCURSEL,0,0); }
static void check(HWND w,bool on) { SendMessageW(w,BM_SETCHECK,on?BST_CHECKED:BST_UNCHECKED,0); }
static void select(HWND w,int index) { SendMessageW(w,CB_SETCURSEL,index,0); }
static void setControls(const Nephalem::Settings& s) {
    const bool previous=updatingControls; updatingControls=true;
    select(modeBox,s.mode==3?1:0); check(controllerBox,s.controller);
    for(size_t i=0;i<Nephalem::count;++i) SetWindowTextW(bindingEdits[i],wide(s.map[i]).c_str());
    select(visibilityBox,s.visibility); check(restoreBox,s.restore); check(errorsBox,s.errors); check(logModeBox,s.logMode);
    updatingControls=previous;
}
static Nephalem::Settings readControls() {
    auto s=settings;
    s.mode=selected(modeBox)==1?3:1; s.controller=checked(controllerBox);
    s.visibility=selected(visibilityBox); s.restore=checked(restoreBox); s.errors=checked(errorsBox); s.logMode=checked(logModeBox);
    for(size_t i=0;i<Nephalem::count;++i) s.map[i]=ascii(bindingEdits[i]);
    Nephalem::keymap(s); return s;
}
static void saveSettings() {
    auto next=readControls(); auto data=Nephalem::serialize(next);
    fs::create_directories(configPath.parent_path());
    auto temp=configPath; temp+=L".tmp";
    { std::ofstream out(temp,std::ios::binary|std::ios::trunc); out<<data; out.close();
      if(!out) throw std::runtime_error("Cannot write Controls.ini."); }
    if(!MoveFileExW(temp.c_str(),configPath.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot replace Controls.ini.");
    settings=next; dirty=false;
}
static void queueSave() {
    if(updatingControls || job) return;
    dirty=true;
    SetTimer(mainWindow,saveTimerId,650,nullptr);
}
// Save only a complete, validated configuration. Invalid edits stay in the UI;
// the last valid INI remains on disk until the conflict is resolved.
static bool flushSettings() {
    KillTimer(mainWindow,saveTimerId);
    if(!dirty || job) return true;
    try {
        saveSettings(); SetWindowTextW(status,L"Settings saved automatically."); return true;
    } catch(const std::exception& e) {
        SetWindowTextW(status,(L"Not saved: "+wide(e.what())).c_str()); return false;
    }
}
static void setPage(int page) {
    if(page<0 || page>=pageCount) return;
    capture=-1;
    if(!updatingControls) {
        flushSettings();
        if(!job) {
            try { refreshGameSettings(); }
            catch(const std::exception& e) { SetWindowTextW(status,(L"INI refresh failed: "+wide(e.what())).c_str()); }
        }
    }
    currentPage=page;
    for(int i=0;i<pageCount;++i) {
        for(HWND h:pages[i]) ShowWindow(h,i==page?SW_SHOW:SW_HIDE);
        InvalidateRect(navigation[i],nullptr,FALSE);
    }
    InvalidateRect(mainWindow,nullptr,TRUE);
}
static void busy(bool active) {
    for(auto& page:pages) for(HWND h:page) EnableWindow(h,!active);
    // Global Play must remain disabled during preparation/gameplay, regardless of page.
    EnableWindow(play,!active);
    // Log remains accessible while the game is preparing or running.
    EnableWindow(GetDlgItem(mainWindow,logId),TRUE);
}
static void start(HWND wnd) {
    if(job) return;
    try {
        KillTimer(wnd,saveTimerId);
        saveSettings();
        saveGameSettings();
        auto py=python();
        if(py.empty()) throw std::runtime_error("Missing local python/python.exe. Use a complete portable NEPHALEM distribution (developer builds may use installed Python).");
        auto runtime=exeDir/L"NephalemRuntime.exe";
        if(!fs::is_regular_file(runtime)) throw std::runtime_error("Build the complete Release solution, then open x64/Release/Launcher.exe.");
        {
            std::ifstream binary(runtime,std::ios::binary);
            if(!binary) throw std::runtime_error("Cannot read NephalemRuntime.exe.");
            const std::string bytes((std::istreambuf_iterator<char>(binary)),std::istreambuf_iterator<char>());
            if(bytes.find(NEPHALEM_RUNTIME_BUILD_MARKER)==std::string::npos)
                throw std::runtime_error("Outdated NephalemRuntime.exe. Regenerate Nephalem.sln and build Release x64.");
        }
        std::vector<wchar_t> text((size_t)GetWindowTextLengthW(folderEdit)+1);
        GetWindowTextW(folderEdit,text.data(),(int)text.size());
        std::wstring cmd=quote(py.wstring())+L" -X utf8 -u "+quote((root/L"packaging/windows/native-msvc/Launch-NativeGame.py").wstring())+
            L" --noninteractive --probe "+quote(runtime.wstring());
        cmd+=L" --key-map "+quote(wide(Nephalem::keymap(settings)));
        if(!settings.controller) cmd+=L" --disable-controller";
        if(settings.mode==3) cmd+=L" --controller-only";
        if(settings.logMode) {
            cmd+=L" --log-mode";
            fs::create_directories(logPath.parent_path());
        }
        {
            // EnumDisplaySettings returns physical pixels, independent of DPI virtualization.
            // A null device name selects the primary desktop, also used by the runtime.
            DEVMODEW desktop{}; desktop.dmSize=static_cast<WORD>(sizeof(desktop));
            if(EnumDisplaySettingsW(nullptr,ENUM_CURRENT_SETTINGS,&desktop) && desktop.dmPelsWidth && desktop.dmPelsHeight)
                cmd+=L" --display-size "+std::to_wstring(desktop.dmPelsWidth)+L"x"+std::to_wstring(desktop.dmPelsHeight);
        }
        if(text[0]) { auto selected=fs::path(text.data()); if(selected.is_relative()) selected=exeDir/selected; cmd+=L" "+quote(selected.wstring()); }
        HANDLE launchJob=CreateJobObjectW(nullptr,nullptr);
        if(!launchJob) throw std::runtime_error("Cannot create game process monitor.");
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        HANDLE log=CreateFileW(settings.logMode?logPath.c_str():L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,
                               settings.logMode?CREATE_ALWAYS:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(log==INVALID_HANDLE_VALUE) { CloseHandle(launchJob); throw std::runtime_error(settings.logMode?"Cannot create Nephalem-launch.log.":"Cannot open NUL output."); }
        HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(input==INVALID_HANDLE_VALUE) { CloseHandle(log); CloseHandle(launchJob); throw std::runtime_error("Cannot open NUL input."); }
        STARTUPINFOW si{}; si.cb=sizeof(si); si.dwFlags=STARTF_USESTDHANDLES;
        si.hStdInput=input; si.hStdOutput=log; si.hStdError=log;
        PROCESS_INFORMATION pi{};
        BOOL ok=CreateProcessW(py.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,nullptr,exeDir.c_str(),&si,&pi);
        CloseHandle(log); CloseHandle(input);
        if(!ok) { CloseHandle(launchJob); throw std::runtime_error("Failed to start Python preparation process."); }
        if(!AssignProcessToJobObject(launchJob,pi.hProcess) || ResumeThread(pi.hThread)==(DWORD)-1) {
            TerminateProcess(pi.hProcess,1); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseHandle(launchJob);
            throw std::runtime_error("Cannot monitor the game process group.");
        }
        CloseHandle(pi.hThread); child=pi.hProcess; job=launchJob;
        gameSeen=gameFailed=changedVisibility=false; childCode=0; capture=-1;
        busy(true); setPage(0);
        SetWindowTextW(status,settings.visibility==0?L"Preparing game. Launcher will hide when the game window opens.":
            settings.visibility==1?L"Preparing game. Launcher will minimize when the game window opens.":L"Preparing game. Launcher will remain visible.");
        SetTimer(wnd,pollId,500,nullptr);
    } catch(const std::exception& e) { MessageBoxA(wnd,e.what(),"NEPHALEM",MB_OK|MB_ICONERROR); }
}
static void drawText(HDC dc, const std::wstring& text, RECT r, COLORREF color, UINT flags, HFONT font=nullptr) {
    auto old=SelectObject(dc,font?font:uiFont);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
    DrawTextW(dc,text.c_str(),-1,&r,flags|DT_NOPREFIX); SelectObject(dc,old);
}
// Draw only decoration here. Actual controls remain native child windows.
static void drawChrome(HDC dc, const RECT& client) {
    paintRect(dc,client,outer);
    RECT header{20,8,1020,146};
    paintRect(dc,header,bg);
    if(bannerBitmap) {
        HDC mem=CreateCompatibleDC(dc);
        if(mem) {
            HGDIOBJ old=SelectObject(mem,bannerBitmap);
            if(old && old!=HGDI_ERROR) {
                BitBlt(dc,header.left,header.top,1000,138,mem,0,0,SRCCOPY);
                SelectObject(mem,old);
            }
            DeleteDC(mem);
        }
    } else {
        drawText(dc,L"NEPHALEM",header,gold,DT_CENTER|DT_VCENTER|DT_SINGLELINE,titleFont);
    }
    outline(dc,header,gold);
    const RECT sidebar{12,154,190,650}, content{194,154,1028,650}, footer{12,656,1028,708};
    for(const RECT& r:{sidebar,content,footer}) {
        paintRect(dc,r,bg); outline(dc,r,line);
        RECT inner=r; InflateRect(&inner,-3,-3); outline(dc,inner,edge);
    }
    RECT rule{25,641,177,643}; paintRect(dc,rule,gold);
}
// Draw the whole native trackbar in one pass. Separate NM_CUSTOMDRAW item
// callbacks can be clipped to stale native thumb/channel invalidation rectangles.
static void drawSlider(HWND h,HDC dc,const RECT& client) {
    paintRect(dc,client,bg);
    RECT channel{},thumb{};
    SendMessageW(h,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));
    SendMessageW(h,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));
    const auto rect=[](const RECT& r) { return NephalemSlider::Rect{
        static_cast<int>(r.left),static_cast<int>(r.top),static_cast<int>(r.right),static_cast<int>(r.bottom)}; };
    const auto g=NephalemSlider::geometry(client.right,client.bottom,rect(channel),rect(thumb),
        static_cast<int>(SendMessageW(h,TBM_GETPOS,0,0)),
        static_cast<int>(SendMessageW(h,TBM_GETRANGEMIN,0,0)),
        static_cast<int>(SendMessageW(h,TBM_GETRANGEMAX,0,0)));
    if(!g.valid) return;
    const bool enabled=IsWindowEnabled(h)!=FALSE;
    const RECT track{g.track.left,g.track.top,g.track.right,g.track.bottom};
    paintRect(dc,track,field); outline(dc,track,line);
    RECT fill{track.left+1,track.top+1,g.fillRight,track.bottom-1};
    if(fill.right>fill.left && fill.bottom>fill.top) {
        paintRect(dc,fill,enabled?accent:edge);
        if(enabled) { RECT glow=fill; glow.bottom=glow.top+1; paintRect(dc,glow,spectral); }
    }
    POINT diamond[]={{g.x,g.y-g.ry},{g.x+g.rx,g.y},{g.x,g.y+g.ry},{g.x-g.rx,g.y}};
    SetDCBrushColor(dc,enabled?accent:field); SetDCPenColor(dc,enabled?spectral:line);
    auto brush=SelectObject(dc,GetStockObject(DC_BRUSH)); auto pen=SelectObject(dc,GetStockObject(DC_PEN));
    Polygon(dc,diamond,4); SelectObject(dc,pen); SelectObject(dc,brush);
    if(GetFocus()==h) { RECT focus=client; InflateRect(&focus,-1,-1); DrawFocusRect(dc,&focus); }
}
static LRESULT CALLBACK sliderPaint(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR) {
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_PAINT) {
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(h,&ps); RECT client{}; GetClientRect(h,&client);
        if(dc && client.right>0 && client.bottom>0) {
            HDC mem=CreateCompatibleDC(dc);
            HBITMAP bitmap=mem?CreateCompatibleBitmap(dc,client.right,client.bottom):nullptr;
            HGDIOBJ old=bitmap?SelectObject(mem,bitmap):nullptr;
            if(old && old!=HGDI_ERROR) {
                drawSlider(h,mem,client);
                BitBlt(dc,0,0,client.right,client.bottom,mem,0,0,SRCCOPY);
                SelectObject(mem,old);
            } else drawSlider(h,dc,client);
            if(bitmap) DeleteObject(bitmap);
            if(mem) DeleteDC(mem);
        }
        EndPaint(h,&ps); return 0;
    }
    if(msg==WM_PRINTCLIENT) {
        RECT client{}; GetClientRect(h,&client); drawSlider(h,reinterpret_cast<HDC>(wp),client); return 0;
    }
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(h,sliderPaint,1); return DefSubclassProc(h,msg,wp,lp); }
    // Keep native input, range, focus, accessibility and mouse capture behaviour.
    const LRESULT result=DefSubclassProc(h,msg,wp,lp);
    switch(msg) {
    case TBM_SETPOS: case TBM_SETRANGE: case TBM_SETRANGEMIN: case TBM_SETRANGEMAX:
    case WM_SIZE: case WM_SHOWWINDOW: case WM_ENABLE: case WM_SETFOCUS: case WM_KILLFOCUS:
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_CAPTURECHANGED:
    case WM_KEYDOWN: case WM_KEYUP: case WM_MOUSEWHEEL: case WM_THEMECHANGED:
        InvalidateRect(h,nullptr,FALSE); break;
    case WM_MOUSEMOVE:
        if(GetCapture()==h) InvalidateRect(h,nullptr,FALSE);
        break;
    }
    return result;
}
static LRESULT CALLBACK checkPaint(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR) {
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_PAINT) {
        PAINTSTRUCT ps; HDC dc=BeginPaint(h,&ps); RECT r; GetClientRect(h,&r); paintRect(dc,r,bg);
        RECT mark{1,(r.bottom-16)/2,17,(r.bottom+16)/2};
        const bool enabled=IsWindowEnabled(h)!=FALSE;
        paintRect(dc,mark,checked(h)&&enabled?accent:field); outline(dc,mark,checked(h)&&enabled?spectral:line);
        if(checked(h)) drawText(dc,L"\u2713",mark,enabled?spectral:muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RECT label=r; label.left=25;
        drawText(dc,windowText(h),label,IsWindowEnabled(h)?ink:muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        if(GetFocus()==h) { InflateRect(&label,-1,-2); DrawFocusRect(dc,&label); }
        EndPaint(h,&ps); return 0;
    }
    const LRESULT result=DefSubclassProc(h,msg,wp,lp);
    if(msg==BM_SETCHECK || msg==WM_SETFOCUS || msg==WM_KILLFOCUS || msg==WM_ENABLE || msg==WM_LBUTTONUP || msg==WM_KEYUP)
        InvalidateRect(h,nullptr,FALSE);
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,checkPaint,1);
    return result;
}
static void drawItem(const DRAWITEMSTRUCT& d) {
    if(d.CtlType==ODT_BUTTON) {
        const bool primary=d.CtlID==playId, disabled=(d.itemState&ODS_DISABLED)!=0;
        const bool nav=d.CtlID>=navBaseId && d.CtlID<navBaseId+pageCount;
        const bool active=nav && static_cast<int>(d.CtlID)-navBaseId==currentPage;
        const bool lit=(primary || active) && !disabled;
        COLORREF fill=disabled?panel:lit?accent:field;
        if(d.itemState&ODS_SELECTED) fill=lit?RGB(30,98,82):panel;
        paintRect(d.hDC,d.rcItem,fill); outline(d.hDC,d.rcItem,lit?spectral:line);
        RECT inset=d.rcItem; InflateRect(&inset,-3,-3); outline(d.hDC,inset,lit?gold:edge);
        if(lit) { RECT gleam{inset.left+4,inset.top,inset.right-4,inset.top+1}; paintRect(d.hDC,gleam,spectral); }
        drawText(d.hDC,windowText(d.hwndItem),d.rcItem,disabled?muted:lit?ink:gold,DT_CENTER|DT_VCENTER|DT_SINGLELINE,primary||nav?subtitleFont:uiFont);
        if(d.itemState&ODS_FOCUS) { RECT r=d.rcItem; InflateRect(&r,-4,-4); DrawFocusRect(d.hDC,&r); }
    } else if(d.CtlType==ODT_COMBOBOX) {
        const bool active=(d.itemState&ODS_SELECTED)!=0;
        paintRect(d.hDC,d.rcItem,active?accent:field);
        if(d.itemID!=(UINT)-1) {
            const LRESULT len=SendMessageW(d.hwndItem,CB_GETLBTEXTLEN,d.itemID,0);
            if(len!=CB_ERR) {
                std::wstring label((size_t)len+1,L'\0'); SendMessageW(d.hwndItem,CB_GETLBTEXT,d.itemID,(LPARAM)label.data());
                RECT r=d.rcItem; r.left+=5; drawText(d.hDC,label,r,(d.itemState&ODS_DISABLED)?muted:ink,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            }
        }
        if(d.itemState&ODS_FOCUS) { RECT r=d.rcItem; DrawFocusRect(d.hDC,&r); }
    }
}
static void browse(HWND wnd) {
    IFileOpenDialog* dialog=nullptr;
    if(FAILED(CoCreateInstance(__uuidof(FileOpenDialog),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog)))) {
        MessageBoxW(wnd,L"Folder picker unavailable. Enter the folder path manually.",L"NEPHALEM",MB_OK|MB_ICONWARNING); return;
    }
    DWORD options=0;
    if(SUCCEEDED(dialog->GetOptions(&options)) && SUCCEEDED(dialog->SetOptions(options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR))) {
        dialog->SetTitle(L"Select Diablo III game folder");
        if(SUCCEEDED(dialog->Show(wnd))) {
            IShellItem* item=nullptr;
            if(SUCCEEDED(dialog->GetResult(&item))) {
                PWSTR path=nullptr;
                if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))) { SetWindowTextW(folderEdit,path); CoTaskMemFree(path); }
                item->Release();
            }
        }
    }
    dialog->Release();
}
static HWND control(HWND wnd,LPCWSTR type,LPCWSTR text,DWORD style,int x,int y,int w,int h,int id=0) {
    const bool button=wcscmp(type,L"BUTTON")==0, checkbox=button && (style&BS_TYPEMASK)==BS_AUTOCHECKBOX;
    if(button && !checkbox) style=(style&~BS_TYPEMASK)|BS_OWNERDRAW;
    HWND c=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,wnd,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    SendMessageW(c,WM_SETFONT,(WPARAM)uiFont,TRUE);
    if(checkbox) SetWindowSubclass(c,checkPaint,1,0);
    return c;
}
static HWND add(int page,HWND wnd,LPCWSTR type,LPCWSTR text,DWORD style,int x,int y,int w,int h,int id=0) {
    HWND c=control(wnd,type,text,style,x+pageOffsetX,y+pageOffsetY,w,h,id); pages[page].push_back(c); return c;
}
static HWND combo(int page,HWND wnd,int x,int y,int w,std::initializer_list<LPCWSTR> values) {
    auto c=add(page,wnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,x,y,w,220);
    for(auto value:values) SendMessageW(c,CB_ADDSTRING,0,(LPARAM)value); return c;
}
// The native preparation pipeline deliberately discards inherited SANCTUARY_* variables.
// Match run.py's root path and its legacy gow3.ini migration rather than creating a second store.
static fs::path gameSettingsPath() {
    auto current=exeDir/L"sanctuary.ini", legacy=exeDir/L"gow3.ini";
    return !fs::exists(current) && fs::is_regular_file(legacy)?legacy:current;
}
static std::string readGameFile(const fs::path& path) {
    if(!fs::exists(path)) return {};
    std::ifstream in(path,std::ios::binary);
    if(!in) throw std::runtime_error("Cannot read sanctuary.ini.");
    std::string bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    if(in.bad()) throw std::runtime_error("Cannot read sanctuary.ini completely.");
    return bytes;
}
static void setGameOption(size_t i,const std::string& value) {
    const auto& opt=NephalemGame::options[i];
    if(opt.choices.empty()) {
        int n=0; if(!NephalemGame::number(value,n)) throw std::runtime_error("Invalid slider value.");
        SendMessageW(gameEdits[i],TBM_SETPOS,TRUE,n);
        SetWindowTextW(gameValueLabels[i],NephalemSlider::valueLabel(opt.key,
            static_cast<int>(SendMessageW(gameEdits[i],TBM_GETPOS,0,0))).c_str());
        InvalidateRect(gameEdits[i],nullptr,FALSE);
    } else if(opt.choices==NephalemGame::toggle) {
        SendMessageW(gameEdits[i],BM_SETCHECK,value=="1"?BST_CHECKED:BST_UNCHECKED,0);
    }
    else {
        auto it=std::find_if(opt.choices.begin(),opt.choices.end(),[&](const auto& c){return c.first==value;});
        select(gameEdits[i],it==opt.choices.end()?0:static_cast<int>(it-opt.choices.begin()));
    }
}
static std::string getGameOption(size_t i) {
    const auto& opt=NephalemGame::options[i];
    if(opt.choices.empty()) return std::to_string(SendMessageW(gameEdits[i],TBM_GETPOS,0,0));
    if(opt.choices==NephalemGame::toggle) return checked(gameEdits[i])?"1":"0";
    const int index=selected(gameEdits[i]);
    if(index<0 || static_cast<size_t>(index)>=opt.choices.size()) throw std::runtime_error("Invalid game setting selection.");
    return opt.choices[static_cast<size_t>(index)].first;
}
static void loadGameSettings() {
    auto values=NephalemGame::parse(readGameFile(gameSettingsPath()));
    gameLoaded.clear(); gameDefaultsStaged.clear();
    for(size_t i=0;i<NephalemGame::options.size();++i) {
        const auto& opt=NephalemGame::options[i];
        auto value=NephalemGame::displayValue(opt,values);
        setGameOption(i,value); gameLoaded[opt.key]=value;
    }
}
// Only refresh untouched controls. A staged edit retains its original baseline so
// Apply can detect an external edit to the same key rather than silently overwriting it.
static void refreshGameSettings() {
    if(job || gameLoaded.empty()) return;
    const auto values=NephalemGame::parse(readGameFile(gameSettingsPath()));
    for(size_t i=0;i<NephalemGame::options.size();++i) {
        const auto& opt=NephalemGame::options[i];
        if(gameDefaultsStaged.count(opt.key) || getGameOption(i)!=gameLoaded.at(opt.key)) continue;
        const auto value=NephalemGame::displayValue(opt,values);
        if(value!=gameLoaded.at(opt.key)) {
            setGameOption(i,value); gameLoaded[opt.key]=value;
        }
    }
}
static bool gameSettingsChanged() {
    if(!gameDefaultsStaged.empty()) return true;
    try {
        for(size_t i=0;i<NephalemGame::options.size();++i)
            if(getGameOption(i)!=gameLoaded.at(NephalemGame::options[i].key)) return true;
        return false;
    } catch(const std::exception&) { return true; }
}
static void saveGameSettings() {
    if(job) throw std::runtime_error("Close the game before changing its settings.");
    NephalemGame::Values changes;
    for(size_t i=0;i<NephalemGame::options.size();++i) {
        const auto& opt=NephalemGame::options[i];
        auto value=getGameOption(i);
        if(value!=gameLoaded.at(opt.key) || gameDefaultsStaged.count(opt.key)) changes[opt.key]=NephalemGame::storageValue(opt,value);
    }
    const auto path=gameSettingsPath();
    const auto original=readGameFile(path);
    const auto latest=NephalemGame::parse(original);
    for(const auto& opt:NephalemGame::options) {
        if(changes.count(opt.key) && NephalemGame::displayValue(opt,latest)!=gameLoaded.at(opt.key))
            throw std::runtime_error("Settings changed externally. Reload before editing them again.");
    }
    // HUD defaults shown by the launcher must be explicit even when the INI did
    // not contain those keys. Use latest disk values for controls without edits.
    for(const auto& opt:NephalemGame::options) {
        if(opt.page!=5 || changes.count(opt.key)) continue;
        const auto found=latest.find(opt.key);
        if(found==latest.end() || !NephalemGame::valid(opt,found->second))
            changes[opt.key]=NephalemGame::storageValue(opt,NephalemGame::displayValue(opt,latest));
    }
    if(changes.empty()) { loadGameSettings(); return; }
    // Never overwrite a startup setting that pending recovery may restore.
    if(latest.count("restart_unconfirmed") && latest.at("restart_unconfirmed")=="1" &&
       changes.count("async_shaders"))
        throw std::runtime_error("A graphics recovery is pending. Reload settings, then launch the game before changing shader compilation.");
    auto fresh=path; fresh+=L".nephalem.tmp";
    { std::ofstream out(fresh,std::ios::binary|std::ios::trunc);
      out<<NephalemGame::merge(original,changes); out.close();
      if(!out) throw std::runtime_error("Cannot write game settings."); }
    if(!MoveFileExW(fresh.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot replace game settings.");
    const auto saved=NephalemGame::parse(readGameFile(path));
    for(const auto& [key,value]:changes) {
        auto actual=saved.find(key);
        if(actual==saved.end() || actual->second!=value)
            throw std::runtime_error("Game settings write verification failed; reload sanctuary.ini.");
    }
    loadGameSettings();
}
static void createGamePages(HWND wnd) {
    const wchar_t* descriptions[]={L"Automatic resolution and aspect. Colour: 100% is neutral (SDR). GTAO may cause visual artefacts.",
        L"Game and performance settings. Apply saves changes; Play applies them on next launch.",
        L"Configure the in-game performance HUD; the F8 control legend is independent.",
        L"Optional offline mods for CUSA00242 update 1.47. All are off by default; God Mode, resources, Kadala and multipliers are experimental."};
    int rows[pageCount]{};
    for(int page=3;page<pageCount;++page) {
        add(page,wnd,L"STATIC",descriptions[page-3],0,20,66,820,24);
        add(page,wnd,L"BUTTON",L"Apply settings",WS_TABSTOP,20,page==6?480:472,155,32,applyGameId);
        add(page,wnd,L"BUTTON",L"Revert unsaved",WS_TABSTOP,185,page==6?480:472,155,32,reloadGameId);
        add(page,wnd,L"BUTTON",L"Reset tab defaults",WS_TABSTOP,350,page==6?480:472,155,32,resetGameId);
        add(page,wnd,L"BUTTON",L"Reset all defaults",WS_TABSTOP,515,page==6?480:472,175,32,resetAllGameId);
        add(page,wnd,L"STATIC",L"Reset stages defaults; Apply saves. Play also saves staged changes.",0,20,page==6?518:442,820,23);
    }
    add(6,wnd,L"STATIC",L"Pickup excludes your own drops; Cube recipes consume inputs; set weight covers pool A only. Back up saves: earned progress may persist after disabling.",0,20,438,820,40);
    for(const auto& opt:NephalemGame::options) {
        const int row=rows[opt.page]++, y=97+row*(opt.page==6?24:28);
        add(opt.page,wnd,L"STATIC",opt.label,0,20,y+3,410,23);
        HWND edit=nullptr;
        HWND valueLabel=nullptr;
        if(opt.choices==NephalemGame::toggle) {
            edit=add(opt.page,wnd,L"BUTTON",L"Enabled",BS_AUTOCHECKBOX|WS_TABSTOP,435,y,395,24);
        } else if(!opt.choices.empty()) {
            edit=add(opt.page,wnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,435,y,395,220);
            for(const auto& c:opt.choices) SendMessageW(edit,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(c.second.c_str()));
        } else {
            edit=add(opt.page,wnd,TRACKBAR_CLASSW,L"",TBS_HORZ|TBS_NOTICKS|WS_TABSTOP,435,y,275,26);
            if(!edit || !SetWindowSubclass(edit,sliderPaint,1,0))
                throw std::runtime_error("Cannot initialize native slider painting.");
            SendMessageW(edit,TBM_SETRANGEMIN,FALSE,opt.lo);
            SendMessageW(edit,TBM_SETRANGEMAX,TRUE,opt.hi);
            SendMessageW(edit,TBM_SETLINESIZE,0,1);
            SendMessageW(edit,TBM_SETPAGESIZE,0,10);
            valueLabel=add(opt.page,wnd,L"STATIC",L"",SS_RIGHT,715,y+3,115,23);
        }
        if(!edit || (opt.choices.empty() && !valueLabel)) throw std::runtime_error("Cannot create game setting control.");
        gameValueLabels.push_back(valueLabel);
        gameEdits.push_back(edit);
    }
    loadGameSettings();
}
static BOOL CALLBACK findGameWindow(HWND w,LPARAM param) {
    if(!IsWindowVisible(w) || GetWindow(w,GW_OWNER)) return TRUE;
    DWORD pid=0; GetWindowThreadProcessId(w,&pid);
    if(!pid) return TRUE;
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
    if(!p) return TRUE;
    BOOL member=FALSE; wchar_t path[32768]; DWORD len=32768;
    const auto target=(exeDir/L"NephalemRuntime.exe").wstring();
    if(IsProcessInJob(p,job,&member) && member && QueryFullProcessImageNameW(p,0,path,&len) &&
       _wcsicmp(path,target.c_str())==0) {
        *reinterpret_cast<HANDLE*>(param)=p; return FALSE;
    }
    CloseHandle(p); return TRUE;
}
static void pollGame(HWND wnd) {
    if(!job) return;
    if(child && WaitForSingleObject(child,0)==WAIT_OBJECT_0) {
        if(!GetExitCodeProcess(child,&childCode)) childCode=1;
        CloseHandle(child); child=nullptr;
    }
    if(gameProcess && WaitForSingleObject(gameProcess,0)==WAIT_OBJECT_0) {
        DWORD code=0; if(GetExitCodeProcess(gameProcess,&code) && code!=0) gameFailed=true;
        CloseHandle(gameProcess); gameProcess=nullptr;
    }
    if(!gameProcess) EnumWindows(findGameWindow,reinterpret_cast<LPARAM>(&gameProcess));
    if(gameProcess && !gameSeen) {
        gameSeen=true; SetWindowTextW(status,L"Diablo III is running.");
        if(settings.visibility!=2) { changedVisibility=true; ShowWindow(wnd,settings.visibility==0?SW_HIDE:SW_MINIMIZE); }
    }
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};
    if(!QueryInformationJobObject(job,JobObjectBasicAccountingInformation,&accounting,sizeof(accounting),nullptr)) {
        // Fail visible, but retain the active session lock; do not start another game.
        ShowWindow(wnd,SW_RESTORE); SetWindowTextW(status,L"Process monitor unavailable; close the game and restart the launcher."); return;
    }
    if(accounting.ActiveProcesses) return;
    // The group can finish between the two checks above; harvest final exit codes.
    if(child) { if(!GetExitCodeProcess(child,&childCode)) childCode=1; CloseHandle(child); child=nullptr; }
    if(gameProcess) { DWORD code=0; if(GetExitCodeProcess(gameProcess,&code)&&code!=0) gameFailed=true; CloseHandle(gameProcess); gameProcess=nullptr; }
    CloseHandle(job); job=nullptr; KillTimer(wnd,pollId); busy(false);
    try { loadGameSettings(); }
    catch(const std::exception& e) { MessageBoxA(wnd,e.what(),"NEPHALEM",MB_OK|MB_ICONWARNING); }
    const bool failed=childCode!=0 || gameFailed || !gameSeen;
    SetWindowTextW(status,failed?(settings.logMode?L"Game did not complete normally. See View log.":L"Game did not complete normally. Enable Log Mode to diagnose."):L"Game closed normally.");
    const auto action=Nephalem::endAction(settings,failed,changedVisibility);
    if(action==Nephalem::EndAction::Restore) { ShowWindow(wnd,SW_RESTORE); SetForegroundWindow(wnd); }
    else if(action==Nephalem::EndAction::Close) { DestroyWindow(wnd); return; } // do not strand a hidden launcher
    if(failed && settings.errors) {
        const std::wstring message=L"Game launch or execution failed (preparation exit code "+std::to_wstring(childCode)+L"). "+
            (settings.logMode?L"Use View log for details.":L"Enable Log Mode in Settings and retry to record diagnostics.");
        MessageBoxW(wnd,message.c_str(),L"NEPHALEM",MB_OK|MB_ICONWARNING);
    }
}
static std::string keyName(WPARAM key,LPARAM lp) {
    if((key>='A' && key<='Z') || (key>='0' && key<='9')) return std::string(1,(char)key);
    const bool ext=(lp&(1L<<24))!=0;
    switch(key) {
    case VK_SPACE:return "Space"; case VK_RETURN:return "Return"; case VK_ESCAPE:return "Escape";
    case VK_BACK:return "Backspace"; case VK_TAB:return "Tab";
    case VK_UP:return "Up"; case VK_DOWN:return "Down"; case VK_LEFT:return "Left"; case VK_RIGHT:return "Right";
    case VK_SHIFT:return MapVirtualKeyW((UINT)((lp>>16)&255),MAPVK_VSC_TO_VK_EX)==VK_RSHIFT?"Right Shift":"Left Shift";
    case VK_CONTROL:return ext?"Right Ctrl":"Left Ctrl"; case VK_MENU:return ext?"Right Alt":"Left Alt";
    case VK_INSERT:return "Insert"; case VK_DELETE:return "Delete"; case VK_HOME:return "Home"; case VK_END:return "End";
    case VK_PRIOR:return "PageUp"; case VK_NEXT:return "PageDown";
    case VK_OEM_COMMA:return "Comma"; case VK_OEM_PLUS:return "Equals"; case VK_OEM_MINUS:return "-";
    case VK_OEM_PERIOD:return "."; case VK_OEM_2:return "/"; case VK_OEM_5:return "\\";
    case VK_OEM_1:return ";"; case VK_OEM_7:return "'"; case VK_OEM_4:return "["; case VK_OEM_6:return "]";
    default:return {};
    }
}
static bool captureMessage(const MSG& m) {
    if(capture<0) return false;
    std::string name;
    switch(m.message) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN:name=keyName(m.wParam,m.lParam); break;
    case WM_LBUTTONDOWN:name="Mouse Left"; break; case WM_RBUTTONDOWN:name="Mouse Right"; break;
    case WM_MBUTTONDOWN:name="Mouse Middle"; break;
    case WM_XBUTTONDOWN:name=GET_XBUTTON_WPARAM(m.wParam)==XBUTTON1?"Mouse Back":"Mouse Forward"; break;
    case WM_MOUSEWHEEL:name=GET_WHEEL_DELTA_WPARAM(m.wParam)>0?"Wheel Up":"Wheel Down"; break;
    default:return false;
    }
    if(name.empty()) { SetWindowTextW(status,L"Unsupported or reserved key; try another."); return true; }
    SetWindowTextW(bindingEdits[capture],wide(name).c_str()); capture=-1;
    queueSave(); SetWindowTextW(status,L"Binding captured. Use | to add alternatives. Valid changes save automatically."); return true;
}
static LRESULT CALLBACK windowProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE: {
        mainWindow=wnd;
        // Navigation buttons retain native keyboard focus and activation.
        // Display order is independent of existing schema page indices.
        constexpr int order[]={0,3,4,5,6,1,2};
        for(int row=0;row<pageCount;++row) {
            const int page=order[row];
            navigation[page]=control(wnd,L"BUTTON",pageNames[page],WS_TABSTOP,22,168+row*48,158,40,navBaseId+page);
            if(!navigation[page]) return -1;
        }
        control(wnd,L"BUTTON",L"Exit",WS_TABSTOP,22,504,158,40,exitId);
        heading=add(0,wnd,L"STATIC",L"Enter Sanctuary",SS_CENTER,20,66,820,40);
        SendMessageW(heading,WM_SETFONT,(WPARAM)titleFont,TRUE);
        subtitle=add(0,wnd,L"STATIC",L"DIABLO III  |  REAPER OF SOULS  |  2.7.7  |  CUSA00242",SS_CENTER,20,110,820,24);
        SendMessageW(subtitle,WM_SETFONT,(WPARAM)subtitleFont,TRUE);
        add(0,wnd,L"STATIC",L"Game directory (drop CUSA00242 beside Launcher.exe or leave blank for detection)",0,20,158,820,22);
        folderEdit=add(0,wnd,L"EDIT",L"",WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,20,183,705,29);
        SendMessageW(folderEdit,EM_SETCUEBANNER,TRUE,(LPARAM)L"Automatic detection");
        add(0,wnd,L"BUTTON",L"Browse...",WS_TABSTOP,735,183,105,29,browseId);
        gameReadiness=add(0,wnd,L"STATIC",L"Checking local game files...",0,20,224,820,38);
        add(0,wnd,L"STATIC",L"Local saves: UserData  |  Imports: Game/Imports  |  Cache: Cache",0,20,264,660,24);
        add(0,wnd,L"BUTTON",L"Open folder",WS_TABSTOP,735,260,105,28,openLocalId);
        // Play and log are global, so the player can launch from any settings page.
        play=control(wnd,L"BUTTON",L"PLAY DIABLO III",WS_TABSTOP,802,663,218,38,playId);
        control(wnd,L"BUTTON",L"View log",WS_TABSTOP,670,663,122,38,logId);
        add(0,wnd,L"STATIC",L"F8: control legend  |  Same bindings in menus and gameplay.",SS_CENTER,20,294,820,26);
        add(1,wnd,L"STATIC",L"Preset",0,20,83,60,20);
        presetBox=combo(1,wnd,82,80,145,{L"Keyboard",L"Controller",L"Custom (keep)"}); select(presetBox,2);
        add(1,wnd,L"BUTTON",L"Apply preset",WS_TABSTOP,232,80,110,24,presetId);
        add(1,wnd,L"STATIC",L"Input",0,360,83,75,20);
        modeBox=combo(1,wnd,435,80,230,{L"Custom keyboard",L"Controller only"});
        controllerBox=add(1,wnd,L"BUTTON",L"Physical controller",BS_AUTOCHECKBOX|WS_TABSTOP,680,80,160,24);
        add(1,wnd,L"BUTTON",L"Restore defaults",WS_TABSTOP,680,110,160,24,resetId);
        add(1,wnd,L"STATIC",L"Custom PS4 bindings apply everywhere. F8 shows the resolved bindings.",0,20,114,650,24);
        add(1,wnd,L"STATIC",L"WASD moves; mouse wheel turns the radial menus by default.",0,20,145,820,24);
        for(size_t i=0;i<Nephalem::count;++i) {
            int x=20+(i>=14?420:0), y=180+(int)(i%14)*26;
            add(1,wnd,L"STATIC",wide(Nephalem::bindings[i].label).c_str(),0,x,y+3,145,22);
            bindingEdits[i]=add(1,wnd,L"EDIT",L"",WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,x+145,y,186,23);
            SendMessageW(bindingEdits[i],EM_SETLIMITTEXT,100,0);
            add(1,wnd,L"BUTTON",L"Capture",WS_TABSTOP,x+337,y,68,23,captureId+(int)i);
        }
        add(2,wnd,L"STATIC",L"When the game launches",0,20,95,300,24);
        visibilityBox=combo(2,wnd,20,122,275,{L"Hide launcher (default)",L"Minimize to taskbar",L"Keep launcher visible"});
        restoreBox=add(2,wnd,L"BUTTON",L"Restore launcher when game exits",BS_AUTOCHECKBOX|WS_TABSTOP,20,165,400,26);
        errorsBox=add(2,wnd,L"BUTTON",L"Display game crash notifications",BS_AUTOCHECKBOX|WS_TABSTOP,20,200,400,26);
        logModeBox=add(2,wnd,L"BUTTON",L"Enable Log Mode (diagnostics; default off)",BS_AUTOCHECKBOX|WS_TABSTOP,20,235,600,26);
        add(2,wnd,L"STATIC",L"Log Mode takes effect on the next launch. Disabled for normal play.",0,20,265,820,24);
        add(2,wnd,L"STATIC",L"Automatic primary display aspect matching: always on",0,20,302,620,26);
        add(2,wnd,L"STATIC",L"Matches game rendering on next launch. Uses the existing render pixel budget; fullscreen fills the matching display.",0,20,334,820,40);
        status=control(wnd,L"STATIC",L"NEPHALEM v0.8.79  |  Local game and user data.",0,22,665,636,38);
        try { createGamePages(wnd); }
        catch(const std::exception& e) { MessageBoxA(wnd,e.what(),"NEPHALEM",MB_OK|MB_ICONERROR); return -1; }
        setControls(settings); setPage(0); updatingControls=false; refreshReadiness();
        SetTimer(wnd,gameRefreshId,1000,nullptr);
        return 0;
    }
    case WM_COMMAND: {
        const int id=LOWORD(wp), code=HIWORD(wp);
        HWND sender=reinterpret_cast<HWND>(lp);
        if(code==BN_CLICKED && id>=navBaseId && id<navBaseId+pageCount) { setPage(id-navBaseId); return 0; }
        if(code==BN_CLICKED && id==exitId) { SendMessageW(wnd,WM_CLOSE,0,0); return 0; }
        if(id==playId && code==BN_CLICKED) start(wnd);
        if(id==openLocalId && code==BN_CLICKED) ShellExecuteW(wnd,L"open",exeDir.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        if(sender==folderEdit && code==EN_CHANGE) refreshReadiness();
        if(!job && code==BN_CLICKED && (id==applyGameId || id==reloadGameId || id==resetGameId || id==resetAllGameId)) {
            try {
                if(id==applyGameId) { saveGameSettings(); SetWindowTextW(status,L"Game settings saved; effective on next launch."); }
                else if(id==reloadGameId) {
                    if(!gameSettingsChanged() || MessageBoxW(wnd,L"Discard unsaved game settings?",L"NEPHALEM",MB_YESNO|MB_DEFBUTTON2)==IDYES) loadGameSettings();
                } else {
                    const int page=currentPage;
                    if(id==resetAllGameId && MessageBoxW(wnd,L"Stage defaults for Graphics, Performance, Overlay and Gameplay Mods? Custom controls and saves are not affected.",L"NEPHALEM",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return 0;
                    for(size_t i=0;i<NephalemGame::options.size();++i) {
                        const auto& opt=NephalemGame::options[i];
                        if(id==resetAllGameId || opt.page==page) {
                            setGameOption(i,opt.fallback); gameDefaultsStaged.insert(opt.key);
                        }
                    }
                    SetWindowTextW(status,L"Defaults staged. Apply settings to save.");
                }
            } catch(const std::exception& e) { MessageBoxA(wnd,e.what(),"NEPHALEM",MB_OK|MB_ICONWARNING); }
        }
        if(id==browseId && code==BN_CLICKED && !job) browse(wnd);
        if(sender && ((code==EN_CHANGE && std::find(bindingEdits.begin(),bindingEdits.end(),sender)!=bindingEdits.end()) ||
            (code==CBN_SELCHANGE && (sender==modeBox || sender==visibilityBox)) ||
            (code==BN_CLICKED && (sender==controllerBox || sender==restoreBox || sender==errorsBox || sender==logModeBox)))) queueSave();
        if((id==presetId || id==resetId) && !job) {
            int choice=id==resetId?0:selected(presetBox);
            if(choice>=0 && choice<2) {
                auto fresh=Nephalem::defaults(choice==1?3:1);
                fresh.visibility=selected(visibilityBox); fresh.restore=checked(restoreBox); fresh.errors=checked(errorsBox); fresh.logMode=checked(logModeBox);
                setControls(fresh); queueSave(); flushSettings();
            }
        }
        if(id>=captureId && id<captureId+(int)Nephalem::count && !job) {
            capture=id-captureId; SetFocus(wnd); SetWindowTextW(status,L"Press a key or mouse button to replace this binding.");
        }
        if(id==logId && code==BN_CLICKED) {
            std::error_code ec;
            if(fs::is_regular_file(logPath,ec)) {
                if(!checked(logModeBox) && MessageBoxW(wnd,L"Log Mode is off. Open the last recorded log?",L"NEPHALEM",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return 0;
                ShellExecuteW(wnd,L"open",L"notepad.exe",quote(logPath.wstring()).c_str(),nullptr,SW_SHOWNORMAL);
            } else MessageBoxW(wnd,L"No launch log recorded. Enable Log Mode in Settings before launching.",L"NEPHALEM",MB_OK);
        } return 0;
    }
    case WM_HSCROLL: {
        const auto sender=reinterpret_cast<HWND>(lp);
        for(size_t i=0;i<gameEdits.size();++i) if(sender==gameEdits[i] && gameValueLabels[i]) {
            SetWindowTextW(gameValueLabels[i],NephalemSlider::valueLabel(NephalemGame::options[i].key,
                static_cast<int>(SendMessageW(sender,TBM_GETPOS,0,0))).c_str());
            InvalidateRect(sender,nullptr,FALSE);
            break;
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(wnd,&ps); RECT r{}; GetClientRect(wnd,&r);
        drawChrome(dc,r); EndPaint(wnd,&ps); return 0;
    }
    case WM_MEASUREITEM: {
        auto* m=reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
        if(m->CtlType==ODT_COMBOBOX) { m->itemHeight=20; return TRUE; }
        break;
    }
    case WM_DRAWITEM: {
        auto* d=reinterpret_cast<DRAWITEMSTRUCT*>(lp);
        if(d->CtlType==ODT_BUTTON || d->CtlType==ODT_COMBOBOX) { drawItem(*d); return TRUE; }
        break;
    }
    case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN: {
        auto dc=reinterpret_cast<HDC>(wp); auto h=reinterpret_cast<HWND>(lp);
        SetTextColor(dc,h==heading?gold:(h==status || h==subtitle)?muted:ink); SetBkColor(dc,bg); return (LRESULT)bgBrush;
    }
    case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wp),ink); SetBkColor(reinterpret_cast<HDC>(wp),field); return (LRESULT)fieldBrush;
    case WM_ACTIVATE:
        if(LOWORD(wp)!=WA_INACTIVE && !job && !updatingControls) {
            try { refreshGameSettings(); }
            catch(const std::exception& e) { SetWindowTextW(status,(L"INI refresh failed: "+wide(e.what())).c_str()); }
        }
        break;
    case WM_TIMER:
        if(wp==gameRefreshId) {
            if(!job) {
                refreshReadiness();
                try { refreshGameSettings(); }
                catch(const std::exception& e) { SetWindowTextW(status,(L"INI refresh failed: "+wide(e.what())).c_str()); }
            }
        }
        else if(wp==pollId) pollGame(wnd);
        else if(wp==saveTimerId) flushSettings();
        return 0;
    case WM_CLOSE:
        if(job) { MessageBoxW(wnd,L"Close the game before closing its launcher.",L"NEPHALEM",MB_OK); return 0; }
        if(!flushSettings() && MessageBoxW(wnd,L"Some settings are invalid or could not be saved. Close without saving those changes?",L"NEPHALEM",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES) return 0;
        try {
            if(gameSettingsChanged()) {
                const int answer=MessageBoxW(wnd,L"Save changed game settings before closing?",L"NEPHALEM",MB_YESNOCANCEL|MB_DEFBUTTON1);
                if(answer==IDCANCEL) return 0;
                if(answer==IDYES) saveGameSettings();
            }
        } catch(const std::exception& e) { MessageBoxA(wnd,e.what(),"NEPHALEM",MB_OK|MB_ICONWARNING); return 0; }
        DestroyWindow(wnd); return 0;
    case WM_DESTROY: KillTimer(wnd,gameRefreshId); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(wnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    try {
        std::vector<wchar_t> path(32768);
        DWORD n=GetModuleFileNameW(nullptr,path.data(),(DWORD)path.size());
        if(!n || n>=path.size()) throw std::runtime_error("Cannot locate launcher.");
        exeDir=fs::path(path.data()).parent_path();
        auto dev=exeDir.parent_path().parent_path();
        const bool devLayout=exeDir.filename()==L"Release" && exeDir.parent_path().filename()==L"x64";
        root=devLayout && support(dev)?dev:support(exeDir)?exeDir:exeDir/L"Support";
        if(!support(root)) throw std::runtime_error("Missing NEPHALEM preparation files. Keep the Support folder beside Launcher.exe.");
        logPath=exeDir/L"Logs/Nephalem-launch.log";
        HANDLE single=CreateMutexW(nullptr,FALSE,L"Local\\Nephalem-Launcher-v0818");
        if(!single || GetLastError()==ERROR_ALREADY_EXISTS) { if(single) CloseHandle(single); return 1; }
        // Copy legacy settings only when no local configuration exists. Never overwrite either.
        if(!fs::exists(exeDir/L"sanctuary.ini") && !fs::exists(exeDir/L"gow3.ini")) {
            for(const auto& source: {root/L"sanctuary.ini",root/L"gow3.ini",exeDir/L"Support/sanctuary.ini",exeDir/L"Support/gow3.ini"}) {
                if(fs::is_regular_file(source)) { fs::copy_file(source,exeDir/L"sanctuary.ini"); break; }
            }
        }
        configPath=exeDir/L"Config/Controls.ini";
        if(fs::exists(configPath)) {
            try { std::ifstream in(configPath); if(!in) throw std::runtime_error("Cannot read Controls.ini"); settings=Nephalem::parse(in); }
            catch(const std::exception&) { MessageBoxW(nullptr,L"Controls.ini is invalid. Defaults loaded; valid edits or launching will replace it.",L"NEPHALEM",MB_OK|MB_ICONWARNING); }
        }
        INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_BAR_CLASSES};
        if(!InitCommonControlsEx(&ic)) throw std::runtime_error("Cannot initialize launcher controls.");
        const HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
        bgBrush=CreateSolidBrush(bg); fieldBrush=CreateSolidBrush(field);
        uiFont=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        subtitleFont=CreateFontW(-17,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Georgia");
        titleFont=CreateFontW(-32,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Georgia");
        bannerBitmap=LoadBitmapW(instance,MAKEINTRESOURCEW(bannerResourceId));
        WNDCLASSEXW wc{}; wc.cbSize=sizeof(wc); wc.hInstance=instance;
        wc.lpfnWndProc=windowProc; wc.lpszClassName=L"NephalemLauncher";
        // Load separate owned handles for the large and small window icons.
        wc.hIcon=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(NEPHALEM_APP_ICON_ID),
            IMAGE_ICON,GetSystemMetrics(SM_CXICON),GetSystemMetrics(SM_CYICON),0));
        wc.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(NEPHALEM_APP_ICON_ID),
            IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),0));
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hbrBackground=bgBrush;
        if(!RegisterClassExW(&wc)) return 1;
        constexpr DWORD windowStyle=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
        RECT bounds{0,0,clientWidth,clientHeight}; AdjustWindowRectEx(&bounds,windowStyle,FALSE,0);
        HWND wnd=CreateWindowW(wc.lpszClassName,L"NEPHALEM Launcher | v0.8.79",windowStyle,
            CW_USEDEFAULT,CW_USEDEFAULT,bounds.right-bounds.left,bounds.bottom-bounds.top,nullptr,nullptr,instance,nullptr);
        if(!wnd) return 1;
        const BOOL dark=TRUE; DwmSetWindowAttribute(wnd,20,&dark,sizeof(dark));
        ShowWindow(wnd,show); MSG msg{};
        while(GetMessageW(&msg,nullptr,0,0)>0) { if(!captureMessage(msg) && !IsDialogMessageW(wnd,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); } }
        UnregisterClassW(wc.lpszClassName,instance);
        if(wc.hIcon) DestroyIcon(wc.hIcon);
        if(wc.hIconSm) DestroyIcon(wc.hIconSm);
        DeleteObject(uiFont); DeleteObject(subtitleFont); DeleteObject(titleFont);
        if(bannerBitmap) DeleteObject(bannerBitmap);
        // The registered window class owns its background brush.
        DeleteObject(fieldBrush);
        if(SUCCEEDED(com)) CoUninitialize();
        CloseHandle(single); return 0;
    } catch(const std::exception& e) { MessageBoxA(nullptr,e.what(),"NEPHALEM",MB_OK|MB_ICONERROR); return 1; }
}
