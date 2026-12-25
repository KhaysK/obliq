#pragma once
#include <array>
#include <string_view>

namespace lume::platform::windows {
struct OffWorkVoiceCue {
    unsigned startMs;
    std::wstring_view chinese, english;
};

// Aligned to the unchanged user recording, SHA-256 F388DE714B023581CE957B60AB5BF13E160E8F6DFBCDD834BA31230E4D884AB1.
// Numbers use measured PCM onsets, not one-second wall-clock intervals.
// The later phrase boundaries use local ASR; the user confirmed the transcript
// and corrected the final phrase to “油污”. Retiming is required if the WAV changes.
inline constexpr std::array<OffWorkVoiceCue, 13> OffWorkVoiceCues{{
    {0, L"5", L"5"},
    {480, L"4", L"4"},
    {1367, L"3", L"3"},
    {2220, L"2", L"2"},
    {2824, L"1", L"1"},
    {3720, L"Я закончил, мистер Крабс", L"Я закончил, мистер Крабс."},
    {5966, L"Я хочу сказать:", L"Я хочу сказать:"},
    {7010, L"если однажды", L"если однажды"},
    {7880, L"я и правда исполню", L"я и правда исполню"},
    {9250, L"мечту всей своей жизни,", L"мечту всей своей жизни,"},
    {11000, L"я никогда не позволю", L"я никогда не позволю"},
    {12530, L"своим ногам", L"своим ногам"},
    {13440, L"стоять на этом жирном полу", L"стоять на этом жирном полу."}
}};

inline std::wstring_view OffWorkVoiceCaption(unsigned positionMs, bool english = false) noexcept {
    const OffWorkVoiceCue* cue = &OffWorkVoiceCues.front();
    for (const auto& next : OffWorkVoiceCues) {
        if (next.startMs > positionMs) break;
        cue = &next;
    }
    return english ? cue->english : cue->chinese;
}
}
