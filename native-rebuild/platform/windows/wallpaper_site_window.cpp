#include "platform/windows/wallpaper_site_window.h"
#include "core/localization/localization.h"
#include "core/wallpaper/site_file_name.h"
#include "platform/windows/lume_resource.h"
#include "platform/windows/webview_com_support.h"
#include <WebView2.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <windowsx.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace lume::platform::windows {
using namespace webview_detail;
namespace {
constexpr wchar_t kClass[]=L"UyutWallpaperSite";
constexpr int kBarHeight=48,kNewsHeight=76,kBackWidth=104,kOpenWidth=230;
enum class News { None,Added,Failed };

template<class Interface,class... Args,class F> ComPtr<Interface> On(F fn) {
    wchar_t id[64]{};
    StringFromGUID2(__uuidof(Interface),id,64);
    return Handler<Interface,Args...>(id,std::move(fn));
}
std::filesystem::path ExecutableDirectory() {
    std::wstring path(32768,L'\0');
    const auto length=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
    if(!length||length>=path.size())return {};
    path.resize(length);
    return std::filesystem::path(path).parent_path();
}
// The profile of the main window: both share one browser process.
std::filesystem::path ProfileDirectory() {
    PWSTR local=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))return {};
    const auto path=std::filesystem::path(local)/L"Lume"/L"WebView2";
    CoTaskMemFree(local);
    return path;
}
bool OnSite(const wchar_t* address,const std::wstring& site) {
    constexpr std::wstring_view scheme=L"https://";
    const std::wstring_view value(address?address:L"");
    if(value.substr(0,scheme.size())!=scheme)return false;
    std::wstring host(value.substr(scheme.size(),value.find_first_of(L"/?#\\",scheme.size())-scheme.size()));
    if(host.find_first_of(L"@:")!=std::wstring::npos)return false;
    for(auto& ch:host)if(ch>=L'A'&&ch<=L'Z')ch=static_cast<wchar_t>(ch-L'A'+L'a');
    return host==site||(host.size()>site.size()&&host[host.size()-site.size()-1]==L'.'&&
        host.compare(host.size()-site.size(),site.size(),site)==0);
}
}

struct WallpaperSiteWindow::State:std::enable_shared_from_this<State> {
    struct Transfer {
        ComPtr<ICoreWebView2DownloadOperation> operation;
        std::filesystem::path path;
        EventRegistrationToken bytes{},changed{};
    };
    HWND hwnd=nullptr;
    HMODULE loader=nullptr;
    ComPtr<ICoreWebView2Environment> environment;
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> view;
    Options options;
    std::vector<std::shared_ptr<Transfer>> transfers;
    std::wstring status;
    News news=News::None;
    unsigned next=0;
    bool closing=false;

    int Scale(int value)const {
        const auto dpi=static_cast<int>(GetDpiForWindow(hwnd));
        return MulDiv(value,dpi?dpi:96,96);
    }
    RECT Bar()const {
        RECT area{};GetClientRect(hwnd,&area);
        area.bottom=(std::min)(area.bottom,static_cast<LONG>(Scale(news==News::None?kBarHeight:kNewsHeight)));
        return area;
    }
    RECT OpenButton()const {
        const auto bar=Bar();
        return {bar.right-Scale(kOpenWidth+16),bar.top+Scale(16),bar.right-Scale(16),bar.bottom-Scale(16)};
    }
    // News makes the bar taller and colours it: a line among others was easily missed.
    void Say(std::wstring text,News kind=News::None) {
        if(closing||!hwnd||(status==text&&news==kind))return;
        status=std::move(text);
        if(std::exchange(news,kind)!=kind)Layout();
        if(kind!=News::None&&GetForegroundWindow()!=hwnd)FlashWindow(hwnd,TRUE);
        const auto bar=Bar();
        InvalidateRect(hwnd,&bar,FALSE);
    }
    void Layout() {
        if(!controller||!hwnd)return;
        RECT area{};GetClientRect(hwnd,&area);
        area.top=Bar().bottom;
        controller->put_Bounds(area);
    }
    void Fail() {
        if(!hwnd||closing)return;
        MessageBoxW(hwnd,Tr(L"Не удалось открыть сайт. Проверьте интернет и попробуйте ещё раз."),options.title.c_str(),MB_OK|MB_ICONWARNING);
        if(hwnd)DestroyWindow(hwnd);
    }
    void Discard(const std::filesystem::path& path)const {
        std::error_code error;
        std::filesystem::remove_all(path.parent_path(),error);
    }
    void ShowProgress() {
        if(transfers.empty())return;
        INT64 total=0,received=0;
        bool known=true;
        for(const auto& transfer:transfers) {
            INT64 all=0,part=0;
            transfer->operation->get_TotalBytesToReceive(&all);
            transfer->operation->get_BytesReceived(&part);
            known=known&&all>0;total+=all;received+=part;
        }
        auto text=std::wstring(Tr(L"Скачиваю"))+L" «"+transfers.back()->path.stem().wstring()+L"»";
        if(known&&total>0)text+=L": "+std::to_wstring((std::min)(INT64{100},received*100/total))+L"%";
        Say(std::move(text));
    }
    void Finish(const std::shared_ptr<Transfer>& transfer) {
        COREWEBVIEW2_DOWNLOAD_STATE result=COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS;
        if(FAILED(transfer->operation->get_State(&result))||result==COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS)return;
        const auto found=std::find(transfers.begin(),transfers.end(),transfer);
        if(found==transfers.end())return;
        transfers.erase(found);
        transfer->operation->remove_BytesReceivedChanged(transfer->bytes);
        transfer->operation->remove_StateChanged(transfer->changed);
        const auto title=transfer->path.stem().wstring();
        if(result==COREWEBVIEW2_DOWNLOAD_STATE_COMPLETED) {
            const auto deliver=options.downloaded;
            if(deliver)deliver(transfer->path.wstring());
            Say(std::wstring(Tr(L"Добавлено в «Мои обои»:"))+L" "+title,News::Added);
        } else {
            Discard(transfer->path);
            Say(std::wstring(Tr(L"Не скачалось, попробуйте ещё раз:"))+L" "+title,News::Failed);
        }
        if(!transfers.empty())ShowProgress();
        // The window was closed while files were on the way.
        else if(hwnd&&!IsWindowVisible(hwnd))PostMessageW(hwnd,WM_CLOSE,0,0);
    }
    HRESULT Download(ICoreWebView2DownloadStartingEventArgs* args) {
        LPWSTR suggested=nullptr;
        args->get_ResultFilePath(&suggested);
        const auto name=lume::wallpaper::SiteFileName(suggested?std::filesystem::path(suggested).filename().wstring():std::wstring{});
        CoTaskMemFree(suggested);
        args->put_Handled(TRUE); // No bubble of the browser: the bar above shows it.
        if(name.empty()) {
            args->put_Cancel(TRUE);
            Say(Tr(L"Это не обои: сюда скачиваются только видео и картинки."),News::Failed);
            return S_OK;
        }
        const auto transfer=std::make_shared<Transfer>();
        const auto folder=options.downloads/(std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(++next));
        std::error_code error;
        std::filesystem::create_directories(folder,error);
        transfer->path=folder/name;
        if(error||FAILED(args->put_ResultFilePath(transfer->path.c_str()))||
            FAILED(args->get_DownloadOperation(transfer->operation.Put()))||!transfer->operation) {
            args->put_Cancel(TRUE);Discard(transfer->path);
            Say(Tr(L"Не удалось сохранить файл. Проверьте место на диске."),News::Failed);
            return S_OK;
        }
        const auto weak=weak_from_this();
        const std::weak_ptr<Transfer> current=transfer;
        const auto bytes=On<ICoreWebView2BytesReceivedChangedEventHandler,ICoreWebView2DownloadOperation*,IUnknown*>(
            [weak](ICoreWebView2DownloadOperation*,IUnknown*) {
                if(const auto self=weak.lock();self&&!self->closing)self->ShowProgress();
                return S_OK;
            });
        const auto changed=On<ICoreWebView2StateChangedEventHandler,ICoreWebView2DownloadOperation*,IUnknown*>(
            [weak,current](ICoreWebView2DownloadOperation*,IUnknown*) {
                const auto self=weak.lock();
                const auto held=current.lock();
                if(self&&held&&!self->closing)self->Finish(held);
                return S_OK;
            });
        transfer->operation->add_BytesReceivedChanged(bytes.Get(),&transfer->bytes);
        transfer->operation->add_StateChanged(changed.Get(),&transfer->changed);
        transfers.push_back(transfer);
        ShowProgress();
        return S_OK;
    }
    void Attach(ICoreWebView2Controller* created) {
        controller.CopyFrom(created);
        ComPtr<ICoreWebView2_4> downloads;
        if(FAILED(controller->get_CoreWebView2(view.Put()))||!view||
            FAILED(view->QueryInterface(__uuidof(ICoreWebView2_4),reinterpret_cast<void**>(downloads.Put())))){Fail();return;}
        ComPtr<ICoreWebView2Settings> settings;
        if(FAILED(view->get_Settings(settings.Put()))){Fail();return;}
        settings->put_AreDevToolsEnabled(FALSE);
        settings->put_AreHostObjectsAllowed(FALSE);
        settings->put_IsWebMessageEnabled(FALSE);
        settings->put_IsStatusBarEnabled(FALSE);
        const auto weak=weak_from_this();
        EventRegistrationToken token{};
        const auto starting=On<ICoreWebView2NavigationStartingEventHandler,ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*>(
            [weak](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* args) {
                const auto self=weak.lock();
                LPWSTR address=nullptr;
                args->get_Uri(&address);
                // Advertising must not lead the window somewhere else.
                if(!self||self->closing||!OnSite(address,self->options.site))args->put_Cancel(TRUE);
                CoTaskMemFree(address);
                return S_OK;
            });
        const auto popup=On<ICoreWebView2NewWindowRequestedEventHandler,ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs*>(
            [weak](ICoreWebView2* sender,ICoreWebView2NewWindowRequestedEventArgs* args) {
                const auto self=weak.lock();
                LPWSTR address=nullptr;
                args->get_Uri(&address);
                args->put_Handled(TRUE);
                if(self&&!self->closing&&OnSite(address,self->options.site))sender->Navigate(address);
                CoTaskMemFree(address);
                return S_OK;
            });
        const auto permission=On<ICoreWebView2PermissionRequestedEventHandler,ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs*>(
            [](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* args) {
                return args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
            });
        const auto download=On<ICoreWebView2DownloadStartingEventHandler,ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs*>(
            [weak](ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs* args) {
                const auto self=weak.lock();
                if(!self||self->closing)return args->put_Cancel(TRUE);
                return self->Download(args);
            });
        if(FAILED(view->add_NavigationStarting(starting.Get(),&token))||
            FAILED(view->add_NewWindowRequested(popup.Get(),&token))||
            FAILED(view->add_PermissionRequested(permission.Get(),&token))||
            FAILED(downloads->add_DownloadStarting(download.Get(),&token))){Fail();return;}
        Layout();
        controller->put_IsVisible(TRUE);
        if(FAILED(view->Navigate(options.address.c_str())))Fail();
    }
    bool Initialize() {
        const auto directory=ExecutableDirectory();
        const auto profile=ProfileDirectory();
        loader=LoadLibraryExW((directory/L"WebView2Loader.dll").c_str(),nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!loader||profile.empty())return false;
        using Create=HRESULT(STDAPICALLTYPE*)(PCWSTR,PCWSTR,ICoreWebView2EnvironmentOptions*,
            ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
        const auto address=GetProcAddress(loader,"CreateCoreWebView2EnvironmentWithOptions");
        Create create=nullptr;
        static_assert(sizeof(create)==sizeof(address));
        std::memcpy(&create,&address,sizeof(create));
        if(!create)return false;
        const auto ready=On<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,HRESULT,ICoreWebView2Environment*>(
            [self=shared_from_this()](HRESULT result,ICoreWebView2Environment* made) {
                if(self->closing)return S_OK;
                if(FAILED(result)||!made){self->Fail();return S_OK;}
                self->environment.CopyFrom(made);
                const auto controllerReady=On<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,HRESULT,ICoreWebView2Controller*>(
                    [self](HRESULT hr,ICoreWebView2Controller* opened) {
                        if(self->closing){if(opened)opened->Close();}
                        else if(FAILED(hr)||!opened)self->Fail();
                        else self->Attach(opened);
                        return S_OK;
                    });
                if(FAILED(made->CreateCoreWebView2Controller(self->hwnd,controllerReady.Get())))self->Fail();
                return S_OK;
            });
        return SUCCEEDED(create(nullptr,profile.c_str(),nullptr,ready.Get()));
    }
    void Release() {
        closing=true;
        for(const auto& transfer:transfers) {
            transfer->operation->remove_BytesReceivedChanged(transfer->bytes);
            transfer->operation->remove_StateChanged(transfer->changed);
            transfer->operation->Cancel();
            Discard(transfer->path);
        }
        transfers.clear();
        if(controller)controller->Close();
        controller.Reset();view.Reset();environment.Reset();
        if(loader)FreeLibrary(std::exchange(loader,nullptr));
    }
    void Paint() {
        PAINTSTRUCT paint{};
        const auto dc=BeginPaint(hwnd,&paint);
        const auto bar=Bar();
        const auto background=CreateSolidBrush(news==News::Added?RGB(24,110,62):news==News::Failed?RGB(140,42,42):RGB(21,24,29));
        FillRect(dc,&bar,background);
        DeleteObject(background);
        const auto font=CreateFontW(-Scale(news==News::None?15:19),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        const auto previous=SelectObject(dc,font);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,news==News::None?RGB(142,197,255):RGB(255,255,255));
        RECT back{bar.left+Scale(16),bar.top,bar.left+Scale(kBackWidth),bar.bottom};
        DrawTextW(dc,Tr(L"← Назад"),-1,&back,DT_SINGLELINE|DT_VCENTER|DT_LEFT|DT_NOPREFIX);
        if(news==News::Added&&options.openLibrary) {
            auto button=OpenButton();
            const auto fill=CreateSolidBrush(RGB(255,255,255));
            const auto oldBrush=SelectObject(dc,fill),oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
            RoundRect(dc,button.left,button.top,button.right,button.bottom,Scale(16),Scale(16));
            SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(fill);
            SetTextColor(dc,RGB(16,84,46));
            DrawTextW(dc,Tr(L"Открыть «Мои обои»"),-1,&button,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_NOPREFIX);
        }
        SetTextColor(dc,RGB(255,255,255));
        RECT text{bar.left+Scale(kBackWidth+8),bar.top,bar.right-Scale(news==News::Added?kOpenWidth+32:16),bar.bottom};
        DrawTextW(dc,status.c_str(),-1,&text,DT_SINGLELINE|DT_VCENTER|DT_LEFT|DT_END_ELLIPSIS|DT_NOPREFIX);
        SelectObject(dc,previous);
        DeleteObject(font);
        EndPaint(hwnd,&paint);
    }
    bool OverOpen(POINT point)const {
        const auto button=OpenButton();
        return news==News::Added&&options.openLibrary&&PtInRect(&button,point);
    }
    bool OverBack(POINT point)const {
        const auto bar=Bar();
        return PtInRect(&bar,point)&&point.x<bar.left+Scale(kBackWidth);
    }
    static LRESULT CALLBACK Proc(HWND hwnd,UINT message,WPARAM wparam,LPARAM lparam) {
        auto* raw=reinterpret_cast<State*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(message==WM_NCCREATE) {
            raw=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
            raw->hwnd=hwnd;
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(raw));
        }
        if(!raw)return DefWindowProcW(hwnd,message,wparam,lparam);
        const auto self=raw->shared_from_this();
        switch(message) {
        case WM_SIZE:
            if(self->controller)self->controller->put_IsVisible(wparam!=SIZE_MINIMIZED);
            self->Layout();
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        case WM_MOVE:
            if(self->controller)self->controller->NotifyParentWindowPositionChanged();
            return 0;
        case WM_SETFOCUS:
            if(self->controller)self->controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
            return 0;
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO*>(lparam)->ptMinTrackSize={self->Scale(720),self->Scale(480)};
            return 0;
        case WM_DPICHANGED: {
            const auto* rect=reinterpret_cast<RECT*>(lparam);
            SetWindowPos(hwnd,nullptr,rect->left,rect->top,rect->right-rect->left,rect->bottom-rect->top,SWP_NOZORDER|SWP_NOACTIVATE);
            return 0;
        }
        case WM_LBUTTONUP:
            if(self->OverOpen({GET_X_LPARAM(lparam),GET_Y_LPARAM(lparam)})){const auto open=self->options.openLibrary;open();return 0;}
            if(self->view&&self->OverBack({GET_X_LPARAM(lparam),GET_Y_LPARAM(lparam)}))self->view->GoBack();
            return 0;
        case WM_SETCURSOR: {
            POINT point{};
            if(LOWORD(lparam)==HTCLIENT&&GetCursorPos(&point)&&ScreenToClient(hwnd,&point)) {
                SetCursor(LoadCursorW(nullptr,self->OverBack(point)||self->OverOpen(point)?IDC_HAND:IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:self->Paint();return 0;
        case WM_CLOSE:
            // Let the downloads finish out of sight, then close for good.
            if(!self->transfers.empty()){ShowWindow(hwnd,SW_HIDE);return 0;}
            DestroyWindow(hwnd);
            return 0;
        case WM_NCDESTROY:
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);
            self->Release();
            self->hwnd=nullptr;
            break;
        default:break;
        }
        return DefWindowProcW(hwnd,message,wparam,lparam);
    }
};

WallpaperSiteWindow::WallpaperSiteWindow()=default;
WallpaperSiteWindow::~WallpaperSiteWindow(){Close();}
void WallpaperSiteWindow::Close() {
    if(const auto state=std::move(state_);state&&state->hwnd)DestroyWindow(state->hwnd);
}
bool WallpaperSiteWindow::Open(HINSTANCE instance,Options options) {
    if(state_&&state_->hwnd) {
        const auto state=state_;
        const bool other=state->options.site!=options.site;
        state->options=std::move(options);
        SetWindowTextW(state->hwnd,state->options.title.c_str());
        if(state->transfers.empty())state->Say(state->options.hint);
        if(other&&state->view)state->view->Navigate(state->options.address.c_str());
        ShowWindow(state->hwnd,IsIconic(state->hwnd)?SW_RESTORE:SW_SHOW);
        SetForegroundWindow(state->hwnd);
        return true;
    }
    WNDCLASSEXW cls{};
    cls.cbSize=sizeof(cls);
    cls.hInstance=instance;
    cls.lpfnWndProc=State::Proc;
    cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_LUME_APP));
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.lpszClassName=kClass;
    if(!RegisterClassExW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
    POINT cursor{};
    GetCursorPos(&cursor);
    MONITORINFO monitor{};
    monitor.cbSize=sizeof(monitor);
    if(!GetMonitorInfoW(MonitorFromPoint(cursor,MONITOR_DEFAULTTOPRIMARY),&monitor))return false;
    const auto& area=monitor.rcWork;
    const int width=static_cast<int>((area.right-area.left)*4/5),height=static_cast<int>((area.bottom-area.top)*17/20);
    const auto state=std::make_shared<State>();
    state->options=std::move(options);
    state->status=state->options.hint;
    CreateWindowExW(0,kClass,state->options.title.c_str(),WS_OVERLAPPEDWINDOW,
        area.left+(area.right-area.left-width)/2,area.top+(area.bottom-area.top-height)/2,width,height,
        nullptr,nullptr,instance,state.get());
    if(!state->hwnd)return false;
    const BOOL dark=TRUE;
    DwmSetWindowAttribute(state->hwnd,20,&dark,sizeof(dark)); // DWMWA_USE_IMMERSIVE_DARK_MODE
    state_=state;
    ShowWindow(state->hwnd,SW_SHOW);
    SetForegroundWindow(state->hwnd);
    if(state->Initialize())return true;
    state->Fail();
    return false;
}
}
