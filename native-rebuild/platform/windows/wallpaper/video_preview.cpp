#include "platform/windows/wallpaper/video_preview.h"
#include <windows.h>
#include <string>
#include <system_error>
#include <vector>

namespace lume::platform::windows::wallpaper {
namespace {
constexpr ULONGLONG Limit = 20000;
struct Owned { HANDLE value = nullptr; ~Owned() { if (value) CloseHandle(value); } };
// The start of a video is often a black or fading frame; a very short one has nothing later.
// Started without a console the player takes itself for a media player with a window and
// waits for more, hence the first three options.
bool Frame(const std::filesystem::path& player, const std::filesystem::path& video, const std::filesystem::path& folder,
           const wchar_t* start, const std::atomic<bool>& stop) {
    std::wstring command = L"\"" + player.wstring() + L"\" --player-operation-mode=cplayer --idle=no --force-window=no --no-config --no-terminal --load-scripts=no --ytdl=no --autoload-files=no --access-references=no"
        L" --audio=no --sub=no --hwdec=no --frames=1 --hr-seek=no --start=" + start +
        L" --vf=scale=640:-2 --vo=image --vo-image-format=jpg --vo-image-jpeg-quality=85 \"--vo-image-outdir=" + folder.wstring() + L"\" -- \"" + video.wstring() + L"\"";
    std::vector<wchar_t> line(command.begin(), command.end()); line.push_back(0);
    Owned job{CreateJobObjectW(nullptr, nullptr)};
    if (!job.value) return false;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{}; limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job.value, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) return false;
    STARTUPINFOW startup{}; startup.cb = sizeof(startup);
    PROCESS_INFORMATION made{};
    if (!CreateProcessW(player.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS,
            nullptr, player.parent_path().c_str(), &startup, &made)) return false;
    Owned process{made.hProcess}, thread{made.hThread};
    if (!AssignProcessToJobObject(job.value, process.value)) { TerminateProcess(process.value, 1); return false; }
    ResumeThread(thread.value);
    const auto end = GetTickCount64() + Limit;
    while (WaitForSingleObject(process.value, 100) == WAIT_TIMEOUT) if (stop || GetTickCount64() > end) return false;
    std::error_code error;
    const auto frame = folder / L"00000001.jpg";
    return std::filesystem::is_regular_file(frame, error) && std::filesystem::file_size(frame, error) > 0;
}
}
bool MakeVideoPreview(const std::filesystem::path& player, const std::filesystem::path& video,
                      const std::filesystem::path& target, const std::atomic<bool>& stop) {
    try {
        std::error_code error;
        auto folder = target; folder += L".making";
        std::filesystem::remove_all(folder, error);
        if (!std::filesystem::create_directories(folder, error)) return false;
        const bool ready = Frame(player, video, folder, L"20%", stop) || (!stop && Frame(player, video, folder, L"0", stop));
        const bool done = ready && MoveFileExW((folder / L"00000001.jpg").c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING);
        std::filesystem::remove_all(folder, error);
        return done;
    } catch (...) { return false; }
}
}
