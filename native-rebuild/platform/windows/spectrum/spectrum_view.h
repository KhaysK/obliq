#pragma once
#include "core/spectrum/spectrum.h"
#include "platform/windows/widget_ui/widget_canvas.h"
#include <vector>

namespace lume::platform::windows {
// style 2: thin solid bars in the style's widget colour with a faded reflection;
// `levels` are 0..1 per bar. Silent bars leave a short stub. Draws nothing behind.
void DrawSpectrumBlocks(WidgetCanvas&,float width,float height,const std::vector<float>& levels,
                        const spectrum::BarStyle&);
// style 3: rainbow spindles (green to pink) mirrored about the middle line;
// silent bars rest as short pills.
void DrawSpectrumWaves(WidgetCanvas&,float width,float height,const std::vector<float>& levels,
                       const spectrum::BarStyle&);
// style 1: short rainbow blocks stacked on a hairline, pink through orange, with
// a shorter faded reflection. Silent bars leave only the hairline.
void DrawSpectrumPulse(WidgetCanvas&,float width,float height,const std::vector<float>& levels,
                       const spectrum::BarStyle&);
// Right-click target for locked spectra, aligned with the baseline of each
// style and stable even when the audio is silent.
WidgetRect SpectrumGrip(spectrum::Style,float width,float height,const spectrum::BarStyle&);
}
