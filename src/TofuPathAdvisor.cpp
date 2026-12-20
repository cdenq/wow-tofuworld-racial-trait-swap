/*
 * Tofu Worldview path advisor and Biss <Level Pauser>.
 *
 * Data: acore_world.tofu_path_advice, one row per row of the roster sheet's "Best Race, Racial, Profession" tab,
 * written by the internal repo's tools/path-advice/generate.py and read once at startup. Columns: id (sheet row),
 * domain (1 PvE, 2 PvP, 3 PvP 19), class, tree_mask (bit per talent tab page 0 to 2), label, role, viable (1 or 0),
 * base_tiers and racial_tiers (race IDs: "," between equally good races, "|" before each worse tier; empty = no
 * notes), key_stat (the first of Strength 0, Agility 1, Stamina 2, Intellect 3, Spirit 4 in the row's stat priority;
 * 255 none), advisor_line (optional; replaces the default line for a path that is not viable).
 *
 * Path guess: the talent tab page with the most points in the active spec (ties keep every tied page) selects the
 * rows of that class and domain whose tree_mask has the page. When more than one row matches, the row whose key stat
 * the character's gear raises most (stat minus create stat: gear, enchants, and buffs) wins; ties keep sheet order.
 * The character can pick another path from the rows of its class and domain.
 *
 * Gossip actions sent with GOSSIP_SENDER_ADVISOR: 1 to 3 evaluate that domain; 11 to 13 path list of that domain;
 * 1000 + row id evaluate that row.
 *
 * Biss (npc_tofu_biss, creature 900033) keeps the stock Experience Eliminator toggle (core npc_experience: stock menu
 * 10638 options, ToggleXP.Cost) except for challenge characters, and adds the level 19 PvP evaluation.
 */

#include "TofuPathAdvisor.h"
#include "TofuRacials.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "SharedDefines.h"
#include "World.h"
#include <algorithm>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TOFU_TEXT_PICKER = 900093;
    constexpr uint32 TOFU_TEXT_NEED_EXPERIENCE = 900094;
    constexpr uint32 TOFU_TEXT_UNCLAIMED_POTENTIAL = 900095;
    constexpr uint32 TOFU_TEXT_NO_NOTES = 900097;

    constexpr uint32 ACTION_EVALUATE = 0;  // + domain
    constexpr uint32 ACTION_PICKER = 10;   // + domain
    constexpr uint32 ACTION_ROW = 1000;    // + row id

    constexpr uint8 KEY_STAT_NONE = 255;
    constexpr uint8 MIN_TALENT_LEVEL = 10;

    char const* const COLOR_GOOD = "|cff006400";
    char const* const COLOR_FAIR = "|cff8b4500";
    char const* const COLOR_POOR = "|cff8b0000";

    struct AdviceRow
    {
        uint32 id = 0;
        uint8 domain = 0;
        uint8 classId = 0;
        uint8 treeMask = 0;
        std::string label;
        std::string role;
        bool viable = false;
        std::vector<std::vector<uint8>> baseTiers;
        std::vector<std::vector<uint8>> racialTiers;
        uint8 keyStat = KEY_STAT_NONE;
        std::string advisorLine;
    };

    std::vector<AdviceRow> sAdvice;

    // "6,3|2" -> {{6, 3}, {2}}; anything that is not a playable race is dropped.
    std::vector<std::vector<uint8>> ParseTiers(std::string const& text)
    {
        std::vector<std::vector<uint8>> tiers(1);
        uint32 value = 0;
        bool inNumber = false;
        auto flush = [&]()
        {
            if (inNumber && ((value >= RACE_HUMAN && value <= RACE_TROLL) || value == RACE_BLOODELF || value == RACE_DRAENEI))
                tiers.back().push_back(uint8(value));
            value = 0;
            inNumber = false;
        };

        for (char c : text)
        {
            if (c >= '0' && c <= '9')
            {
                value = value * 10 + uint32(c - '0');
                inNumber = true;
            }
            else
            {
                flush();
                if (c == '|')
                    tiers.emplace_back();
            }
        }
        flush();

        std::vector<std::vector<uint8>> result;
        for (auto& tier : tiers)
            if (!tier.empty())
                result.push_back(tier);
        return result;
    }

    void LoadAdvice()
    {
        sAdvice.clear();

        QueryResult result = WorldDatabase.Query("SELECT `id`, `domain`, `class`, `tree_mask`, `label`, `role`, `viable`, `base_tiers`, `racial_tiers`, `key_stat`, `advisor_line` FROM `tofu_path_advice` ORDER BY `id`");
        if (!result)
        {
            LOG_ERROR("module", "TofuPathAdvisor: tofu_path_advice is empty or missing; Swirl and Biss have no notes on any path.");
            return;
        }

        do
        {
            Field* fields = result->Fetch();
            AdviceRow row;
            row.id = fields[0].Get<uint32>();
            row.domain = fields[1].Get<uint8>();
            row.classId = fields[2].Get<uint8>();
            row.treeMask = fields[3].Get<uint8>();
            row.label = fields[4].Get<std::string>();
            row.role = fields[5].Get<std::string>();
            row.viable = fields[6].Get<uint8>() != 0;
            row.baseTiers = ParseTiers(fields[7].Get<std::string>());
            row.racialTiers = ParseTiers(fields[8].Get<std::string>());
            row.keyStat = fields[9].Get<uint8>();
            row.advisorLine = fields[10].Get<std::string>();

            if (row.domain < TofuPathAdvisor::DOMAIN_PVE || row.domain > TofuPathAdvisor::DOMAIN_PVP_19 || row.classId == 0 || row.classId >= MAX_CLASSES || (row.treeMask & 7) == 0)
            {
                LOG_ERROR("module", "TofuPathAdvisor: tofu_path_advice row {} has an invalid domain, class, or tree mask; skipped.", row.id);
                continue;
            }
            if (row.keyStat >= MAX_STATS)
                row.keyStat = KEY_STAT_NONE;

            sAdvice.push_back(std::move(row));
        } while (result->NextRow());

        LOG_INFO("module", "TofuPathAdvisor: loaded {} path rows.", sAdvice.size());
    }

    AdviceRow const* FindRow(uint32 id)
    {
        for (AdviceRow const& row : sAdvice)
            if (row.id == id)
                return &row;
        return nullptr;
    }

    char const* RaceName(uint8 race)
    {
        switch (race)
        {
            case RACE_HUMAN:         return "Human";
            case RACE_ORC:           return "Orc";
            case RACE_DWARF:         return "Dwarf";
            case RACE_NIGHTELF:      return "Night Elf";
            case RACE_UNDEAD_PLAYER: return "Forsaken";
            case RACE_TAUREN:        return "Tauren";
            case RACE_GNOME:         return "Gnome";
            case RACE_TROLL:         return "Troll";
            case RACE_BLOODELF:      return "Blood Elf";
            case RACE_DRAENEI:       return "Draenei";
            default:                 return "Unknown";
        }
    }

    char const* StatName(uint8 stat)
    {
        switch (stat)
        {
            case STAT_STRENGTH:  return "Strength";
            case STAT_AGILITY:   return "Agility";
            case STAT_STAMINA:   return "Stamina";
            case STAT_INTELLECT: return "Intellect";
            case STAT_SPIRIT:    return "Spirit";
            default:             return "nothing";
        }
    }

    // "A", "A or B", "A, B, or C".
    std::string RaceList(std::vector<uint8> const& races)
    {
        std::string text;
        for (size_t i = 0; i < races.size(); ++i)
        {
            if (i > 0)
                text += races.size() == 2 ? " or " : (i + 1 == races.size() ? ", or " : ", ");
            text += RaceName(races[i]);
        }
        return text;
    }

    // Points spent in each talent tab page (0 to 2) of the active spec, counted as the core counts them in Player::LearnTalent.
    void TalentPoints(Player* player, uint32 (&points)[3])
    {
        points[0] = points[1] = points[2] = 0;
        uint8 const spec = player->GetActiveSpec();
        for (auto const& [spellId, talent] : player->GetTalentMap())
        {
            if (!talent || talent->State == PLAYERSPELL_REMOVED || !talent->IsInSpec(spec))
                continue;
            TalentSpellPos const* pos = GetTalentSpellPos(spellId);
            if (!pos)
                continue;
            TalentEntry const* entry = sTalentStore.LookupEntry(pos->talent_id);
            if (!entry)
                continue;
            TalentTabEntry const* tab = sTalentTabStore.LookupEntry(entry->TalentTab);
            if (!tab || tab->tabpage > 2)
                continue;
            points[tab->tabpage] += pos->rank + 1;
        }
    }

    // How much the character's gear, enchants, and buffs raise this stat over its create (base) value.
    float GearStat(Player* player, uint8 stat)
    {
        return player->GetStat(Stats(stat)) - player->GetCreateStat(Stats(stat));
    }

    struct Guess
    {
        AdviceRow const* row = nullptr;
        bool byStat = false; // more than one row matched; the key stat decided
    };

    Guess GuessPath(Player* player, uint8 domain)
    {
        uint32 points[3];
        TalentPoints(player, points);
        uint32 const most = std::max({ points[0], points[1], points[2] });
        uint8 topMask = 0;
        for (uint8 page = 0; page < 3; ++page)
            if (most > 0 && points[page] == most)
                topMask |= uint8(1 << page);

        std::vector<AdviceRow const*> candidates;
        for (AdviceRow const& row : sAdvice)
            if (row.domain == domain && row.classId == player->getClass() && (row.treeMask & topMask))
                candidates.push_back(&row);

        Guess guess;
        if (candidates.empty())
            return guess;

        guess.row = candidates.front();
        if (candidates.size() == 1)
            return guess;

        guess.byStat = true;
        float best = 0.0f;
        bool any = false;
        for (AdviceRow const* row : candidates)
        {
            if (row->keyStat == KEY_STAT_NONE)
                continue;
            float const value = GearStat(player, row->keyStat);
            if (!any || value > best)
            {
                best = value;
                guess.row = row;
                any = true;
            }
        }
        return guess;
    }

    // 0 best tier, 1 a worse listed tier, 2 not listed.
    uint8 TierOf(std::vector<std::vector<uint8>> const& tiers, uint8 race)
    {
        for (size_t i = 0; i < tiers.size(); ++i)
            for (uint8 r : tiers[i])
                if (r == race)
                    return i == 0 ? 0 : 1;
        return 2;
    }

    // One line for base attributes or racial traits; a further line offers retraining when it is not the best.
    void AddFitLines(Player* player, char const* what, uint8 current, std::vector<std::vector<uint8>> const& tiers, uint32 retrainAction, uint32 pageAction, char const* retrainText)
    {
        if (tiers.empty())
        {
            AddGossipItemFor(player, GOSSIP_ICON_DOT, std::string(what) + ": I have no notes on this for your path yet.", TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, pageAction);
            return;
        }

        std::string const best = RaceList(tiers.front());
        std::string line;
        switch (TierOf(tiers, current))
        {
            case 0:
                line = std::string(COLOR_GOOD) + what + ": " + RaceName(current) + ". Well suited to your path.|r";
                break;
            case 1:
                line = std::string(COLOR_FAIR) + what + ": " + RaceName(current) + ". It will serve, but " + best + " suits you better.|r";
                break;
            default:
                line = std::string(COLOR_POOR) + what + ": " + RaceName(current) + ". It works against your path; " + best + " suits you better.|r";
                break;
        }
        AddGossipItemFor(player, GOSSIP_ICON_DOT, line, TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, pageAction);

        if (TierOf(tiers, current) != 0)
        {
            if (retrainAction)
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, retrainText, GOSSIP_SENDER_MAIN, retrainAction);
            else
                AddGossipItemFor(player, GOSSIP_ICON_DOT, "Swirl can change it for you, free of charge.", TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, pageAction);
        }
    }

    void AddBackAndExit(Player* player, TofuPathAdvisor::Voice const& voice)
    {
        AddGossipItemFor(player, GOSSIP_ICON_TALK, "[BACK]", GOSSIP_SENDER_MAIN, voice.backAction);
        AddGossipItemFor(player, GOSSIP_ICON_TALK, "[EXIT]", GOSSIP_SENDER_MAIN, voice.closeAction);
    }

    void ShowRow(Player* player, Creature* creature, AdviceRow const& row, bool guessedByStat, TofuPathAdvisor::Voice const& voice)
    {
        uint32 const pageAction = ACTION_ROW + row.id;
        ClearGossipMenuFor(player);

        AddGossipItemFor(player, GOSSIP_ICON_DOT, "Your path: " + row.label, TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, pageAction);
        if (guessedByStat && row.keyStat != KEY_STAT_NONE)
            AddGossipItemFor(player, GOSSIP_ICON_DOT, std::string("Your talents fit more than one path; your gear leans on ") + StatName(row.keyStat) + ", so I read you as " + row.role + ".", TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, pageAction);

        if (!row.viable)
        {
            std::string const line = row.advisorLine.empty() ? "Few who walk this path come home in triumph. Walk it if your heart demands, but know the road is steep." : row.advisorLine;
            AddGossipItemFor(player, GOSSIP_ICON_DOT, std::string(COLOR_POOR) + line + "|r", TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, pageAction);
        }
        else if (!row.advisorLine.empty())
            AddGossipItemFor(player, GOSSIP_ICON_DOT, row.advisorLine, TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, pageAction);

        if (TofuRacials::BaseAttributesEnabled())
            AddFitLines(player, "Physical training", TofuRacials::CurrentStatRace(player), row.baseTiers, voice.statRetrainAction, pageAction, "Retrain my body.");
        AddFitLines(player, "Cultural background", TofuRacials::CurrentRacialRace(player), row.racialTiers, voice.racialRetrainAction, pageAction, "Change my cultural background.");

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "I walk a different path.", TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, ACTION_PICKER + row.domain);
        AddBackAndExit(player, voice);
        SendGossipMenuFor(player, voice.evaluationText, creature->GetGUID());
    }

    void ShowPicker(Player* player, Creature* creature, uint8 domain, TofuPathAdvisor::Voice const& voice)
    {
        ClearGossipMenuFor(player);
        uint32 shown = 0;
        for (AdviceRow const& row : sAdvice)
        {
            if (row.domain != domain || row.classId != player->getClass())
                continue;
            if (shown++ >= GOSSIP_MAX_MENU_ITEMS - 3)
                break;
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, row.label, TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, ACTION_ROW + row.id);
        }

        if (!shown)
        {
            AddBackAndExit(player, voice);
            SendGossipMenuFor(player, TOFU_TEXT_NO_NOTES, creature->GetGUID());
            return;
        }

        AddBackAndExit(player, voice);
        SendGossipMenuFor(player, TOFU_TEXT_PICKER, creature->GetGUID());
    }

    // The refusal pages every evaluation shares; true when one was shown.
    bool ShowRefusal(Player* player, Creature* creature, TofuPathAdvisor::Voice const& voice)
    {
        uint32 text = 0;
        if (player->GetLevel() < MIN_TALENT_LEVEL)
            text = TOFU_TEXT_NEED_EXPERIENCE;
        else if (player->GetFreeTalentPoints() > 0)
            text = TOFU_TEXT_UNCLAIMED_POTENTIAL;
        if (!text)
            return false;

        ClearGossipMenuFor(player);
        AddBackAndExit(player, voice);
        SendGossipMenuFor(player, text, creature->GetGUID());
        return true;
    }
}

namespace TofuPathAdvisor
{
    void ShowEvaluation(Player* player, Creature* creature, Domain domain, Voice const& voice)
    {
        if (ShowRefusal(player, creature, voice))
            return;

        Guess const guess = GuessPath(player, domain);
        if (!guess.row)
        {
            ClearGossipMenuFor(player);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "I walk a different path.", GOSSIP_SENDER_ADVISOR, ACTION_PICKER + domain);
            AddBackAndExit(player, voice);
            SendGossipMenuFor(player, TOFU_TEXT_NO_NOTES, creature->GetGUID());
            return;
        }

        ShowRow(player, creature, *guess.row, guess.byStat, voice);
    }

    bool HandleSelect(Player* player, Creature* creature, uint32 action, Voice const& voice)
    {
        if (action > ACTION_EVALUATE && action <= ACTION_EVALUATE + DOMAIN_PVP_19)
            ShowEvaluation(player, creature, Domain(action - ACTION_EVALUATE), voice);
        else if (action > ACTION_PICKER && action <= ACTION_PICKER + DOMAIN_PVP_19)
        {
            if (!ShowRefusal(player, creature, voice))
                ShowPicker(player, creature, uint8(action - ACTION_PICKER), voice);
        }
        else if (action >= ACTION_ROW)
        {
            AdviceRow const* row = FindRow(action - ACTION_ROW);
            if (!row || row->classId != player->getClass())
                CloseGossipMenuFor(player);
            else if (!ShowRefusal(player, creature, voice))
                ShowRow(player, creature, *row, false, voice);
        }
        else
            CloseGossipMenuFor(player);
        return true;
    }
}

namespace
{
    // Biss's own texts and actions (GOSSIP_SENDER_MAIN). The XP actions are the stock npc_experience ones.
    constexpr uint32 BISS_GOSSIP_MENU_EXP = 10638;          // stock Experience Eliminator options (core npc_experience)
    constexpr uint32 BISS_ACTION_XP_OFF = GOSSIP_ACTION_INFO_DEF + 1;
    constexpr uint32 BISS_ACTION_XP_ON = GOSSIP_ACTION_INFO_DEF + 2;
    constexpr uint32 BISS_ACTION_GREETING = 2001;
    constexpr uint32 BISS_ACTION_EVALUATE = 2002;
    constexpr uint32 BISS_ACTION_CLOSE = 2003;
    constexpr uint32 BISS_TEXT_EVALUATION = 900092;
    constexpr uint32 BISS_TEXT_BEYOND = 900096;
    constexpr uint8 BISS_MAX_LEVEL = 19;

    // mod-challenge-modes player settings that make a challenge character (claude/modules/mod-challenge-modes.md):
    // Hardcore 0, Self Crafted 2, Green Quality 3, Quest Only 6, One Rate 9. Retired modes are off by conf.
    constexpr uint32 BISS_CHALLENGE_INDEXES[] = { 0, 2, 3, 6, 9 };

    bool IsChallengeCharacter(Player* player)
    {
        for (uint32 index : BISS_CHALLENGE_INDEXES)
            if (player->GetPlayerSetting("mod-challenge-modes", index).value)
                return true;
        return false;
    }

    TofuPathAdvisor::Voice const BISS_VOICE = { BISS_TEXT_EVALUATION, BISS_ACTION_GREETING, BISS_ACTION_CLOSE, 0, 0 };
}

class npc_tofu_biss : public CreatureScript
{
public:
    npc_tofu_biss() : CreatureScript("npc_tofu_biss") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        ShowGreeting(player, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender == TofuPathAdvisor::GOSSIP_SENDER_ADVISOR)
            return TofuPathAdvisor::HandleSelect(player, creature, action, BISS_VOICE);

        ClearGossipMenuFor(player);
        switch (action)
        {
            case BISS_ACTION_XP_OFF:
            case BISS_ACTION_XP_ON:
            {
                if (IsChallengeCharacter(player))
                {
                    ShowGreeting(player, creature);
                    break;
                }

                // As core npc_experience: charge ToggleXP.Cost, then set or clear the no-XP flag.
                uint32 const cost = sWorld->getIntConfig(CONFIG_TOGGLE_XP_COST);
                if (!player->HasEnoughMoney(cost))
                {
                    player->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, 0, 0, 0);
                    CloseGossipMenuFor(player);
                    break;
                }
                player->ModifyMoney(-int32(cost));
                if (action == BISS_ACTION_XP_OFF)
                    player->SetPlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
                else
                    player->RemovePlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
                CloseGossipMenuFor(player);
                break;
            }
            case BISS_ACTION_EVALUATE:
                if (player->GetLevel() > BISS_MAX_LEVEL)
                {
                    AddGossipItemFor(player, GOSSIP_ICON_TALK, "[BACK]", GOSSIP_SENDER_MAIN, BISS_ACTION_GREETING);
                    AddGossipItemFor(player, GOSSIP_ICON_TALK, "[EXIT]", GOSSIP_SENDER_MAIN, BISS_ACTION_CLOSE);
                    SendGossipMenuFor(player, BISS_TEXT_BEYOND, creature->GetGUID());
                }
                else
                    TofuPathAdvisor::ShowEvaluation(player, creature, TofuPathAdvisor::DOMAIN_PVP_19, BISS_VOICE);
                break;
            case BISS_ACTION_GREETING:
                ShowGreeting(player, creature);
                break;
            default:
                CloseGossipMenuFor(player);
                break;
        }
        return true;
    }

private:
    static void ShowGreeting(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        if (IsChallengeCharacter(player))
            AddGossipItemFor(player, GOSSIP_ICON_DOT, "Your challenge keeps your clock running. I cannot pause it until your trial is done.", GOSSIP_SENDER_MAIN, BISS_ACTION_GREETING);
        else
        {
            uint32 const cost = sWorld->getIntConfig(CONFIG_TOGGLE_XP_COST);
            if (!player->HasPlayerFlag(PLAYER_FLAGS_NO_XP_GAIN))
                AddGossipItemFor(player, BISS_GOSSIP_MENU_EXP, 0, GOSSIP_SENDER_MAIN, BISS_ACTION_XP_OFF, cost); // "I no longer wish to gain experience."
            else
                AddGossipItemFor(player, BISS_GOSSIP_MENU_EXP, 1, GOSSIP_SENDER_MAIN, BISS_ACTION_XP_ON, cost);  // "I wish to start gaining experience again."
        }
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Evaluate my path in the nineteen bracket.", GOSSIP_SENDER_MAIN, BISS_ACTION_EVALUATE);
        SendGossipMenuFor(player, player->GetGossipTextId(creature), creature->GetGUID());
    }
};

class TofuPathAdvisorWorldScript : public WorldScript
{
public:
    TofuPathAdvisorWorldScript() : WorldScript("TofuPathAdvisorWorldScript", { WORLDHOOK_ON_STARTUP }) { }

    void OnStartup() override
    {
        LoadAdvice();
    }
};

void AddSC_tofu_path_advisor()
{
    new npc_tofu_biss();
    new TofuPathAdvisorWorldScript();
}
