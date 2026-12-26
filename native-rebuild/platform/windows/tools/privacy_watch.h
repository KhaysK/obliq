#pragma once
#include "platform/windows/tools/watcher.h"
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
// Who uses the microphone and the camera, from the list Windows keeps for its
// own privacy page. Nothing is recorded or opened.
struct PrivacyUse {
    std::vector<std::wstring> microphone, camera;   // Program names.
    bool operator==(const PrivacyUse& other) const { return microphone == other.microphone && camera == other.camera; }
};
class PrivacyWatch final {
public:
    // Called on the watcher's thread at the start and with every change.
    void Start(std::function<void(PrivacyUse)>);
    void Stop() { watcher_.Stop(); }
    bool Running() const { return watcher_.Running(); }
private:
    Watcher watcher_;
};
}
