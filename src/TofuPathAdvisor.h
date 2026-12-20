/*
 * Tofu Worldview path advisor.
 *
 * Reads a character's talents, guesses the path (class, tree, role) it walks from acore_world.tofu_path_advice
 * (generated from the roster sheet's "Best Race, Racial, Profession" tab), and tells it whether its racial traits
 * (cultural background) and base attributes (physical training) suit that path. Swirl offers it for level 80 PvE and
 * PvP; Biss <Level Pauser> (npc_tofu_biss, also here) offers it for the level 19 PvP bracket. See TofuPathAdvisor.cpp.
 */

#ifndef TOFU_PATH_ADVISOR_H
#define TOFU_PATH_ADVISOR_H

#include "Define.h"

class Creature;
class Player;

namespace TofuPathAdvisor
{
    // The tofu_path_advice.domain values (the sheet's Domain column: "PvE", "PvP", "PvP 19").
    enum Domain : uint8
    {
        DOMAIN_PVE    = 1,
        DOMAIN_PVP    = 2,
        DOMAIN_PVP_19 = 3,
    };

    // Gossip sender of every advisor option; an NPC script passes selections with this sender to HandleSelect.
    constexpr uint32 GOSSIP_SENDER_ADVISOR = 7041;

    // How the advisor pages fit into the NPC's own menu.
    struct Voice
    {
        uint32 evaluationText;   // npc_text of the evaluation page
        uint32 backAction;       // GOSSIP_SENDER_MAIN action of the NPC's page that Back returns to
        uint32 closeAction;      // GOSSIP_SENDER_MAIN action that closes the NPC's menu
        uint32 statRetrainAction;   // GOSSIP_SENDER_MAIN action that opens base attribute retraining, 0 when this NPC cannot retrain
        uint32 racialRetrainAction; // the same for racial traits
    };

    // Opens the evaluation for this domain: refusal pages under level 10 or with unspent talent points, else the path page.
    void ShowEvaluation(Player* player, Creature* creature, Domain domain, Voice const& voice);

    // Handles an option sent with GOSSIP_SENDER_ADVISOR. Always returns true.
    bool HandleSelect(Player* player, Creature* creature, uint32 action, Voice const& voice);
}

#endif
