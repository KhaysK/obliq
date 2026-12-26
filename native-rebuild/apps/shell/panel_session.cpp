#include "apps/shell/panel_session.h"
#include "platform/windows/diagnostics/runtime_log.h"
#include "platform/windows/local_settings_file_store.h"
#include "vendor/nlohmann/json.hpp"
#include <filesystem>
#include <vector>

namespace lume::shell {
namespace {
constexpr UINT Exited=WM_APP+151;
constexpr UINT_PTR StartTimer=1,ReturnTimer=2;
constexpr wchar_t HostClass[]=L"UyutPanelHost";
}
struct PanelSession::Impl {
    Impl(HINSTANCE instance,PanelSessionOptions value,Notify changed):options(std::move(value)),notify(std::move(changed)) {
        Load();
        WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.hInstance=instance;wc.lpfnWndProc=WindowProc;wc.lpszClassName=L"LumePanelSession";
        if(!RegisterClassExW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
        window=CreateWindowExW(0,wc.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,instance,this);
    }
    ~Impl(){notify={};Shutdown();}
    static LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM w,LPARAM l) {
        auto* self=reinterpret_cast<Impl*>(GetWindowLongPtrW(window,GWLP_USERDATA));
        if(message==WM_NCCREATE) {
            self=static_cast<Impl*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(self&&message==WM_TIMER&&w==StartTimer){self->StartWhenSettled();return 0;}
        if(self&&message==WM_TIMER&&w==ReturnTimer){self->LookForReturned();return 0;}
        if(self&&message==Exited){if(static_cast<unsigned>(w)==self->watched)self->OnExit();return 0;}
        return DefWindowProcW(window,message,w,l);
    }
    void Load() {
        std::string text;platform::windows::LocalSettingsFileStore files;
        if(options.path.empty()||!files.ReadBounded(options.path,64*1024,text))return;
        const auto value=nlohmann::json::parse(text,nullptr,false);
        if(!value.is_object())return;
        const auto flag=[&](const char* key){const auto at=value.find(key);return at!=value.end()&&at->is_boolean()&&at->get<bool>();};
        enabled=flag("enabled");aside.dock=flag("dock");aside.island=flag("island");aside.taskbar=flag("taskbar");
    }
    bool Save() {
        if(options.path.empty())return true;
        platform::windows::LocalSettingsFileStore files;
        const auto text=nlohmann::json{{"version",1},{"enabled",enabled},{"dock",aside.dock},{"island",aside.island},{"taskbar",aside.taskbar}}.dump(2);
        return files.Write(options.path+".new",text)&&files.Rename(options.path+".new",options.path);
    }
    std::wstring State() const {
        const auto text=nlohmann::json{{"version",1},{"type","panel-state"},{"enabled",enabled},{"running",Alive()},
            {"starting",starting},{"error",error}}.dump();
        return std::wstring(text.begin(),text.end());
    }
    void Tell(){if(notify)notify(State());}
    bool Alive() const {return process&&WaitForSingleObject(process,0)==WAIT_TIMEOUT;}
    HWND Host() const {return options.data.empty()?nullptr:FindWindowW(HostClass,options.data.c_str());}
    // The panel and its guard inherit these; the registry value is for the
    // status line of Claude Code, which starts the panel on its own.
    void Prepare() const {
        std::error_code ec;std::filesystem::create_directories(options.data,ec);
        SetEnvironmentVariableW(L"SMOOTH_HOME",options.data.c_str());
        SetEnvironmentVariableW(L"UYUT_LANGUAGE",options.english&&options.english()?L"en":L"ru");
        RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\Uyut\\Panel",L"Data",REG_SZ,options.data.c_str(),
            static_cast<DWORD>((options.data.size()+1)*sizeof(wchar_t)));
    }
    HANDLE Launch(const wchar_t* argument) const {
        std::wstring line=L"\""+options.program+L"\"";
        if(argument){line+=L' ';line+=argument;}
        std::vector<wchar_t> command(line.begin(),line.end());command.push_back(0);
        STARTUPINFOW startup{};startup.cb=sizeof(startup);PROCESS_INFORMATION made{};
        const auto folder=std::filesystem::path(options.program).parent_path().wstring();
        if(!CreateProcessW(options.program.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,folder.c_str(),&startup,&made))return nullptr;
        CloseHandle(made.hThread);return made.hProcess;
    }
    void Forget() {
        if(wait){UnregisterWaitEx(wait,INVALID_HANDLE_VALUE);wait=nullptr;}
        if(process){CloseHandle(process);process=nullptr;}
        ++watched;
    }
    static void CALLBACK Ended(void* context,BOOLEAN) {
        const auto* self=static_cast<const Impl*>(context);PostMessageW(self->window,Exited,self->watched,0);
    }
    bool Watch(HANDLE taken) {
        Forget();process=taken;
        return process&&RegisterWaitForSingleObject(&wait,process,Ended,this,INFINITE,WT_EXECUTEONLYONCE)!=FALSE;
    }
    // A panel that outlived the program which started it, or was started again by its guard.
    bool Adopt() {
        const HWND host=Host();if(!host)return false;
        DWORD pid=0;GetWindowThreadProcessId(host,&pid);
        const HANDLE taken=pid?OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid):nullptr;
        return taken&&Watch(taken);
    }
    bool Start() {
        if(!window||options.program.empty()||options.data.empty()){error="runtime";return false;}
        if(GetFileAttributesW(options.program.c_str())==INVALID_FILE_ATTRIBUTES){error="missing";return false;}
        error.clear();stopping=false;starting=true;startedAt=GetTickCount64();
        SetTimer(window,StartTimer,150,nullptr);
        return true;
    }
    void StartWhenSettled() {
        // Our own changes to the taskbar are undone first: the panel writes
        // down what it was like, and that is what comes back afterwards.
        if(options.taskbarSettled&&!options.taskbarSettled()&&GetTickCount64()-startedAt<10000)return;
        KillTimer(window,StartTimer);starting=false;
        if(!enabled)return;
        Prepare();
        if(!Adopt()) {
            const HANDLE made=Launch(nullptr);
            if(!made||!Watch(made))error="start";
            platform::windows::diag::Log("panel",made?"started":"start-failed code="+std::to_string(GetLastError()));
        }
        Tell();
    }
    void OnExit() {
        DWORD code=0;if(process)GetExitCodeProcess(process,&code);
        Forget();
        platform::windows::diag::Log("panel","exited code="+std::to_string(code)+(stopping?" asked":""));
        if(GetSystemMetrics(SM_SHUTTINGDOWN))return;
        if(stopping||code==0) {
            // Zero without being asked: somebody chose to close it in its own menu.
            const bool again=stopping&&enabled;
            stopping=false;
            if(again){Start();Tell();return;}
            enabled=false;Save();Return();Tell();return;
        }
        // After a crash its guard gives the taskbar back and may start it again.
        SetTimer(window,ReturnTimer,6000,nullptr);
    }
    void LookForReturned() {
        KillTimer(window,ReturnTimer);
        if(enabled&&!Adopt())error="closed";
        Tell();
    }
    void Return() {
        const auto what=aside;aside={};Save();
        if(options.putBack)options.putBack(what);
    }
    void Ask(const wchar_t* argument) const {if(const HANDLE made=Launch(argument))CloseHandle(made);}
    void Enable() {
        if(enabled&&(Alive()||starting))return;
        // Still closing: it starts again as soon as it is gone, and what was set aside stays so.
        if(stopping){enabled=true;Save();return;}
        if(!enabled) {
            enabled=true;
            if(!Save()){enabled=false;error="save";return;}
            if(options.setAside)aside=options.setAside();
            Save();
        }
        if(!Start()) {const auto kept=error;enabled=false;Save();Return();error=kept;}
    }
    void Disable() {
        if(!enabled)return;
        enabled=false;error.clear();Save();
        KillTimer(window,StartTimer);KillTimer(window,ReturnTimer);starting=false;
        if(Alive()){stopping=true;Ask(L"--quit");}
        else Return();
    }
    bool Shutdown() {
        if(stopped)return true;
        stopped=true;
        if(window){KillTimer(window,StartTimer);KillTimer(window,ReturnTimer);}
        bool ok=true;
        if(Alive()) {
            stopping=true;Ask(L"--quit");
            ok=WaitForSingleObject(process,8000)==WAIT_OBJECT_0;
        }
        Forget();
        if(window){DestroyWindow(window);window=nullptr;}
        return ok;
    }
    PanelSessionOptions options;
    Notify notify;
    HWND window=nullptr;
    HANDLE process=nullptr,wait=nullptr;
    unsigned watched=0;
    bool enabled=false,starting=false,stopping=false,stopped=false;
    ULONGLONG startedAt=0;
    PanelReplaces aside;
    std::string error;
};
PanelSession::PanelSession(HINSTANCE instance,PanelSessionOptions options,Notify notify)
    :impl_(std::make_unique<Impl>(instance,std::move(options),std::move(notify))) {}
PanelSession::~PanelSession()=default;
bool PanelSession::Restore(){return !impl_->enabled||impl_->Start();}
std::optional<std::wstring> PanelSession::HandlePage(ui::PageCommand command) {
    if(command==ui::PageCommand::PanelEnable)impl_->Enable();
    else if(command==ui::PageCommand::PanelDisable)impl_->Disable();
    // A second start of the panel opens the settings of the first.
    else if(command==ui::PageCommand::PanelSettings){if(impl_->Alive())impl_->Ask(nullptr);}
    else return std::nullopt;
    return impl_->State();
}
void PanelSession::LanguageChanged() {
    if(!impl_->enabled||!impl_->Alive())return;
    impl_->stopping=true;impl_->Ask(L"--quit");
}
std::wstring PanelSession::State()const{return impl_->State();}
bool PanelSession::Enabled()const{return impl_->enabled;}
bool PanelSession::Running()const{return impl_->Alive();}
bool PanelSession::Shutdown(){return impl_->Shutdown();}
}
