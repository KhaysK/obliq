#pragma once
#include "core/calendar/calendar_settings.h"
#include "core/clock/clock_types.h"
#include "platform/windows/widget_ui/style.h"
// Under a whole theme every panel is painted by the theme, where acrylic would
// be. A widget without any background stays without one.
namespace lume::platform::windows {
inline calendar::Material ShownMaterial(const calendar::Preferences& preferences) {
    const auto chosen = preferences.MaterialChoice();
    return style::Themed() && chosen != calendar::Material::None ? calendar::Material::Acrylic : chosen;
}
inline int ShownMaterial(const clock::Appearance& look) {
    return style::Themed() && look.material != clock::kMaterialNone ? clock::kMaterialAcrylic : look.material;
}
}
