/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/QuestFixture.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "dbscripts/ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/object/UpdateData.h"
#include "Harness/HarnessAI.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/Map.h"
#include "maps/MapManager.h"
#include "maps/MapPhase.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "entities/player/inventory/InventoryMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageManaShield.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/ManaShield.cpp`: MageArcaneAbsorbs (1106).
 */

namespace Harness
{
    /**
     * S1106 `mage-arcane-absorbs`: Incanter's Absorption (44395, rank 2 of 2) and Improved Mana Gem (31585, rank 2 of
     * 2) on a staged Arcane mage. Incanter's Absorption: what his Mana Shield (1463) or his Mage Ward (543) absorbs
     * gives him 44413, spell damage at 20% of the amount, for 10 s; an absorb while 44413 runs gives the new share plus
     * the old buff's amount times the time it has left over its full duration, for another 10 s; what any other shield
     * absorbs, Ice Barrier (11426) among them, gives nothing; and when damage uses his Mana Shield up he casts 86261,
     * which knocks back every enemy within 6 yards of him, while a Mana Shield he cancels knocks back nothing. Improved
     * Mana Gem: the use of his Mana Gem (36799), whose Replenish Mana (5405) restores his mana, gives him 83098 for
     * 15 s, both of its effects (spell damage and healing done) at 2% of his maximum mana, also when the use spends the
     * gem's last charge and so destroys it before the cast ends; the use of Energy Cloak (9397), whose use casts 5405
     * too, gives him nothing. Staged with Improved Counterspell (11255, rank 1 of 2, an Arcane talent that touches none
     * of these spells), so the stage learns the Arcane tree's spells; Incanter's Absorption 2, Improved Mana Gem 2, Mana
     * Shield and Mage Ward learned through Player::learnSpell, as the stage learns its spells (the two talents stand on
     * rows that ask for points this stage does not spend). Once staged, his Offensive State (79684) and Mana Adept
     * (76547) are taken off, and he is given a Mana Gem, in his bags, its charges set to its last one, and Energy
     * Cloak, equipped (GiveItem), before any blow puts him in combat, where no cloak can be put on. Camel A stands
     * kNearYards ahead of him, Camel B kSideYards to A's side (5 yards from him) and Camel C kFarYards beyond A
     * (10 yards from him). Each shield is his triggered self-cast; each blow is Camel A's, of kHit damage (kBreak for
     * the last), physical at Mana Shield and Ice Barrier and fire at Mage Ward, which takes fire, frost and arcane
     * damage alone; each item use is his client's (UseItemAsClient), which the server refuses at full mana. Steps,
     * kEveryMs apart unless named:
     *  1. Mana Shield;  2. a blow, which the shield absorbs whole;
     *  3. Mana Shield cancelled as the client's right-click does; right after it, 44413 taken off him by call;
     *  4. Mage Ward;  5. a blow, which the ward absorbs whole, kComboGapMs before the next step;
     *  6. a blow while 44413 runs, which the ward absorbs whole;
     *  7. a wait: right after it, Mage Ward and 44413 taken off him by call and Ice Barrier learned;
     *  8. Ice Barrier;  9. a blow, which the barrier absorbs whole;
     * 10. Mana Shield, its cooldown taken off by call first; right after it, Ice Barrier and 44413 taken off by call;
     * 11. a blow of kBreak, which uses the shield up;
     * 12. a wait, kSettleMs long: right after it, his mana set to half his maximum by call;
     * 13. the Mana Gem used, its last charge, 5405's cooldown taken off him by call first: putting the cloak on
     *     started it for 30 s (Player::ApplyEquipCooldown);
     * 14. a wait: right after it, 83098 taken off him and his mana set to half his maximum by call;
     * 15. Energy Cloak used, 5405's cooldown, which the gem's use started, taken off him by call first.
     * Right after each step acts and at its read, the scenario keeps the distance from him to each Camel; at each read,
     * the amount of 44413, the time it has left, its full duration, the amounts of 83098's two effects and his maximum
     * mana; at step 13's read, whether he still holds a Mana Gem.
     *
     * `absorbs`: `shield=<44413 at step 2's read>,ward=<at step 5's read>,again=<at step 6's read>/<the combination
     * wanted>,barrier=<at step 9's read, 0 for none>,cancel=<A><B><C>,break=<A><B><C>,gem=<83098 effect 0>/<effect
     * 1>@<2% of his maximum mana>,gone=<1 when he holds no Mana Gem at step 13's read>,cloak=<83098 effect 0>/<effect
     * 1> at step 15's read,energized=<1 when 5405 restored his mana in step 15>`, each Camel's digit 1 when its
     * distance from him moved by more than a yard: for `cancel` from step 3's act to step 4's read, for `break` from
     * step 11's act to step 12's read. 86261 is a triggered spell with no visual, which sends no SMSG_SPELL_GO, so its
     * knockback is read from the distances alone. The combination wanted is kShare plus int(step 5's buff amount x the
     * time it had left at step 6's blow / its full duration), that time being the time left at step 5's read less the
     * time from that read to the blow. OK at shield=kShare, ward=kShare, again within kComboSlack of the combination
     * wanted and above kShare, barrier=0, cancel=000, break=110, both of 83098's effects at 2% of his maximum mana after
     * the gem, gone=1, cloak=0/0 and energized=1.
     */
    class MageArcaneAbsorbs : public MageProcScenario
    {
    public:
        MageArcaneAbsorbs() : MageProcScenario("mage-arcane-absorbs", 1106, "absorbs") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kIncanters, kImprovedManaGem, kManaShield, kMageWard }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kIceBarrier }; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 Watched() const override { return kBuff; }
        float TargetDistance() const override { return kNearYards; }
        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return { { 0.0f, kSideYards }, { kFarYards, 0.0f } };
        }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
            if (Item* gem = GiveItem(&p, kManaGem))
            {
                for (int i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
                {
                    if (gem->GetProto()->Spells[i].SpellId == kReplenishMana)
                    {
                        gem->SetSpellCharges(uint8(i), -1);
                        m_rec.Note("his " + U(kManaGem) + "'s charges of " + U(kReplenishMana) + " set to its last one: " +
                                   std::to_string(gem->GetSpellCharges(uint8(i))));
                    }
                }
            }
            GiveItem(&p, kEnergyCloak);
            m_rec.Note("his " + U(kIncanters) + (p.Auras().HasAura(kIncanters) ? " on him" : " not on him") + ", " + U(kImprovedManaGem) +
                       (p.Auras().HasAura(kImprovedManaGem) ? " on him" : " not on him") + "; maximum mana " + U(p.GetMaxPower(POWER_MANA)));
        }

        std::vector<Step> Steps() const override
        {
            Step shieldAgain = SelfAura(kManaShield);
            shieldAgain.clearCooldown = true;
            Step gem = ItemUseStep(kManaGem, kReplenishMana);
            gem.clearCooldown = true;
            Step cloak = ItemUseStep(kEnergyCloak, kReplenishMana);
            cloak.clearCooldown = true;
            return { SelfAura(kManaShield), Blow(kHit, SPELL_SCHOOL_MASK_NORMAL, kEveryMs), SelfRemoval(kManaShield, kEveryMs),
                     SelfAura(kMageWard), Blow(kHit, SPELL_SCHOOL_MASK_FIRE, kComboGapMs), Blow(kHit, SPELL_SCHOOL_MASK_FIRE, kEveryMs),
                     Wait(kEveryMs), SelfAura(kIceBarrier), Blow(kHit, SPELL_SCHOOL_MASK_NORMAL, kEveryMs), shieldAgain,
                     Blow(kBreak, SPELL_SCHOOL_MASK_NORMAL, kEveryMs), Wait(kSettleMs), gem,
                     Wait(kEveryMs), cloak };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 1463: 26 fields, fnv b44f9850
                { 1463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 97 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 543: 49 fields, fnv 94d386bd
                { 543, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 165 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 84 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAmplitude", 1065353216 }, { "eff1.EffectAura", 74 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11426: 26 fields, fnv 89b76b89
                { 11426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 438 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1077097267 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44395: 26 fields, fnv 8e2712b3
                { 44395, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44413: 26 fields, fnv 62a500e4
                { 44413, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86261: 26 fields, fnv 83649f23
                { 86261, { { "eff0.present", 1 }, { "eff0.Effect", 98 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 193 }, { "eff0.EffectRadiusIndex_1", 29 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31585: 26 fields, fnv 7221007d
                { 31585, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectMiscValue_1", 3 }, { "eff0.EffectSpellClassMask.Flags", 4043439104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5405: 26 fields, fnv 3e48a6cf
                { 5405, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 389 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 21 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83098: 49 fields, fnv 90dfddf8
                { 83098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 175 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (!atRead)
            {
                Act(k, p);
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            const std::string at = atRead ? "" : "act.";
            std::string text;
            for (uint32 camel = 0; camel < kCamels; ++camel)
            {
                Creature* c = camel < st.targets.size() ? Get(st.targets[camel]) : NULL;
                const int64 distance = c ? DistanceOf(p, c) : -1;
                reads[at + kCamelNames[camel]] = distance;
                text += std::string(camel ? ", " : "") + kCamelNames[camel] + " " + std::to_string(distance);
            }
            if (!atRead)
            {
                m_rec.Note("right after the step acts: the Camels' distances from him in hundredths of a yard: " + text);
                return;
            }
            SpellAuraHolder* buff = p->Auras().GetSpellAuraHolder(kBuff);
            Aura const* buffAura = p->Auras().GetAura(kBuff, EFFECT_INDEX_0);
            Aura const* gemDamage = p->Auras().GetAura(kGemBuff, EFFECT_INDEX_0);
            Aura const* gemHealing = p->Auras().GetAura(kGemBuff, EFFECT_INDEX_1);
            reads["buff"] = buffAura ? int64(buffAura->GetModifier()->m_amount) : 0;
            reads["left"] = buff ? int64(buff->GetAuraDuration()) : -1;
            reads["full"] = buff ? int64(buff->GetAuraMaxDuration()) : -1;
            reads["gem0"] = gemDamage ? int64(gemDamage->GetModifier()->m_amount) : 0;
            reads["gem1"] = gemHealing ? int64(gemHealing->GetModifier()->m_amount) : 0;
            reads["maxMana"] = int64(p->GetMaxPower(POWER_MANA));
            m_rec.Note("at the read: the Camels' distances from him in hundredths of a yard: " + text + "; " + U(kBuff) + " at " +
                       std::to_string(reads["buff"]) + ", " + std::to_string(reads["left"]) + " of " + std::to_string(reads["full"]) +
                       " ms left; " + U(kGemBuff) + " at " + std::to_string(reads["gem0"]) + "/" + std::to_string(reads["gem1"]) +
                       "; shields on him: " + U(kManaShield) + " " + HolderOf(p, kManaShield) + ", " + U(kMageWard) + " " +
                       HolderOf(p, kMageWard) + ", " + U(kIceBarrier) + " " + HolderOf(p, kIceBarrier) + "; mana " +
                       U(p->GetPower(POWER_MANA)) + " of " + U(p->GetMaxPower(POWER_MANA)) + "; energized by " + U(kReplenishMana) +
                       ": " + EnergizeAmounts(k, kReplenishMana));
            if (k == kGemStep)
            {
                reads["gemHeld"] = p->GetInventoryMgr().GetItemByEntry(kManaGem) ? 1 : 0;
                m_rec.Note("his " + U(kManaGem) + (reads["gemHeld"] ? " still in his bags" : " gone from his bags"));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const int64 shield = Kept(st, kShieldHit, "buff");
            const int64 ward = Kept(st, kWardHit, "buff");
            const int64 again = Kept(st, kAgainHit, "buff");
            const int64 barrier = Kept(st, kBarrierHit, "buff");
            const int64 left = Kept(st, kWardHit, "left");
            const int64 full = Kept(st, kWardHit, "full");
            const int64 leftAtBlow = left - int64(kComboGapMs - kSwingReadMs);
            const int64 combined = full > 0 && leftAtBlow > 0 ? kShare + ward * leftAtBlow / full : -1;
            const bool againOk = combined > kShare && again > kShare && again >= combined - kComboSlack &&
                                 again <= combined + kComboSlack;
            const std::string cancel = Moved(st, kCancelStep, kWardStep);
            const std::string knock = Moved(st, kBreakHit, kSettleStep);
            const int64 maxMana = Kept(st, kGemStep, "maxMana");
            const int64 gemWanted = maxMana > 0 ? maxMana * kGemPercent / 100 : -1;
            const int64 gemDamage = Kept(st, kGemStep, "gem0");
            const int64 gemHealing = Kept(st, kGemStep, "gem1");
            const int64 gemHeld = Kept(st, kGemStep, "gemHeld");
            const std::string gone = gemHeld == 0 ? "1" : gemHeld == 1 ? "0" : "?";
            const int64 cloakDamage = Kept(st, kCloakStep, "gem0");
            const int64 cloakHealing = Kept(st, kCloakStep, "gem1");
            const bool energized = !EnergizeAmounts(kCloakStep, kReplenishMana).empty();
            const std::string value = "shield=" + std::to_string(shield) + ",ward=" + std::to_string(ward) + ",again=" +
                                      std::to_string(again) + "/" + std::to_string(combined) + ",barrier=" +
                                      std::to_string(barrier) + ",cancel=" + cancel + ",break=" + knock + ",gem=" +
                                      std::to_string(gemDamage) + "/" + std::to_string(gemHealing) + "@" +
                                      std::to_string(gemWanted) + ",gone=" + gone + ",cloak=" + std::to_string(cloakDamage) +
                                      "/" + std::to_string(cloakHealing) + ",energized=" + (energized ? "1" : "0");
            const bool ok = shield == kShare && ward == kShare && againOk && barrier == 0 && cancel == "000" &&
                            knock == "110" && gemWanted > 0 && gemDamage == gemWanted && gemHealing == gemWanted &&
                            gone == "1" && cloakDamage == 0 && cloakHealing == 0 && energized;
            return (ok ? "OK(" : "BUG(") + value + "; 44413's amount at the reads of steps 2, 5, 6 and 9, the combination " +
                   "wanted from step 5's read (" + std::to_string(left) + " of " + std::to_string(full) + " ms left there, " +
                   std::to_string(leftAtBlow) + " at step 6's blow), the Camels A, B and C moved by more than a yard " +
                   "after the cancel and after the break, " + U(kKnockBack) + "'s knockback with no SMSG_SPELL_GO of its " +
                   "own, 83098's two effects against 2% of his maximum mana after his " + U(kManaGem) + "'s last charge, " +
                   "which takes it from his bags, and after " + U(kEnergyCloak) + "'s use, whose " + U(kReplenishMana) +
                   " restored his mana)";
        }

    private:
        static constexpr uint32 kIncanters = 44395;
        static constexpr uint32 kImprovedManaGem = 31585;
        static constexpr uint32 kManaShield = 1463;
        static constexpr uint32 kMageWard = 543;
        static constexpr uint32 kIceBarrier = 11426;
        static constexpr uint32 kReplenishMana = 5405;
        static constexpr uint32 kManaGem = 36799;
        static constexpr uint32 kEnergyCloak = 9397;
        static constexpr uint32 kBuff = 44413;
        static constexpr uint32 kKnockBack = 86261;
        static constexpr uint32 kGemBuff = 83098;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kHit = 1000;
        static constexpr uint32 kBreak = 4000;
        static constexpr int64 kShare = 200;
        static constexpr int64 kComboSlack = 5;
        static constexpr int64 kGemPercent = 2;
        static constexpr int64 kMovedHundredths = 100;
        static constexpr float kNearYards = 4.0f;
        static constexpr float kSideYards = 3.0f;
        static constexpr float kFarYards = 6.0f;
        static constexpr uint32 kEveryMs = 1500;
        static constexpr uint32 kReadMs = 400;
        static constexpr uint32 kComboGapMs = 2000;
        static constexpr uint32 kSettleMs = 1500;
        static constexpr uint32 kCamels = 3;
        static constexpr uint32 kShieldHit = 1;
        static constexpr uint32 kCancelStep = 2;
        static constexpr uint32 kWardStep = 3;
        static constexpr uint32 kWardHit = 4;
        static constexpr uint32 kAgainHit = 5;
        static constexpr uint32 kBarrierLearn = 6;
        static constexpr uint32 kBarrierHit = 8;
        static constexpr uint32 kShieldAgain = 9;
        static constexpr uint32 kBreakHit = 10;
        static constexpr uint32 kSettleStep = 11;
        static constexpr uint32 kGemStep = 12;
        static constexpr uint32 kCloakWait = 13;
        static constexpr uint32 kCloakStep = 14;
        static constexpr size_t kSteps = 15;
        static constexpr char const* kCamelNames[kCamels] = { "A", "B", "C" };

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, std::string const& name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// The distance from `p` to `c` on the ground, in hundredths of a yard, rounded.
        static int64 DistanceOf(Player* p, Creature* c)
        {
            const float dx = c->Where().X() - p->Where().X();
            const float dy = c->Where().Y() - p->Where().Y();
            return int64(std::sqrt(dx * dx + dy * dy) * 100.0f + 0.5f);
        }

        /// One digit per Camel, A, B and C: 1 when its distance from him moved by more than kMovedHundredths from the
        /// act of step `from` to the read of step `to`, 0 when not, `?` when either was not read.
        static std::string Moved(St const& st, uint32 from, uint32 to)
        {
            std::string out;
            for (uint32 camel = 0; camel < kCamels; ++camel)
            {
                const int64 before = Kept(st, from, std::string("act.") + kCamelNames[camel]);
                const int64 after = Kept(st, to, kCamelNames[camel]);
                const int64 moved = after > before ? after - before : before - after;
                out += before < 0 || after < 0 ? "?" : moved > kMovedHundredths ? "1" : "0";
            }
            return out;
        }

        /// What step k does besides the base's step, right after it acts: the holders taken off him, Ice Barrier
        /// learned and his mana set.
        void Act(uint32 k, Player* p)
        {
            std::vector<uint32> off;
            switch (k)
            {
                case kCancelStep:
                    off = { kBuff };
                    break;
                case kBarrierLearn:
                    off = { kMageWard, kBuff };
                    break;
                case kShieldAgain:
                    off = { kIceBarrier, kBuff };
                    break;
                case kCloakWait:
                    off = { kGemBuff };
                    break;
                case kSettleStep:
                    break;
                default:
                    return;
            }
            for (uint32 spell : off)
            {
                const bool held = p->Auras().HasAura(spell);
                p->Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off by call" : " was not on him"));
            }
            if (k == kSettleStep || k == kCloakWait)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                m_rec.Note("his mana set to half his maximum by call: " + U(p->GetPower(POWER_MANA)) + " of " +
                           U(p->GetMaxPower(POWER_MANA)));
            }
            if (k == kBarrierLearn)
            {
                p->learnSpell(kIceBarrier, false);
                m_rec.Note("he learns " + U(kIceBarrier) + (p->HasSpell(kIceBarrier) ? " (known)" : " (unknown)"));
            }
        }
    };

    void RegisterMageManaShieldScenarios(Runner& r)
    {
        r.Register(new MageArcaneAbsorbs());
    }
}
