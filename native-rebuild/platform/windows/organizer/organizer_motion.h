#pragma once
#include "platform/windows/organizer/organizer_view.h"
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace lume::platform::windows {
struct OrganizerPoint { float x=0,y=0; };
struct OrganizerMotionCell {
    std::size_t index=0;
    WidgetRect bounds;
    float scale=1,lift=0;
    bool floating=false;
};
struct OrganizerMotionFrame {
    // index points into this collection; the main dragged item is last, with at most two companions.
    std::vector<OrganizerMotionCell> cells;
    // Target cell from the preview layout; not used for hit testing.
    std::vector<WidgetRect> slots;
    bool external=false;
    std::size_t count=0;
    float feedback=0;
    std::optional<WidgetRect> marquee;
};
class OrganizerMotion {
public:
    // All coordinates are DIP; pointer/offset set the dragged item directly, without a spring.
    const OrganizerMotionFrame& Update(const organizer::Collection&,const OrganizerLayout&,
        const std::optional<OrganizerPoint>& pointer,const std::vector<std::string>& dragged,
        std::string_view primary,OrganizerPoint offset,float dt,bool reducedMotion,
        bool external=false,std::size_t externalCount=0);
    // Only unsettled springs need the timer.
    bool Active()const;
    void Reset();
private:
    struct Spring { float value=0,velocity=0; };
    struct ItemMotion {
        Spring x,y,width,height,scale{1,0},lift;
        bool dragging=false,floating=false;
    };
    static bool Step(Spring&,float target,float dt,bool reducedMotion,float epsilon);
    std::unordered_map<std::string,ItemMotion> items_;
    std::unordered_set<std::string> knownIds_;
    std::string collectionId_;
    std::optional<OrganizerPoint> externalPointer_;
    OrganizerMotionFrame frame_;
    Spring feedback_;
    bool active_=false;
};
}
