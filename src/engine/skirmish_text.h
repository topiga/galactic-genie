// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

namespace swgb {

// The setup preview and the opening banner must describe the same objective.
// The short match is a native variant without a dedicated language entry.
template<typename Lookup>
std::string skirmishObjective(bool conquest, Lookup lookup) {
    if (conquest) {
        const auto &text = lookup(9823);
        return text.empty() ? "Conquest: defeat the enemy's units and buildings." : text;
    }
    const auto &center = lookup(13016);
    const auto &attack = lookup(19223);
    const auto &defend = lookup(19227);
    const auto &enemy = lookup(9855);
    const auto &you = lookup(9651);
    if (center.empty() || attack.empty() || defend.empty() || enemy.empty() || you.empty())
        return "Destroy the enemy Command Center. Protect your own.";
    return attack + " - " + center + " (" + enemy + ")\n" +
           defend + " - " + center + " (" + you + ")";
}

} // namespace swgb
