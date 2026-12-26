#include "platform/windows/tools/notification_reader.h"
#include "core/tools/toast_text.h"
#include "platform/windows/diagnostics/runtime_log.h"
#include "platform/windows/text_util.h"
#include "platform/windows/tools/program_name.h"
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Notifications.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace lume::platform::windows::tools {
namespace {
using namespace winrt::Windows::UI::Notifications;
using namespace winrt::Windows::UI::Notifications::Management;
// The SQLite that comes with Windows, for the list Windows keeps of its
// notifications. The official way to their words brings some builds of
// Windows 11 down, along with whoever asked, once there are three of them.
class Database {
public:
    explicit Database(const std::string& path) {
        module_ = LoadLibraryExW(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module_) return;
        const auto load = [&](auto& function, const char* name) {
            function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(reinterpret_cast<void*>(GetProcAddress(module_, name)));
            return function != nullptr;
        };
        if (!load(open_, "sqlite3_open_v2") || !load(close_, "sqlite3_close") || !load(prepare_, "sqlite3_prepare_v2") || !load(bind_, "sqlite3_bind_int64") ||
            !load(step_, "sqlite3_step") || !load(blob_, "sqlite3_column_blob") || !load(bytes_, "sqlite3_column_bytes") || !load(finalize_, "sqlite3_finalize")) return;
        ready_ = open_(path.c_str(), &database_, 1 /* read only */, nullptr) == 0;
    }
    ~Database() {
        if (database_) close_(database_);
        if (module_) FreeLibrary(module_);
    }
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    // Text and sender of one notification: empty when it is not written down
    // yet, nothing when the list looks different than expected.
    std::optional<std::pair<std::string, std::string>> Read(std::uint32_t id) const {
        if (!ready_) return {};
        void* statement = nullptr;
        if (prepare_(database_, "SELECT n.Payload, h.PrimaryId FROM Notification n JOIN NotificationHandler h ON h.RecordId = n.HandlerId "
            "WHERE n.Id = ?1 ORDER BY n.ArrivalTime DESC LIMIT 1", -1, &statement, nullptr) != 0) return {};
        bind_(statement, 1, id);
        const int result = step_(statement);
        std::pair<std::string, std::string> out;
        if (result == 100) { out.first = Text(statement, 0); out.second = Text(statement, 1); }
        finalize_(statement);
        return result == 100 || result == 101 ? std::optional(out) : std::nullopt;
    }
private:
    std::string Text(void* statement, int column) const {
        const auto* data = static_cast<const char*>(blob_(statement, column)); const int size = bytes_(statement, column);
        return data && size > 0 && size < 1024 * 1024 ? std::string(data, static_cast<std::size_t>(size)) : std::string{};
    }
    HMODULE module_ = nullptr; void* database_ = nullptr; bool ready_ = false;
    int(WINAPI* open_)(const char*, void**, int, const char*) = nullptr; int(WINAPI* close_)(void*) = nullptr;
    int(WINAPI* prepare_)(void*, const char*, int, void**, const char**) = nullptr; int(WINAPI* bind_)(void*, int, std::int64_t) = nullptr;
    int(WINAPI* step_)(void*) = nullptr; const void*(WINAPI* blob_)(void*, int) = nullptr; int(WINAPI* bytes_)(void*, int) = nullptr;
    int(WINAPI* finalize_)(void*) = nullptr;
};
std::string DatabasePath() {
    wchar_t folder[MAX_PATH]{}; const DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", folder, MAX_PATH);
    return size && size < MAX_PATH ? lume::text::Utf8(std::wstring(folder) + L"\\Microsoft\\Windows\\Notifications\\wpndatabase.db") : std::string{};
}
}
void NotificationReader::Start(std::function<void(WindowsNote)> arrived, std::function<void()> accessChanged) {
    watcher_.Start([this, arrived = std::move(arrived), accessChanged = std::move(accessChanged)](HANDLE stop) {
        try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (...) { return; }
        {
            const auto set = [&](NotesAccess value) { if (access_.exchange(value) != value && accessChanged) accessChanged(); };
            std::optional<UserNotificationListener> listener;
            try {
                listener = UserNotificationListener::Current();
                auto status = listener->GetAccessStatus();
                if (status == UserNotificationListenerAccessStatus::Unspecified) status = listener->RequestAccessAsync().get();
                set(status == UserNotificationListenerAccessStatus::Allowed ? NotesAccess::Allowed : NotesAccess::Denied);
            } catch (...) { set(NotesAccess::Denied); }
            const auto path = DatabasePath();
            std::optional<std::set<std::uint32_t>> seen;
            std::map<std::uint32_t, int> late;      // Not written down yet: how often we looked.
            std::map<std::string, std::wstring> names;
            // The change event only works for packaged apps, so look every now
            // and then. One look costs well under a millisecond.
            while (listener && WaitForSingleObject(stop, 1500) == WAIT_TIMEOUT) {
                try {
                    if (listener->GetAccessStatus() != UserNotificationListenerAccessStatus::Allowed) { set(NotesAccess::Denied); continue; }
                    set(NotesAccess::Allowed);
                    std::set<std::uint32_t> now;
                    for (const auto& note : listener->GetNotificationsAsync(NotificationKinds::Toast).get()) now.insert(note.Id());
                    // What was there before we started is not news.
                    if (!seen) { seen = std::move(now); continue; }
                    for (const auto id : now) if (!seen->count(id)) late.emplace(id, 0);
                    seen = std::move(now);
                    if (late.empty()) continue;
                    const Database database(path);
                    for (auto at = late.begin(); at != late.end();) {
                        const auto note = database.Read(at->first);
                        if (note && !note->first.empty()) {
                            std::wstring text;
                            for (const auto& line : lume::tools::ToastLines(note->first)) text += (text.empty() ? L"" : L"\n") + lume::text::Wide(line);
                            auto name = names.find(note->second);
                            if (name == names.end()) {
                                if (names.size() > 200) names.clear();
                                name = names.emplace(note->second, ProgramName(lume::text::Wide(note->second))).first;
                            }
                            if (!text.empty()) arrived({name->second, std::move(text)});
                            at = late.erase(at);
                        } else if (++at->second > 5) {
                            diag::Log("tools", note ? "notification-without-text" : "notification-list-unreadable");
                            at = late.erase(at);
                        } else ++at;
                    }
                } catch (...) {}
            }
        }
        winrt::uninit_apartment();
    });
}
}
