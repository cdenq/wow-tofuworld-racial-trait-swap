/*
 *MIT License
 *
 *Copyright (c) 2023 Azerothcore
 *
 *Permission is hereby granted, free of charge, to any person obtaining a copy
 *of this software and associated documentation files (the "Software"), to deal
 *in the Software without restriction, including without limitation the rights
 *to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *copies of the Software, and to permit persons to whom the Software is
 *furnished to do so, subject to the following conditions:
 *
 *The above copyright notice and this permission notice shall be included in all
 *copies or substantial portions of the Software.
 *
 *THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *SOFTWARE.
 *
 * Racial Traits Swap NPC For Azerothcore Custom Changes Branch
 * Written by SPP DEV MDIC
 * SQL Assistance by Nemesis Dev Jinnai
 * Modified for Azerothcore
 *
 * Tofu Worldview fork (2026-11-18): the per-race learn blocks are replaced by TofuRacials::DoSwap, which stores the
 * choice and learns the racial variants for the character's class from SkillLineAbility (see TofuRacials.cpp).
 * Tofu Worldview fork (2026-12-20): the greeting offers two swaps, racial traits (cultural background) and base
 * attributes (physical training, TofuRacials::DoStatSwap; shown only with core patch 0009's Tofu.Players.LevelStatsHook
 * = 1); a racial commit re-opens the race's page instead of closing, and a base attribute commit returns to the base
 * attribute list.
 * Tofu Worldview fork (2026-12-20): the greeting also offers the path advisor (TofuPathAdvisor.cpp) for level 80 PvE
 * and PvP; options sent with TofuPathAdvisor::GOSSIP_SENDER_ADVISOR go to TofuPathAdvisor::HandleSelect.
 *
 * Gossip actions: 12 greeting; 11 racial race list; 1 to 10 racial race pages, with their commits 112, 212, 31, 41,
 * 51, 61, 71, 81, 91, 101; 13 base attribute race list; 1300 + race a base attribute page; 1400 + race its commit;
 * 14 path advisor domain choice.
 */

#include "Chat.h"
#include "Config.h"
#include "Creature.h"
#include "GameEventMgr.h"
#include "Item.h"
#include "ItemEnchantmentMgr.h"
#include "NPCHandler.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "TofuRacials.h"
#include "TofuPathAdvisor.h"
#include <algorithm>
#include <string>
#include <vector>



#define LOCALE_BACK_0 "Back"
#define LOCALE_BACK_1 "뒤로"
#define LOCALE_BACK_2 "Retour"
#define LOCALE_BACK_3 "Zurück"
#define LOCALE_BACK_4 "返回"
#define LOCALE_BACK_5 "返回"
#define LOCALE_BACK_6 "Volver"
#define LOCALE_BACK_7 "Volver"
#define LOCALE_BACK_8 "Назад"

#define LOCALE_GOLD_0 " Gold."
#define LOCALE_GOLD_1 " 골드."
#define LOCALE_GOLD_2 " L' or."
#define LOCALE_GOLD_3 " Gold."
#define LOCALE_GOLD_4 " 金."
#define LOCALE_GOLD_5 " 金."
#define LOCALE_GOLD_6 " Oro."
#define LOCALE_GOLD_7 " Oro."
#define LOCALE_GOLD_8 " Золото."

// female icons
#define LOCALE_BES_0 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|tBlood Elf"
#define LOCALE_BES_1 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|t블러드 엘프 인종 특성 스왑 -"
#define LOCALE_BES_2 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|tÉchange de traits raciaux des elfes de sang -"
#define LOCALE_BES_3 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|tRassenwechsel der Blutelfen -"
#define LOCALE_BES_4 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|t血精靈種族特質交換 -"
#define LOCALE_BES_5 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|t血精靈種族特質交換 -"
#define LOCALE_BES_6 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|tIntercambio de rasgos raciales de elfos de sangre -"
#define LOCALE_BES_7 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|tIntercambio de rasgos raciales de elfos de sangre -"
#define LOCALE_BES_8 "|TInterface\\icons\\Achievement_Character_Bloodelf_Female:16:16:-17:0|tОбмен расовой особенностью эльфов крови -"

// male icons
#define LOCALE_BES_9  "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|tBlood Elf"
#define LOCALE_BES_10 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|t블러드 엘프 인종 특성 스왑 -"
#define LOCALE_BES_11 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|tÉchange de traits raciaux des elfes de sang -"
#define LOCALE_BES_12 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|tRassenwechsel der Blutelfen -"
#define LOCALE_BES_13 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|t血精靈種族特質交換 -"
#define LOCALE_BES_14 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|t血精靈種族特質交換 -"
#define LOCALE_BES_15 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|tIntercambio de rasgos raciales de elfos de sangre -"
#define LOCALE_BES_16 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|tIntercambio de rasgos raciales de elfos de sangre -"
#define LOCALE_BES_17 "|TInterface\\icons\\Achievement_Character_Bloodelf_Male:16:16:-17:0|tОбмен расовой особенностью эльфов крови -"

// female icons
#define LOCALE_DRS_0 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|tDraenei"
#define LOCALE_DRS_1 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|t드레나이 인종 특성 스왑 -"
#define LOCALE_DRS_2 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|tÉchange de traits raciaux draeneï -"
#define LOCALE_DRS_3 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|tDraenei Rasseneigenschaftstausch -"
#define LOCALE_DRS_4 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|t德萊尼人種特質交換 -"
#define LOCALE_DRS_5 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|t德萊尼人種特質交換 -"
#define LOCALE_DRS_6 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|tCambio de rasgo racial Draenei -"
#define LOCALE_DRS_7 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|tCambio de rasgo racial Draenei -"
#define LOCALE_DRS_8 "|TInterface\\icons\\Achievement_Character_Draenei_Female:16:16:-17:0|tОбмен расовыми особенностями дренеев -"

// male icons
#define LOCALE_DRS_9 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|tDraenei"
#define LOCALE_DRS_10 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|t드레나이 인종 특성 스왑 -"
#define LOCALE_DRS_11 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|tÉchange de traits raciaux draeneï -"
#define LOCALE_DRS_12 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|tDraenei Rasseneigenschaftstausch -"
#define LOCALE_DRS_13 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|t德萊尼人種特質交換 -"
#define LOCALE_DRS_14 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|t德萊尼人種特質交換 -"
#define LOCALE_DRS_15 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|tCambio de rasgo racial Draenei -"
#define LOCALE_DRS_16 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|tCambio de rasgo racial Draenei -"
#define LOCALE_DRS_17 "|TInterface\\icons\\Achievement_Character_Draenei_Male:16:16:-17:0|tОбмен расовыми особенностями дренеев -"

// female icons
#define LOCALE_DWS_0 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|tDwarf"
#define LOCALE_DWS_1 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|t드워프 종족 특성 전환 -"
#define LOCALE_DWS_2 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|tÉchange de traits raciaux nains -"
#define LOCALE_DWS_3 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|tTausch der Rasseneigenschaften der Zwerge -"
#define LOCALE_DWS_4 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|t矮人種族特質交換 -"
#define LOCALE_DWS_5 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|t矮人種族特質交換 -"
#define LOCALE_DWS_6 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|tIntercambio de rasgos raciales enanos -"
#define LOCALE_DWS_7 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|tIntercambio de rasgos raciales enanos -"
#define LOCALE_DWS_8 "|TInterface\\icons\\Achievement_Character_Dwarf_Female:16:16:-17:0|tОбмен расовыми особенностями гномов -"

// male icons
#define LOCALE_DWS_9 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|tDwarf"
#define LOCALE_DWS_10 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|t드워프 종족 특성 전환 -"
#define LOCALE_DWS_11 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|tÉchange de traits raciaux nains -"
#define LOCALE_DWS_12 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|tTausch der Rasseneigenschaften der Zwerge -"
#define LOCALE_DWS_13 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|t矮人種族特質交換 -"
#define LOCALE_DWS_14 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|t矮人種族特質交換 -"
#define LOCALE_DWS_15 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|tIntercambio de rasgos raciales enanos -"
#define LOCALE_DWS_16 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|tIntercambio de rasgos raciales enanos -"
#define LOCALE_DWS_17 "|TInterface\\icons\\Achievement_Character_Dwarf_Male:16:16:-17:0|tОбмен расовыми особенностями гномов -"

// female icons
#define LOCALE_GNS_0 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|tGnome"
#define LOCALE_GNS_1 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|t그놈 인종 특성 스왑 -"
#define LOCALE_GNS_2 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|tÉchange de traits raciaux de gnome -"
#define LOCALE_GNS_3 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|tTausch der Rasseneigenschaft Gnom -"
#define LOCALE_GNS_4 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|t侏儒種族特質交換 -"
#define LOCALE_GNS_5 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|t侏儒種族特質交換 -"
#define LOCALE_GNS_6 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|tCambio de rasgo racial de gnomo -"
#define LOCALE_GNS_7 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|tCambio de rasgo racial de gnomo -"
#define LOCALE_GNS_8 "|TInterface\\icons\\Achievement_Character_Gnome_Female:16:16:-17:0|tСмена расовой особенности гномов -"

// male icons
#define LOCALE_GNS_9 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|tGnome"
#define LOCALE_GNS_10 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|t그놈 인종 특성 스왑 -"
#define LOCALE_GNS_11 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|tÉchange de traits raciaux de gnome -"
#define LOCALE_GNS_12 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|tTausch der Rasseneigenschaft Gnom -"
#define LOCALE_GNS_13 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|t侏儒種族特質交換 -"
#define LOCALE_GNS_14 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|t侏儒種族特質交換 -"
#define LOCALE_GNS_15 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|tCambio de rasgo racial de gnomo -"
#define LOCALE_GNS_16 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|tCambio de rasgo racial de gnomo -"
#define LOCALE_GNS_17 "|TInterface\\icons\\Achievement_Character_Gnome_Male:16:16:-17:0|tСмена расовой особенности гномов -"

// female icons
#define LOCALE_HUS_0 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|tHuman"
#define LOCALE_HUS_1 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|t인간 인종 특성 교환 -"
#define LOCALE_HUS_2 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|tÉchange de traits raciaux humains -"
#define LOCALE_HUS_3 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|tAustausch von menschlichen Rassenmerkmalen -"
#define LOCALE_HUS_4 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|t人類種族特質交換 -"
#define LOCALE_HUS_5 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|t人類種族特質交換 -"
#define LOCALE_HUS_6 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|tIntercambio de rasgos raciales humanos -"
#define LOCALE_HUS_7 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|tIntercambio de rasgos raciales humanos -"
#define LOCALE_HUS_8 "|TInterface\\icons\\Achievement_Character_Human_Female:16:16:-17:0|tОбмен расовыми особенностями человека -"

// male icons
#define LOCALE_HUS_9 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|tHuman"
#define LOCALE_HUS_10 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|t인간 인종 특성 교환 -"
#define LOCALE_HUS_11 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|tÉchange de traits raciaux humains -"
#define LOCALE_HUS_12 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|tAustausch von menschlichen Rassenmerkmalen -"
#define LOCALE_HUS_13 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|t人類種族特質交換 -"
#define LOCALE_HUS_14 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|t人類種族特質交換 -"
#define LOCALE_HUS_15 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|tIntercambio de rasgos raciales humanos -"
#define LOCALE_HUS_16 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|tIntercambio de rasgos raciales humanos -"
#define LOCALE_HUS_17 "|TInterface\\icons\\Achievement_Character_Human_Male:16:16:-17:0|tОбмен расовыми особенностями человека -"

// female icons
#define LOCALE_NES_0 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|tNight Elf"
#define LOCALE_NES_1 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|t나이트 엘프 인종 특성 스왑 -"
#define LOCALE_NES_2 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|tÉchange de traits raciaux des elfes de la nuit -"
#define LOCALE_NES_3 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|tTausch der Nachtelfen-Rasseneigenschaft -"
#define LOCALE_NES_4 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|t暗夜精靈種族特質交換 -"
#define LOCALE_NES_5 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|t暗夜精靈種族特質交換 -"
#define LOCALE_NES_6 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|tCambio de rasgo racial elfo de la noche -"
#define LOCALE_NES_7 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|tCambio de rasgo racial elfo de la noche -"
#define LOCALE_NES_8 "|TInterface\\icons\\Achievement_Character_Nightelf_Female:16:16:-17:0|tОбмен расовыми особенностями ночных эльфов -"

// male icons
#define LOCALE_NES_9 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|tNight Elf"
#define LOCALE_NES_10 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|t나이트 엘프 인종 특성 스왑 -"
#define LOCALE_NES_11 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|tÉchange de traits raciaux des elfes de la nuit -"
#define LOCALE_NES_12 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|tTausch der Nachtelfen-Rasseneigenschaft -"
#define LOCALE_NES_13 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|t暗夜精靈種族特質交換 -"
#define LOCALE_NES_14 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|t暗夜精靈種族特質交換 -"
#define LOCALE_NES_15 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|tCambio de rasgo racial elfo de la noche -"
#define LOCALE_NES_16 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|tCambio de rasgo racial elfo de la noche -"
#define LOCALE_NES_17 "|TInterface\\icons\\Achievement_Character_Nightelf_Male:16:16:-17:0|tОбмен расовыми особенностями ночных эльфов -"

// female icons
#define LOCALE_ORC_0 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|tOrc"
#define LOCALE_ORC_1 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|t오크 종족 특성 교환 -"
#define LOCALE_ORC_2 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|tÉchange de traits raciaux orques -"
#define LOCALE_ORC_3 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|tAustausch der Ork-Rassenmerkmale -"
#define LOCALE_ORC_4 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|t獸人種族特質交換 -"
#define LOCALE_ORC_5 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|t獸人種族特質交換 -"
#define LOCALE_ORC_6 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|tIntercambio de rasgos raciales de orcos -"
#define LOCALE_ORC_7 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|tIntercambio de rasgos raciales de orcos -"
#define LOCALE_ORC_8 "|TInterface\\icons\\Achievement_Character_Orc_Female:16:16:-17:0|tСмена расовой особенности орков -"

// male icons
#define LOCALE_ORC_9 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|tOrc"
#define LOCALE_ORC_10 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|t오크 종족 특성 교환 -"
#define LOCALE_ORC_11 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|tÉchange de traits raciaux orques -"
#define LOCALE_ORC_12 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|tAustausch der Ork-Rassenmerkmale -"
#define LOCALE_ORC_13 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|t獸人種族特質交換 -"
#define LOCALE_ORC_14 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|t獸人種族特質交換 -"
#define LOCALE_ORC_15 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|tIntercambio de rasgos raciales de orcos -"
#define LOCALE_ORC_16 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|tIntercambio de rasgos raciales de orcos -"
#define LOCALE_ORC_17 "|TInterface\\icons\\Achievement_Character_Orc_Male:16:16:-17:0|tСмена расовой особенности орков -"

// female icons
#define LOCALE_TUR_0 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|tTauren"
#define LOCALE_TUR_1 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|t타우렌 인종 특성 교환 -"
#define LOCALE_TUR_2 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|tÉchange de traits raciaux Tauren -"
#define LOCALE_TUR_3 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|tTauren Rasseneigenschaftstausch -"
#define LOCALE_TUR_4 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|t牛頭人種族特質交換 -"
#define LOCALE_TUR_5 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|t牛頭人種族特質交換 -"
#define LOCALE_TUR_6 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|tIntercambio de rasgos raciales tauren -"
#define LOCALE_TUR_7 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|tIntercambio de rasgos raciales tauren -"
#define LOCALE_TUR_8 "|TInterface\\icons\\Achievement_Character_Tauren_Female:16:16:-17:0|tОбмен расовыми особенностями тауренов -"

// male icons
#define LOCALE_TUR_9 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|tTauren"
#define LOCALE_TUR_10 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|t타우렌 인종 특성 교환 -"
#define LOCALE_TUR_11 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|tÉchange de traits raciaux Tauren -"
#define LOCALE_TUR_12 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|tTauren Rasseneigenschaftstausch -"
#define LOCALE_TUR_13 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|t牛頭人種族特質交換 -"
#define LOCALE_TUR_14 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|t牛頭人種族特質交換 -"
#define LOCALE_TUR_15 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|tIntercambio de rasgos raciales tauren -"
#define LOCALE_TUR_16 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|tIntercambio de rasgos raciales tauren -"
#define LOCALE_TUR_17 "|TInterface\\icons\\Achievement_Character_Tauren_Male:16:16:-17:0|tОбмен расовыми особенностями тауренов -"

// female icons
#define LOCALE_TRL_0 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|tTroll"
#define LOCALE_TRL_1 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|t트롤 인종 특성 교환 -"
#define LOCALE_TRL_2 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|tÉchange de traits raciaux de troll -"
#define LOCALE_TRL_3 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|tTroll-Rasseneigenschaftstausch -"
#define LOCALE_TRL_4 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|t巨魔種族特質交換 -"
#define LOCALE_TRL_5 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|t巨魔種族特質交換 -"
#define LOCALE_TRL_6 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|tCambio de rasgo racial de trol -"
#define LOCALE_TRL_7 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|tCambio de rasgo racial de trol -"
#define LOCALE_TRL_8 "|TInterface\\icons\\Achievement_Character_Troll_Female:16:16:-17:0|tОбмен расовой особенности троллей -"

// male icons
#define LOCALE_TRL_9 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|tTroll"
#define LOCALE_TRL_10 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|t트롤 인종 특성 교환 -"
#define LOCALE_TRL_11 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|tÉchange de traits raciaux de troll -"
#define LOCALE_TRL_12 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|tTroll-Rasseneigenschaftstausch -"
#define LOCALE_TRL_13 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|t巨魔種族特質交換 -"
#define LOCALE_TRL_14 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|t巨魔種族特質交換 -"
#define LOCALE_TRL_15 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|tCambio de rasgo racial de trol -"
#define LOCALE_TRL_16 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|tCambio de rasgo racial de trol -"
#define LOCALE_TRL_17 "|TInterface\\icons\\Achievement_Character_Troll_Male:16:16:-17:0|tОбмен расовой особенности троллей -"

// female icons
#define LOCALE_UND_0 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|tUndead"
#define LOCALE_UND_1 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|t언데드 인종 특성 스왑 -"
#define LOCALE_UND_2 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|tÉchange de traits raciaux morts-vivants -"
#define LOCALE_UND_3 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|tUntoter Rassenmerkmalentausch -"
#define LOCALE_UND_4 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|t亡靈種族特質交換 -"
#define LOCALE_UND_5 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|t亡靈種族特質交換 -"
#define LOCALE_UND_6 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|tIntercambio de rasgos raciales no muertos -"
#define LOCALE_UND_7 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|tIntercambio de rasgos raciales no muertos -"
#define LOCALE_UND_8 "|TInterface\\icons\\Achievement_Character_Undead_Female:16:16:-17:0|tСмена расовой особенности нежити -"

// male icons
#define LOCALE_UND_9 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|tUndead"
#define LOCALE_UND_10 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|t언데드 인종 특성 스왑 -"
#define LOCALE_UND_11 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|tÉchange de traits raciaux morts-vivants -"
#define LOCALE_UND_12 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|tUntoter Rassenmerkmalentausch -"
#define LOCALE_UND_13 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|t亡靈種族特質交換 -"
#define LOCALE_UND_14 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|t亡靈種族特質交換 -"
#define LOCALE_UND_15 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|tIntercambio de rasgos raciales no muertos -"
#define LOCALE_UND_16 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|tIntercambio de rasgos raciales no muertos -"
#define LOCALE_UND_17 "|TInterface\\icons\\Achievement_Character_Undead_Male:16:16:-17:0|tСмена расовой особенности нежити -"

class Azerothcore_Race_Trait_announce : public PlayerScript
{
public:
    Azerothcore_Race_Trait_announce() : PlayerScript("Azerothcore_Race_Trait_announce", {
        PLAYERHOOK_ON_LOGIN
    }) { }

    void OnPlayerLogin(Player* Player)
    {
        if (sConfigMgr->GetOption<bool>("Azerothcore.Racial.Trait.Swap.Announce.enable", true))
            ChatHandler(Player->GetSession()).SendSysMessage("This server is running the |cff4CFF00Azerothcore Racial Trait Swap NPC |rmodule.");
    }
};

namespace
{
    // The spell's name in the player's client language, else English, else its ID.
    std::string RacialSpellName(uint32 spellId, LocaleConstant locale)
    {
        if (SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId))
        {
            char const* name = info->SpellName[locale];
            if (!name || !*name)
                name = info->SpellName[LOCALE_enUS];
            if (name && *name)
                return name;
        }

        return "spell " + std::to_string(spellId);
    }

    // An icon drawn at 16 px exactly over the option's own 16 px gossip icon (the stock icon sits at x 3, the label starts at x 20), as Character Services covers it with a larger one.
    std::string ShiftedIcon(std::string const& path)
    {
        return path.empty() ? std::string() : "|T" + path + ":16:16:-17:0|t ";
    }

    // A racial race page: the commit row first (gold wheel; "You already have these racial traits." on a chat bubble when the
    // character already has them), then one chat line per racial the character would gain (dark green) or lose (dark red) for its
    // class, each with the racial's spellbook icon; the lines re-open the page (pageAction), so clicking them changes nothing.
    // The sets are the ones TofuRacials enforces at login.
    void AddSwapPreview(Player* player, uint8 race, uint32 pageAction, uint32 commitAction, char const* commitText)
    {
        uint8 const current = TofuRacials::CurrentRacialRace(player);
        if (current == race)
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "You already have these racial traits.", GOSSIP_SENDER_MAIN, pageAction);
            return;
        }

        AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, commitText, GOSSIP_SENDER_MAIN, commitAction);

        std::vector<uint32> const now = TofuRacials::RacialsFor(current, player->getClass());
        std::vector<uint32> const next = TofuRacials::RacialsFor(race, player->getClass());
        LocaleConstant const locale = player->GetSession()->GetSessionDbcLocale();

        // Variants of one racial share a name (only one fits the class, but keep each name once).
        auto addLines = [&](std::vector<uint32> const& from, std::vector<uint32> const& other, char const* prefix)
        {
            std::vector<std::string> shown;
            for (uint32 spellId : from)
            {
                if (std::find(other.begin(), other.end(), spellId) != other.end())
                    continue;

                std::string const name = RacialSpellName(spellId, locale);
                if (std::find(shown.begin(), shown.end(), name) != shown.end())
                    continue;

                shown.push_back(name);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, ShiftedIcon(TofuRacials::SpellIconPath(spellId)) + prefix + name, GOSSIP_SENDER_MAIN, pageAction);
            }
        };

        addLines(next, now, "|cff006400Gain:|r ");
        addLines(now, next, "|cff8b0000Lose:|r ");
    }

    constexpr uint32 ACTION_GREETING = 12;
    constexpr uint32 ACTION_RACIAL_LIST = 11;
    constexpr uint32 ACTION_STAT_LIST = 13;
    constexpr uint32 ACTION_STAT_PAGE = 1300;   // + race
    constexpr uint32 ACTION_STAT_COMMIT = 1400; // + race
    constexpr uint32 ACTION_PATH = 14;

    constexpr uint32 TOFU_TEXT_PATH = 900090;
    constexpr uint32 TOFU_TEXT_PATH_EVALUATION = 900091;

    // Swirl's advisor pages: Back returns to the domain choice; retraining opens her own race lists.
    TofuPathAdvisor::Voice const SWIRL_VOICE = { TOFU_TEXT_PATH_EVALUATION, ACTION_PATH, ACTION_STAT_LIST, ACTION_RACIAL_LIST };

    // Client-only text IDs: the page text names the character's current race, so SendNpcText pushes it before each menu. They must have no npc_text row.
    constexpr uint32 TOFU_TEXT_RACIAL_LIST = 900087;
    constexpr uint32 TOFU_TEXT_STAT_LIST = 900088;
    constexpr char const* RACIAL_LIST_TEXT = "Every people passes its gifts to those raised in its ways. Choose the culture whose traditions you will carry, and its racial traits become yours. Your form and your homeland stay as they are.$B$BCurrent traits: ";
    constexpr char const* STAT_LIST_TEXT = "A body is shaped by how it is trained. Train as the Tauren do and you grow as strong as one; train as the Gnomes do and your mind grows as quick. Choose whose training you will follow. Your form and your racial traits stay as they are.$B$BCurrent base attributes: ";
    constexpr uint32 TOFU_TEXT_STAT_PAGE = 900089;

    // Swirl's race lists, in menu order.
    constexpr uint8 TOFU_MENU_RACES[] = { RACE_BLOODELF, RACE_DRAENEI, RACE_DWARF, RACE_GNOME, RACE_HUMAN, RACE_NIGHTELF, RACE_ORC, RACE_TAUREN, RACE_TROLL, RACE_UNDEAD_PLAYER };

    bool IsMenuRace(uint32 race)
    {
        return std::find(std::begin(TOFU_MENU_RACES), std::end(TOFU_MENU_RACES), race) != std::end(TOFU_MENU_RACES);
    }

    char const* RaceName(uint8 race)
    {
        switch (race)
        {
            case RACE_HUMAN:         return "Human";
            case RACE_ORC:           return "Orc";
            case RACE_DWARF:         return "Dwarf";
            case RACE_NIGHTELF:      return "Night Elf";
            case RACE_UNDEAD_PLAYER: return "Undead";
            case RACE_TAUREN:        return "Tauren";
            case RACE_GNOME:         return "Gnome";
            case RACE_TROLL:         return "Troll";
            case RACE_BLOODELF:      return "Blood Elf";
            case RACE_DRAENEI:       return "Draenei";
            default:                 return "Unknown";
        }
    }

    // The racial race page action of a race (the upstream numbering).
    uint32 RacialPageAction(uint8 race)
    {
        switch (race)
        {
            case RACE_BLOODELF:      return 1;
            case RACE_DRAENEI:       return 2;
            case RACE_DWARF:         return 3;
            case RACE_GNOME:         return 4;
            case RACE_HUMAN:         return 5;
            case RACE_NIGHTELF:      return 6;
            case RACE_ORC:           return 7;
            case RACE_TAUREN:        return 8;
            case RACE_TROLL:         return 9;
            case RACE_UNDEAD_PLAYER: return 10;
            default:                 return ACTION_RACIAL_LIST;
        }
    }

    // Overwrites the client's cached copy of textId with the given text (same packet layout as WorldSession::HandleNpcTextQueryOpcode).
    void SendNpcText(Player* player, uint32 textId, std::string const& text)
    {
        WorldPacket data(SMSG_NPC_TEXT_UPDATE, 100 + text.size() * 2 * MAX_GOSSIP_TEXT_OPTIONS);
        data << textId;
        for (uint8 i = 0; i < MAX_GOSSIP_TEXT_OPTIONS; ++i)
        {
            data << float(i == 0 ? 1.0f : 0.0f); // probability: always the first variant
            data << text;                        // male text
            data << text;                        // female text
            data << uint32(0);                   // language: universal
            for (uint8 j = 0; j < MAX_GOSSIP_TEXT_EMOTES; ++j)
            {
                data << uint32(0); // emote delay
                data << uint32(0); // emote
            }
        }
        player->GetSession()->SendPacket(&data);
    }

    std::string Signed(int32 value)
    {
        return (value > 0 ? "+" : "") + std::to_string(value);
    }

    // A race's people in the base attribute commit line ("the training of the Blood Elves").
    char const* RacePlural(uint8 race)
    {
        switch (race)
        {
            case RACE_HUMAN:         return "Humans";
            case RACE_ORC:           return "Orcs";
            case RACE_DWARF:         return "Dwarves";
            case RACE_NIGHTELF:      return "Night Elves";
            case RACE_UNDEAD_PLAYER: return "Forsaken";
            case RACE_TAUREN:        return "Tauren";
            case RACE_GNOME:         return "Gnomes";
            case RACE_TROLL:         return "Trolls";
            case RACE_BLOODELF:      return "Blood Elves";
            case RACE_DRAENEI:       return "Draenei";
            default:                 return "Unknown";
        }
    }

    // A base attribute race page: the commit row first (gold wheel; when the character already trains as this race, a chat line instead),
    // then one chat line per base attribute with the stat's scroll buff icon and its race modifier now and after (green up, red down,
    // default color unchanged). The chat lines re-open the same page, so clicking them changes nothing.
    void AddStatPreview(Player* player, uint8 race, uint32 pageAction, uint32 commitAction)
    {
        static char const* const statNames[MAX_STATS] = { "Strength", "Agility", "Stamina", "Intellect", "Spirit" };
        // Icons of the Scroll of <stat> VIII buffs (spells 58449, 58451, 48102, 48100, 48104).
        static char const* const statIcons[MAX_STATS] = { "Spell_Nature_Strength", "Spell_Holy_BlessingOfAgility", "Spell_Nature_UnyeildingStamina", "Spell_Holy_MagicalSentry", "Spell_Shadow_BurningSpirit" };

        uint8 const current = TofuRacials::CurrentStatRace(player);
        if (current == race)
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, std::string("You already train as the ") + RacePlural(race) + ".", GOSSIP_SENDER_MAIN, pageAction);
        else
            AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, std::string("I commit to the training of the ") + RacePlural(race) + ".", GOSSIP_SENDER_MAIN, commitAction);

        for (uint8 i = STAT_STRENGTH; i < MAX_STATS; ++i)
        {
            int32 const now = TofuRacials::RaceStatModifier(current, i);
            int32 const next = TofuRacials::RaceStatModifier(race, i);
            std::string line = std::string(statNames[i]) + ": " + Signed(now) + " to " + Signed(next);
            if (next > now)
                line = "|cff006400" + line + "|r";
            else if (next < now)
                line = "|cff8b0000" + line + "|r";
            line = ShiftedIcon(std::string("Interface\\Icons\\") + statIcons[i]) + line;
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, line, GOSSIP_SENDER_MAIN, pageAction);
        }
    }
}

class npc_race_trait_swap : public CreatureScript
{
public:
    npc_race_trait_swap() : CreatureScript("npc_race_trait_swap") { }

    // The greeting page offers the two swaps (action 12, also the target of the race lists' Back option).
    bool OnGossipHello(Player* player, Creature* creature) override
    {
        ClearGossipMenuFor(player);
        return OnGossipSelect(player, creature, 0, ACTION_GREETING);
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 gossipListId) override
    {
        if (sender == TofuPathAdvisor::GOSSIP_SENDER_ADVISOR)
            return TofuPathAdvisor::HandleSelect(player, creature, gossipListId, SWIRL_VOICE);

        int32 const RTS1 = sConfigMgr->GetOption<int32>("Racial.Traits.Swap.Gold", 100);

        char const* localizedBack = {};
        char const* localizedGold = {};
        char const* localizedBES = {};
        char const* localizedDRS = {};
        char const* localizedDWS = {};
        char const* localizedGNS = {};
        char const* localizedHUS = {};
        char const* localizedNES = {};
        char const* localizedORC = {};
        char const* localizedTUR = {};
        char const* localizedTRL = {};
        char const* localizedUND = {};

        switch (player->GetSession()->GetSessionDbcLocale())
        {
            case LOCALE_koKR:
                localizedBack = LOCALE_BACK_1;
                localizedGold = LOCALE_GOLD_1;
                break;
            case LOCALE_frFR:
                localizedBack = LOCALE_BACK_2;
                localizedGold = LOCALE_GOLD_2;
                break;
            case LOCALE_deDE:
                localizedBack = LOCALE_BACK_3;
                localizedGold = LOCALE_GOLD_3;
                break;
            case LOCALE_zhCN:
                localizedBack = LOCALE_BACK_4;
                localizedGold = LOCALE_GOLD_4;
                break;
            case LOCALE_zhTW:
                localizedBack = LOCALE_BACK_5;
                localizedGold = LOCALE_GOLD_5;
                break;
            case LOCALE_esES:
                localizedBack = LOCALE_BACK_6;
                localizedGold = LOCALE_GOLD_6;
                break;
            case LOCALE_esMX:
                localizedBack = LOCALE_BACK_7;
                localizedGold = LOCALE_GOLD_7;
                break;
            case LOCALE_ruRU:
                localizedBack = LOCALE_BACK_8;
                localizedGold = LOCALE_GOLD_8;
                break;
            case LOCALE_enUS:
            default:
                localizedBack = LOCALE_BACK_0;
                localizedGold = LOCALE_GOLD_0;
        }

        // Use the character's own gender: a shapeshift or morph sets the display gender (UNIT_FIELD_BYTES_0) from the model, which can be GENDER_NONE and left every label null (crash in tree form, 2026-11-23).
        uint8 const nativeGender = player->GetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER);

        if (nativeGender == GENDER_FEMALE)
        {
            switch (player->GetSession()->GetSessionDbcLocale())
            {
                case LOCALE_koKR:
                    localizedBES = LOCALE_BES_1;
                    localizedDRS = LOCALE_DRS_1;
                    localizedDWS = LOCALE_DWS_1;
                    localizedGNS = LOCALE_GNS_1;
                    localizedHUS = LOCALE_HUS_1;
                    localizedNES = LOCALE_NES_1;
                    localizedORC = LOCALE_ORC_1;
                    localizedTUR = LOCALE_TUR_1;
                    localizedTRL = LOCALE_TRL_1;
                    localizedUND = LOCALE_UND_1;
                    break;
                case LOCALE_frFR:
                    localizedBES = LOCALE_BES_2;
                    localizedDRS = LOCALE_DRS_2;
                    localizedDWS = LOCALE_DWS_2;
                    localizedGNS = LOCALE_GNS_2;
                    localizedHUS = LOCALE_HUS_2;
                    localizedNES = LOCALE_NES_2;
                    localizedORC = LOCALE_ORC_2;
                    localizedTUR = LOCALE_TUR_2;
                    localizedTRL = LOCALE_TRL_2;
                    localizedUND = LOCALE_UND_2;
                    break;
                case LOCALE_deDE:
                    localizedBES = LOCALE_BES_3;
                    localizedDRS = LOCALE_DRS_3;
                    localizedDWS = LOCALE_DWS_3;
                    localizedGNS = LOCALE_GNS_3;
                    localizedHUS = LOCALE_HUS_3;
                    localizedNES = LOCALE_NES_3;
                    localizedORC = LOCALE_ORC_3;
                    localizedTUR = LOCALE_TUR_3;
                    localizedTRL = LOCALE_TRL_3;
                    localizedUND = LOCALE_UND_3;
                    break;
                case LOCALE_zhCN:
                    localizedBES = LOCALE_BES_4;
                    localizedDRS = LOCALE_DRS_4;
                    localizedDWS = LOCALE_DWS_4;
                    localizedGNS = LOCALE_GNS_4;
                    localizedHUS = LOCALE_HUS_4;
                    localizedNES = LOCALE_NES_4;
                    localizedORC = LOCALE_ORC_4;
                    localizedTUR = LOCALE_TUR_4;
                    localizedTRL = LOCALE_TRL_4;
                    localizedUND = LOCALE_UND_4;
                    break;
                case LOCALE_zhTW:
                    localizedBES = LOCALE_BES_5;
                    localizedDRS = LOCALE_DRS_5;
                    localizedDWS = LOCALE_DWS_5;
                    localizedGNS = LOCALE_GNS_5;
                    localizedHUS = LOCALE_HUS_5;
                    localizedNES = LOCALE_NES_5;
                    localizedORC = LOCALE_ORC_5;
                    localizedTUR = LOCALE_TUR_5;
                    localizedTRL = LOCALE_TRL_5;
                    localizedUND = LOCALE_UND_5;
                    break;
                case LOCALE_esES:
                    localizedBES = LOCALE_BES_6;
                    localizedDRS = LOCALE_DRS_6;
                    localizedDWS = LOCALE_DWS_6;
                    localizedGNS = LOCALE_GNS_6;
                    localizedHUS = LOCALE_HUS_6;
                    localizedNES = LOCALE_NES_6;
                    localizedORC = LOCALE_ORC_6;
                    localizedTUR = LOCALE_TUR_6;
                    localizedTRL = LOCALE_TRL_6;
                    localizedUND = LOCALE_UND_6;
                    break;
                case LOCALE_esMX:
                    localizedBES = LOCALE_BES_7;
                    localizedDRS = LOCALE_DRS_7;
                    localizedDWS = LOCALE_DWS_7;
                    localizedGNS = LOCALE_GNS_7;
                    localizedHUS = LOCALE_HUS_7;
                    localizedNES = LOCALE_NES_7;
                    localizedORC = LOCALE_ORC_7;
                    localizedTUR = LOCALE_TUR_7;
                    localizedTRL = LOCALE_TRL_7;
                    localizedUND = LOCALE_UND_7;
                    break;
                case LOCALE_ruRU:
                    localizedBES = LOCALE_BES_8;
                    localizedDRS = LOCALE_DRS_8;
                    localizedDWS = LOCALE_DWS_8;
                    localizedGNS = LOCALE_GNS_8;
                    localizedHUS = LOCALE_HUS_8;
                    localizedNES = LOCALE_NES_8;
                    localizedORC = LOCALE_ORC_8;
                    localizedTUR = LOCALE_TUR_8;
                    localizedTRL = LOCALE_TRL_8;
                    localizedUND = LOCALE_UND_8;
                    break;
                case LOCALE_enUS:
                default:
                    localizedBES = LOCALE_BES_0;
                    localizedDRS = LOCALE_DRS_0;
                    localizedDWS = LOCALE_DWS_0;
                    localizedGNS = LOCALE_GNS_0;
                    localizedHUS = LOCALE_HUS_0;
                    localizedNES = LOCALE_NES_0;
                    localizedORC = LOCALE_ORC_0;
                    localizedTUR = LOCALE_TUR_0;
                    localizedTRL = LOCALE_TRL_0;
                    localizedUND = LOCALE_UND_0;
            }
        }
        else // GENDER_MALE, and the fallback so the labels are never null
        {
            switch (player->GetSession()->GetSessionDbcLocale())
            {
                case LOCALE_koKR:
                    localizedBES = LOCALE_BES_10;
                    localizedDRS = LOCALE_DRS_10;
                    localizedDWS = LOCALE_DWS_10;
                    localizedGNS = LOCALE_GNS_10;
                    localizedHUS = LOCALE_HUS_10;
                    localizedNES = LOCALE_NES_10;
                    localizedORC = LOCALE_ORC_10;
                    localizedTUR = LOCALE_TUR_10;
                    localizedTRL = LOCALE_TRL_10;
                    localizedUND = LOCALE_UND_10;
                    break;
                case LOCALE_frFR:
                    localizedBES = LOCALE_BES_11;
                    localizedDRS = LOCALE_DRS_11;
                    localizedDWS = LOCALE_DWS_11;
                    localizedGNS = LOCALE_GNS_11;
                    localizedHUS = LOCALE_HUS_11;
                    localizedNES = LOCALE_NES_11;
                    localizedORC = LOCALE_ORC_11;
                    localizedTUR = LOCALE_TUR_11;
                    localizedTRL = LOCALE_TRL_11;
                    localizedUND = LOCALE_UND_11;
                    break;
                case LOCALE_deDE:
                    localizedBES = LOCALE_BES_12;
                    localizedDRS = LOCALE_DRS_12;
                    localizedDWS = LOCALE_DWS_12;
                    localizedGNS = LOCALE_GNS_12;
                    localizedHUS = LOCALE_HUS_12;
                    localizedNES = LOCALE_NES_12;
                    localizedORC = LOCALE_ORC_12;
                    localizedTUR = LOCALE_TUR_12;
                    localizedTRL = LOCALE_TRL_12;
                    localizedUND = LOCALE_UND_12;
                    break;
                case LOCALE_zhCN:
                    localizedBES = LOCALE_BES_13;
                    localizedDRS = LOCALE_DRS_13;
                    localizedDWS = LOCALE_DWS_13;
                    localizedGNS = LOCALE_GNS_13;
                    localizedHUS = LOCALE_HUS_13;
                    localizedNES = LOCALE_NES_13;
                    localizedORC = LOCALE_ORC_13;
                    localizedTUR = LOCALE_TUR_13;
                    localizedTRL = LOCALE_TRL_13;
                    localizedUND = LOCALE_UND_13;
                    break;
                case LOCALE_zhTW:
                    localizedBES = LOCALE_BES_14;
                    localizedDRS = LOCALE_DRS_14;
                    localizedDWS = LOCALE_DWS_14;
                    localizedGNS = LOCALE_GNS_14;
                    localizedHUS = LOCALE_HUS_14;
                    localizedNES = LOCALE_NES_14;
                    localizedORC = LOCALE_ORC_14;
                    localizedTUR = LOCALE_TUR_14;
                    localizedTRL = LOCALE_TRL_14;
                    localizedUND = LOCALE_UND_14;
                    break;
                case LOCALE_esES:
                    localizedBES = LOCALE_BES_15;
                    localizedDRS = LOCALE_DRS_15;
                    localizedDWS = LOCALE_DWS_15;
                    localizedGNS = LOCALE_GNS_15;
                    localizedHUS = LOCALE_HUS_15;
                    localizedNES = LOCALE_NES_15;
                    localizedORC = LOCALE_ORC_15;
                    localizedTUR = LOCALE_TUR_15;
                    localizedTRL = LOCALE_TRL_15;
                    localizedUND = LOCALE_UND_15;
                    break;
                case LOCALE_esMX:
                    localizedBES = LOCALE_BES_16;
                    localizedDRS = LOCALE_DRS_16;
                    localizedDWS = LOCALE_DWS_16;
                    localizedGNS = LOCALE_GNS_16;
                    localizedHUS = LOCALE_HUS_16;
                    localizedNES = LOCALE_NES_16;
                    localizedORC = LOCALE_ORC_16;
                    localizedTUR = LOCALE_TUR_16;
                    localizedTRL = LOCALE_TRL_16;
                    localizedUND = LOCALE_UND_16;
                    break;
                case LOCALE_ruRU:
                    localizedBES = LOCALE_BES_17;
                    localizedDRS = LOCALE_DRS_17;
                    localizedDWS = LOCALE_DWS_17;
                    localizedGNS = LOCALE_GNS_17;
                    localizedHUS = LOCALE_HUS_17;
                    localizedNES = LOCALE_NES_17;
                    localizedORC = LOCALE_ORC_17;
                    localizedTUR = LOCALE_TUR_17;
                    localizedTRL = LOCALE_TRL_17;
                    localizedUND = LOCALE_UND_17;
                    break;
                case LOCALE_enUS:
                default:
                    localizedBES = LOCALE_BES_9;
                    localizedDRS = LOCALE_DRS_9;
                    localizedDWS = LOCALE_DWS_9;
                    localizedGNS = LOCALE_GNS_9;
                    localizedHUS = LOCALE_HUS_9;
                    localizedNES = LOCALE_NES_9;
                    localizedORC = LOCALE_ORC_9;
                    localizedTUR = LOCALE_TUR_9;
                    localizedTRL = LOCALE_TRL_9;
                    localizedUND = LOCALE_UND_9;
            }
        }

        std::ostringstream messageBE;
        messageBE << localizedBES;
        if (RTS1 > 0)
            messageBE << " - " << RTS1 << localizedGold;
        std::ostringstream messageDR;
        messageDR << localizedDRS;
        if (RTS1 > 0)
            messageDR << " - " << RTS1 << localizedGold;
        std::ostringstream messageDW;
        messageDW << localizedDWS;
        if (RTS1 > 0)
            messageDW << " - " << RTS1 << localizedGold;
        std::ostringstream messageGN;
        messageGN << localizedGNS;
        if (RTS1 > 0)
            messageGN << " - " << RTS1 << localizedGold;
        std::ostringstream messageHU;
        messageHU << localizedHUS;
        if (RTS1 > 0)
            messageHU << " - " << RTS1 << localizedGold;
        std::ostringstream messageNE;
        messageNE << localizedNES;
        if (RTS1 > 0)
            messageNE << " - " << RTS1 << localizedGold;
        std::ostringstream messageOR;
        messageOR << localizedORC;
        if (RTS1 > 0)
            messageOR << " - " << RTS1 << localizedGold;
        std::ostringstream messageTA;
        messageTA << localizedTUR;
        if (RTS1 > 0)
            messageTA << " - " << RTS1 << localizedGold;
        std::ostringstream messageTR;
        messageTR << localizedTRL;
        if (RTS1 > 0)
            messageTR << " - " << RTS1 << localizedGold;
        std::ostringstream messageUN;
        messageUN << localizedUND;
        if (RTS1 > 0)
            messageUN << " - " << RTS1 << localizedGold;

        // The race list labels (icon, name, price) by race, for the base attribute list.
        auto raceLabel = [&](uint8 race) -> std::string
        {
            switch (race)
            {
                case RACE_BLOODELF:      return messageBE.str();
                case RACE_DRAENEI:       return messageDR.str();
                case RACE_DWARF:         return messageDW.str();
                case RACE_GNOME:         return messageGN.str();
                case RACE_HUMAN:         return messageHU.str();
                case RACE_NIGHTELF:      return messageNE.str();
                case RACE_ORC:           return messageOR.str();
                case RACE_TAUREN:        return messageTA.str();
                case RACE_TROLL:         return messageTR.str();
                case RACE_UNDEAD_PLAYER: return messageUN.str();
                default:                 return RaceName(race);
            }
        };

        ClearGossipMenuFor(player);

        switch (gossipListId)
        {
            case ACTION_GREETING:
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "What other racials are there?", GOSSIP_SENDER_MAIN, ACTION_RACIAL_LIST);
                if (TofuRacials::BaseAttributesEnabled())
                    AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "I wish to retrain my base attributes.", GOSSIP_SENDER_MAIN, ACTION_STAT_LIST);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Thoughts on my build?", GOSSIP_SENDER_MAIN, ACTION_PATH);
                SendGossipMenuFor(player, 98888, creature->GetGUID());
                break;

            case ACTION_PATH:
                AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Dungeons and raids (PvE)", TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, TofuPathAdvisor::DOMAIN_PVE);
                AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Battlegrounds and arenas (PvP)", TofuPathAdvisor::GOSSIP_SENDER_ADVISOR, TofuPathAdvisor::DOMAIN_PVP);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, ACTION_GREETING);
                SendGossipMenuFor(player, TOFU_TEXT_PATH, creature->GetGUID());
                break;

            case ACTION_STAT_LIST:
                if (!TofuRacials::BaseAttributesEnabled())
                {
                    CloseGossipMenuFor(player);
                    break;
                }
                for (uint8 race : TOFU_MENU_RACES)
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, raceLabel(race), GOSSIP_SENDER_MAIN, ACTION_STAT_PAGE + race);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, ACTION_GREETING);
                SendNpcText(player, TOFU_TEXT_STAT_LIST, std::string(STAT_LIST_TEXT) + RaceName(TofuRacials::CurrentStatRace(player)));
                SendGossipMenuFor(player, TOFU_TEXT_STAT_LIST, creature->GetGUID());
                break;

            case 11:
                if (player)
                {
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageBE.str(), GOSSIP_SENDER_MAIN, 1); // Blood Elf Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageDR.str(), GOSSIP_SENDER_MAIN, 2); // Draenei Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageDW.str(), GOSSIP_SENDER_MAIN, 3); // Dwarves Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageGN.str(), GOSSIP_SENDER_MAIN, 4); // Gnome Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageHU.str(), GOSSIP_SENDER_MAIN, 5); // Human Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageNE.str(), GOSSIP_SENDER_MAIN, 6); // Night Elf Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageOR.str(), GOSSIP_SENDER_MAIN, 7); // Orc Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageTA.str(), GOSSIP_SENDER_MAIN, 8); // Tauren Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageTR.str(), GOSSIP_SENDER_MAIN, 9); // Troll Selection
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, messageUN.str(), GOSSIP_SENDER_MAIN, 10); // Undead
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, ACTION_GREETING);
                    SendNpcText(player, TOFU_TEXT_RACIAL_LIST, std::string(RACIAL_LIST_TEXT) + RaceName(TofuRacials::CurrentRacialRace(player)));
                    SendGossipMenuFor(player, TOFU_TEXT_RACIAL_LIST, creature->GetGUID());
                }
                break;

            case 1: // Blood Elf Selection
                AddSwapPreview(player, RACE_BLOODELF, 1, 112, "I commit to the Pride of the Blood Elves.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988881, creature->GetGUID());
                break;

            case 112: // Blood Elf
                TofuRacials::DoSwap(player, RACE_BLOODELF, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_BLOODELF)); // stays open on the updated page

            case 2: // Draenei Selection
                AddSwapPreview(player, RACE_DRAENEI, 2, 212, "I commit to the Light of the Draenei.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988882, creature->GetGUID());
                break;

            case 212: // Draenei
                TofuRacials::DoSwap(player, RACE_DRAENEI, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_DRAENEI)); // stays open on the updated page

            case 3: // Dwarves Selection
                AddSwapPreview(player, RACE_DWARF, 3, 31, "I commit to the Iron Will of the Dwarves.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988883, creature->GetGUID());
                break;

            case 31: // Dwarves
                TofuRacials::DoSwap(player, RACE_DWARF, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_DWARF)); // stays open on the updated page

            case 4: // Gnome Selection
                AddSwapPreview(player, RACE_GNOME, 4, 41, "I commit to the Technological Might of the Gnomes.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988884, creature->GetGUID());
                break;

            case 41: // Gnome
                TofuRacials::DoSwap(player, RACE_GNOME, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_GNOME)); // stays open on the updated page

            case 5: // Human Selection
                AddSwapPreview(player, RACE_HUMAN, 5, 51, "I commit to the Human Spirit.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988885, creature->GetGUID());
                break;

            case 51: // Human
                TofuRacials::DoSwap(player, RACE_HUMAN, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_HUMAN)); // stays open on the updated page

            case 6: // Night Elf Selection
                AddSwapPreview(player, RACE_NIGHTELF, 6, 61, "I commit to the Ancient Night Elves.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988886, creature->GetGUID());
                break;

            case 61: // Night Elf
                TofuRacials::DoSwap(player, RACE_NIGHTELF, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_NIGHTELF)); // stays open on the updated page

            case 7: // Orc Selection
                AddSwapPreview(player, RACE_ORC, 7, 71, "I commit to the Strength of the Orcs.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988887, creature->GetGUID());
                break;

            case 71: // Orc
                TofuRacials::DoSwap(player, RACE_ORC, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_ORC)); // stays open on the updated page

            case 8: // Tauren Selection
                AddSwapPreview(player, RACE_TAUREN, 8, 81, "I commit to the Endurance of the Tauren.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988888, creature->GetGUID());
                break;

            case 81: // Tauren
                TofuRacials::DoSwap(player, RACE_TAUREN, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_TAUREN)); // stays open on the updated page

            case 9: // Troll Selection
                AddSwapPreview(player, RACE_TROLL, 9, 91, "I commit to the Voodoo of the Trolls.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988889, creature->GetGUID());
                break;

            case 91: // Troll
                TofuRacials::DoSwap(player, RACE_TROLL, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_TROLL)); // stays open on the updated page

            case 10: // Undead Selection
                AddSwapPreview(player, RACE_UNDEAD_PLAYER, 10, 101, "I commit to the Will of the Forsaken.");
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, 11);
                SendGossipMenuFor(player, 988880, creature->GetGUID());
                break;

            case 101: // Undead
                TofuRacials::DoSwap(player, RACE_UNDEAD_PLAYER, RTS1);
                return OnGossipSelect(player, creature, 0, RacialPageAction(RACE_UNDEAD_PLAYER)); // stays open on the updated page

            default:
                if (!TofuRacials::BaseAttributesEnabled() && gossipListId > ACTION_STAT_PAGE)
                    CloseGossipMenuFor(player);
                else if (gossipListId > ACTION_STAT_PAGE && gossipListId < ACTION_STAT_COMMIT && IsMenuRace(gossipListId - ACTION_STAT_PAGE))
                {
                    uint8 const race = uint8(gossipListId - ACTION_STAT_PAGE);
                    AddStatPreview(player, race, gossipListId, ACTION_STAT_COMMIT + race);
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, localizedBack, GOSSIP_SENDER_MAIN, ACTION_STAT_LIST);
                    SendGossipMenuFor(player, TOFU_TEXT_STAT_PAGE, creature->GetGUID());
                }
                else if (gossipListId > ACTION_STAT_COMMIT && IsMenuRace(gossipListId - ACTION_STAT_COMMIT))
                {
                    uint8 const race = uint8(gossipListId - ACTION_STAT_COMMIT);
                    TofuRacials::DoStatSwap(player, race, RTS1);
                    return OnGossipSelect(player, creature, 0, ACTION_STAT_LIST); // back to the list, whose text names the new current race
                }
                break;
        }
        return true;
    }
};

void AddSC_racial_traits_npc()
{
    new Azerothcore_Race_Trait_announce();
    new npc_race_trait_swap();
}
