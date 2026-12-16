// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

namespace desktop {
struct CampaignPosition {
    bool episodeII=false;
    int campaign=0, mission=0, difficulty=0;
    uint32_t checksum=0;

    bool valid() const {
        return campaign>=1 && (episodeII ? campaign<=2 : (campaign<=5 || campaign==8)) &&
               mission>=1 && mission<=12 && difficulty>=1 && difficulty<=3;
    }
};
}
