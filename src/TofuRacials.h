/*
 * Tofu Worldview racial trait swap fork.
 *
 * Racial choice storage, per-class racial selection, and the login enforcement that fixes the native-racial relearn bug
 * (upstream azerothcore/mod-racial-trait-swap issues #13 and #25). See TofuRacials.cpp.
 */

#ifndef TOFU_RACIALS_H
#define TOFU_RACIALS_H

#include "Define.h"
#include <vector>

class Player;

namespace TofuRacials
{
    // Charges goldCost gold, records race as the character's racial choice (or clears the choice when race is the
    // character's own race), and makes the character's racial spells match that race and the character's class.
    void DoSwap(Player* player, uint8 race, int32 goldCost);

    // The racial spells a character of this class gets from this race (the set the login enforcement keeps), sorted by spell ID.
    std::vector<uint32> RacialsFor(uint8 race, uint8 classId);

    // The race whose racials the character uses now: its stored choice, or its own race.
    uint8 CurrentRacialRace(Player const* player);
}

#endif
