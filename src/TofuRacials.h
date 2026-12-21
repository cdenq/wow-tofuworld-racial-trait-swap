/*
 * Tofu Worldview racial trait swap fork.
 *
 * Racial choice storage, per-class racial selection, and the login enforcement that fixes the native-racial relearn bug
 * (upstream azerothcore/mod-racial-trait-swap issues #13 and #25). See TofuRacials.cpp.
 */

#ifndef TOFU_RACIALS_H
#define TOFU_RACIALS_H

#include "Define.h"
#include <string>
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

    // Charges goldCost gold, records race as the character's base attribute choice (or clears it when race is the
    // character's own race), and changes the character's white base stats to that race's (player_race_stats).
    void DoStatSwap(Player* player, uint8 race, int32 goldCost);

    // The spellbook icon path of a spell (SpellIcon.dbc, read once from the server's dbc folder), for example
    // "Interface\\Icons\\Spell_Shadow_Teleport"; empty when the spell or its icon is unknown.
    std::string SpellIconPath(uint32 spellId);

    // True when core patch 0009's level stats hook is on (Tofu.Players.LevelStatsHook = 1); base attribute swaps need it.
    bool BaseAttributesEnabled();

    // The race whose base attributes the character uses now: its stored choice, or its own race.
    uint8 CurrentStatRace(Player const* player);

    // This race's modifier for one stat (STAT_STRENGTH to STAT_SPIRIT) from player_race_stats, as the core adds it to the class base.
    int32 RaceStatModifier(uint8 race, uint8 stat);
}

#endif
