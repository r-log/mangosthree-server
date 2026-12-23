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
#include "Harness/scenarios/mage/MageScenarioHelpers.h"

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
 * @file ScenariosMageEvocation.cpp
 * @brief Scenarios for Evocation (12051). No mechanic file mirrors it: MageArcaneMana (1112).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1112 `mage-arcane-mana`: Evocation, Mana Shield and Mage Armor on a staged Arcane mage, and their glyphs. Staged
     * with Improved Counterspell (11255, rank 1 of 2, an Arcane talent that touches none of these spells), so the stage
     * learns the Arcane tree's spells; Evocation (12051: a 6 s channel, effect 0 15% of his maximum mana every 2 s with
     * a tick at the start, effect 1 his health by its amount in percent, 0 in the data), Mana Shield (1463: an absorb
     * of int(1.585 x 937.33) = 1485 + spell power x 0.807, spell_bonus_data's coefficient, 1 mana for each point it
     * absorbs), Mage Armor (6117: effect 1 3% of his maximum mana every 5 s, effect 2 the duration of harmful magic
     * effects on him -35%) and Arcane Missiles (5143: a 2.25 s channel, a missile (7268) every 0.75 s from 0.75 s on,
     * hasted in its period and its duration) learned; kSpellPower spell power. Once staged his Offensive State and
     * Mana Adept are taken off. Before each cast that is not triggered he takes Precision (+6% spell hit), so Arcane
     * Missiles never misses the Camel. Steps:
     *  1. a wait, kShortMs, at which the Camel casts Slow (31589: 15 s, a magic spell) at him, triggered; the full
     *     duration of its holder on him is kept and the holder taken off;
     *  2. Evocation, kEvocationMs;
     *  3. Glyph of Evocation (56380: Evocation's effect 1 +10) cast by him at himself, triggered, as a glyph slot
     *     applies its spell; then Power Infusion (10060, cast speed +20%) put on him as PutReadyAura puts it and his
     *     health set to 10% of its maximum; kCastMs;
     *  4. Evocation, its cooldown taken off first, kEvocationMs;
     *  5. a wait, kShortMs, at which Power Infusion is taken off him and his health set to its maximum;
     *  6. Mana Shield, kCastMs: right after it the shield's amount is kept, and at its read his mana set to its
     *     maximum;
     *  7. the Camel's blow of kSmallBlow physical damage, kShortMs; right after it his mana and the shield's amount
     *     left are kept, and at its read his mana set to its maximum;
     *  8. the Camel's blow of kBigBlow, more than the shield holds, kShortMs; right after it the same;
     *  9. Mage Armor, kCastMs; 10. a wait, kTickWaitMs, across the armor's first tick;
     * 11. Glyph of Mage Armor (56383: Mage Armor's effect 1 +20%) cast by him at himself, triggered, kCastMs;
     * 12. Mage Armor again, kCastMs, its amounts taken with the glyph; 13. a wait, kTickWaitMs, across its first tick;
     * 14. a wait, at which the Camel casts Slow at him again, as at step 1;
     * 15. Arcane Missiles! (79683) cast by him at himself, triggered; then he selects the Camel, as a client does before
     *     it casts at it, Power Infusion is put on him again and kMissilesHasteRating spell haste rating added by call;
     *     kCastMs;
     * 16. Arcane Missiles at the Camel, kMissilesMs to the end.
     * Every cast's read is kReadMs after it, inside Evocation's or Arcane Missiles' channel, where the channel's period
     * and full duration are kept. The ticks are the SMSG_PERIODICAURALOG entries about him in the steps' windows:
     * Evocation's mana (aura 21) and health (aura 20), Mage Armor's mana; the missiles are the SMSG_SPELL_GO packets of
     * 7268 in step 16's windows. Power Infusion with the rating makes his cast-haste field 0.82222539: Arcane Missiles'
     * period 750 x it = 616.67 -> 617 and its channel 2250 x it = 1850.00 -> 1850, the client's pair, where the third
     * missile's 3 x 617 = 1851 would fall past the channel.
     *
     * `mana`: `evocation=<step 2's mana ticks>@<period>/<length>:<its health ticks>,hasted=<step 4's mana
     * ticks>@<period>/<length>:<its health ticks>,shield=<the amount>/<its band>,blows=<mana lost at step 7>:<the
     * shield left>,<mana lost at step 8>:<the shield left>,armor=<step 10's ticks>/<3% of his maximum mana>,glyph=<step
     * 13's ticks>/<3.6% of it>,magic=<step 1's duration>/<step 14's>,missiles=<step 16's missiles>@<period>/<length>`.
     * OK when each Evocation deals four mana ticks of
     * 15% of his maximum mana (one point either side), the first at 2000/6000 with no health tick above 0, the hasted
     * one at 1667/5000, the client's pair, with four health ticks of 10% of his maximum health; Arcane Missiles' three
     * missiles at 617/1850; the shield's amount in its
     * band; the first blow takes kSmallBlow mana and leaves the amount less kSmallBlow, the second takes what was left
     * and leaves no shield; Mage Armor's tick is 3% and the glyphed one 3.6% (one point either side); and Slow lasts
     * 15000 then 9750.
     */
    class MageArcaneMana : public MageArcaneProofScenario
    {
    public:
        MageArcaneMana() : MageArcaneProofScenario("mage-arcane-mana", 1112, "mana") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kEvocation, kManaShield, kMageArmor, kArcaneMissiles }; }
        int32 SpellPower() const override { return kSpellPower; }
        bool Heals() const override { return true; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 CasterAura() const override { return kPrecision; }

        void AfterStage(Player& p) override
        {
            TakeOff(p, { kOffensiveState, kManaAdept });
        }

        std::vector<Step> Steps() const override
        {
            Step evocationAgain = AuraCast(kEvocation, kEvocationMs);
            evocationAgain.clearCooldown = true;
            return { Wait(kShortMs), AuraCast(kEvocation, kEvocationMs), SelfAura(kGlyphOfEvocation, kCastMs), evocationAgain,
                     Wait(kShortMs), AuraCast(kManaShield, kCastMs), Blow(kSmallBlow, SPELL_SCHOOL_MASK_NORMAL, kShortMs),
                     Blow(kBigBlow, SPELL_SCHOOL_MASK_NORMAL, kShortMs), AuraCast(kMageArmor, kCastMs), Wait(kTickWaitMs),
                     SelfAura(kGlyphOfMageArmor, kCastMs), AuraCast(kMageArmor, kCastMs), Wait(kTickWaitMs), Wait(kShortMs),
                     SelfAura(kMissilesBuff, kCastMs), AuraCast(kArcaneMissiles, kMissilesMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12051: 49 fields, fnv cc3bd696
                { 12051, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 21 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 20 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 56380: 26 fields, fnv 61973c49
                { 56380, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1463: 26 fields, fnv b44f9850
                { 1463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 97 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 6117: 72 fields, fnv d9ab2b59
                { 6117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 21 }, { "eff1.EffectAuraPeriod", 5000 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 245 }, { "eff2.EffectBasePoints", -35 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 56383: 26 fields, fnv 8606e980
                { 56383, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31589: 72 fields, fnv b6a65259
                { 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 10060: 49 fields, fnv 4b272597
                { 10060, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 72 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 5143: 72 fields, fnv e5fc61f3
                { 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7268: 26 fields, fnv ac6e503b
                { 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            Step const& step = st.steps[k];
            if (atRead)
            {
                if ((step.spell == kEvocation || step.spell == kArcaneMissiles) && IsCast(step))
                {
                    int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                    if (PeriodicOf(p, step.spell, period, timer, duration, maxDuration))
                    {
                        reads["period"] = period;
                        reads["length"] = maxDuration;
                    }
                    m_rec.Note("his channel: period " + Num(period) + ", full duration " + Num(maxDuration));
                }
                if (k == kShieldStep || k == kSmallBlowStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    m_rec.Note("his mana set to its maximum by call: " + U(p->GetPower(POWER_MANA)));
                }
                return;
            }
            reads["maxMana"] = p->GetMaxPower(POWER_MANA);
            reads["maxHealth"] = p->GetMaxHealth();
            switch (k)
            {
                case kFirstSlowStep:
                case kLastSlowStep:
                    target->CastSpell(p, kSlow, true);
                    reads["slow"] = HolderDuration(p, kSlow);
                    m_rec.Note("the Camel casts " + U(kSlow) + " at him, triggered: " + HolderOf(p, kSlow) + ", full duration " +
                               Num(reads["slow"]) + "; " + U(kMageArmor) + " " + HolderOf(p, kMageArmor));
                    p->Auras().RemoveAurasDueToSpell(kSlow);
                    break;
                case kGlyphStep:
                    PutReadyAura(p, kPowerInfusion, kAuraMs);
                    p->SetHealth(p->GetMaxHealth() / 10);
                    m_rec.Note("Power Infusion put on him; his health set to " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()));
                    break;
                case kRestoreStep:
                    p->Auras().RemoveAurasDueToSpell(kPowerInfusion);
                    p->SetHealth(p->GetMaxHealth());
                    m_rec.Note("Power Infusion taken off him; his health set to its maximum");
                    break;
                case kShieldStep:
                case kSmallBlowStep:
                case kBigBlowStep:
                {
                    Aura const* shield = p->Auras().GetAura(kManaShield, EFFECT_INDEX_0);
                    reads["shield"] = shield ? shield->GetModifier()->m_amount : 0;
                    reads["mana"] = p->GetPower(POWER_MANA);
                    if (k == kShieldStep)
                    {
                        reads["sp"] = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ARCANE);
                    }
                    m_rec.Note(U(kManaShield) + " on him: " + HolderOf(p, kManaShield) + ", amount " + Num(reads["shield"]) +
                               "; his mana " + Num(reads["mana"]) + " of " + Num(reads["maxMana"]));
                    break;
                }
                case kMissilesBuffStep:
                {
                    p->SetSelectionGuid(target->GetObjectGuid());
                    PutReadyAura(p, kPowerInfusion, kAuraMs);
                    p->ApplyRatingMod(CR_HASTE_SPELL, kMissilesHasteRating, true);
                    char buf[160];
                    snprintf(buf, sizeof(buf), "he selects the Camel; Power Infusion put on him and %d spell haste rating added: "
                             "cast-haste field %.8f", kMissilesHasteRating, p->GetFloatValue(UNIT_MOD_CAST_HASTE));
                    m_rec.Note(buf);
                    break;
                }
                default:
                    break;
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            bool ok = true;
            const std::string evocation = Channel(st, kFirstEvocation, false, ok);
            const std::string hasted = Channel(st, kSecondEvocation, true, ok);

            std::vector<uint32> const& launched = st.seen[kMissilesStep].triggered;
            const int64 missiles = int64(std::count(launched.begin(), launched.end(), kMissile));
            const int64 missilesPeriod = Kept(st, kMissilesStep, "period");
            const int64 missilesLength = Kept(st, kMissilesStep, "length");
            const std::string missilesRun = Num(missiles) + "@" + Num(missilesPeriod) + "/" + Num(missilesLength);
            ok = ok && missiles == kMissileCount && missilesPeriod == kMissilesPeriod && missilesLength == kMissilesLength;

            const int64 sp = Kept(st, kShieldStep, "sp");
            const int64 amount = Kept(st, kShieldStep, "shield");
            const int64 bonus = sp < 0 ? 0 : int64(double(sp) * kShieldCoefficient);
            const std::string band = U(uint32(kShieldBaseLow + bonus)) + ".." + U(uint32(kShieldBaseHigh + bonus));
            ok = ok && sp >= 0 && amount + 1 >= kShieldBaseLow + bonus && amount <= kShieldBaseHigh + bonus + 1;

            const int64 maxMana = Kept(st, kShieldStep, "maxMana");
            const int64 firstLost = maxMana - Kept(st, kSmallBlowStep, "mana");
            const int64 firstLeft = Kept(st, kSmallBlowStep, "shield");
            const int64 secondLost = maxMana - Kept(st, kBigBlowStep, "mana");
            const int64 secondLeft = Kept(st, kBigBlowStep, "shield");
            ok = ok && firstLost == kSmallBlow && firstLeft == amount - kSmallBlow && secondLost == firstLeft && secondLeft == 0;

            const std::vector<uint32> armor = PeriodicAmounts(kFirstTickStep, kMageArmor, kObsModMana);
            const std::vector<uint32> glyph = PeriodicAmounts(kSecondTickStep, kMageArmor, kObsModMana);
            const int64 armorMax = Kept(st, kFirstArmor, "maxMana");
            const int64 glyphMax = Kept(st, kSecondArmor, "maxMana");
            const uint32 armorWant = uint32(armorMax * 3 / 100);
            const uint32 glyphWant = uint32(glyphMax * 36 / 1000);
            ok = ok && armor.size() == 1 && InBand(armor[0], armorWant, armorWant) && glyph.size() == 1 &&
                 InBand(glyph[0], glyphWant, glyphWant);

            const int64 magicBefore = Kept(st, kFirstSlowStep, "slow");
            const int64 magicAfter = Kept(st, kLastSlowStep, "slow");
            ok = ok && magicBefore == 15000 && magicAfter == 9750;

            const std::string value = "evocation=" + evocation + ",hasted=" + hasted + ",shield=" + Num(amount) + "/" + band + ",blows=" +
                                      Num(firstLost) + ":" + Num(firstLeft) + "," + Num(secondLost) + ":" + Num(secondLeft) + ",armor=" +
                                      Plus(armor) + "/" + U(armorWant) + ",glyph=" + Plus(glyph) + "/" + U(glyphWant) + ",magic=" +
                                      Num(magicBefore) + "/" + Num(magicAfter) + ",missiles=" + missilesRun;
            return (ok ? "OK(" : "BUG(") + value + "; an Evocation reads its mana ticks@its period/full duration:its health " +
                   "ticks; the shield's amount at spell power " + Num(sp) + "; a blow reads the mana it took:the shield left; the " +
                   "armor reads its ticks/the wanted tick; magic: Slow's full duration on him without and with Mage Armor; " +
                   "missiles: the hasted Arcane Missiles' missiles@its period/full duration)";
        }

    private:
        static constexpr uint32 kEvocation = 12051;
        static constexpr uint32 kGlyphOfEvocation = 56380;
        static constexpr uint32 kManaShield = 1463;
        static constexpr uint32 kMageArmor = 6117;
        static constexpr uint32 kGlyphOfMageArmor = 56383;
        static constexpr uint32 kSlow = 31589;
        static constexpr uint32 kPowerInfusion = 10060;
        static constexpr uint32 kObsModHealth = 20;
        static constexpr uint32 kObsModMana = 21;
        static constexpr int32 kSpellPower = 10000;
        static constexpr int32 kAuraMs = 120000;
        static constexpr uint32 kReadMs = 1000;
        static constexpr uint32 kShortMs = 600;
        static constexpr uint32 kCastMs = 1200;
        static constexpr uint32 kEvocationMs = 7000;
        static constexpr uint32 kTickWaitMs = 5600;
        static constexpr uint32 kSmallBlow = 4000;
        static constexpr uint32 kBigBlow = 20000;
        static constexpr int64 kShieldBaseLow = 1485;
        static constexpr int64 kShieldBaseHigh = 1486;
        static constexpr double kShieldCoefficient = 0.807;
        static constexpr uint32 kFirstSlowStep = 0;
        static constexpr uint32 kFirstEvocation = 1;
        static constexpr uint32 kGlyphStep = 2;
        static constexpr uint32 kSecondEvocation = 3;
        static constexpr uint32 kRestoreStep = 4;
        static constexpr uint32 kShieldStep = 5;
        static constexpr uint32 kSmallBlowStep = 6;
        static constexpr uint32 kBigBlowStep = 7;
        static constexpr uint32 kFirstArmor = 8;
        static constexpr uint32 kFirstTickStep = 9;
        static constexpr uint32 kSecondArmor = 11;
        static constexpr uint32 kSecondTickStep = 12;
        static constexpr uint32 kLastSlowStep = 13;
        static constexpr uint32 kMissilesBuffStep = 14;
        static constexpr uint32 kMissilesStep = 15;
        static constexpr size_t kSteps = 16;
        static constexpr uint32 kArcaneMissiles = 5143;
        static constexpr uint32 kMissile = 7268;
        static constexpr uint32 kMissilesBuff = 79683;
        static constexpr int32 kMissilesHasteRating = 173;
        static constexpr uint32 kMissilesMs = 3500;
        static constexpr int64 kMissileCount = 3;
        static constexpr int64 kMissilesPeriod = 617;
        static constexpr int64 kMissilesLength = 1850;

        /// Evocation step k: `<mana ticks>@<period>/<length>:<health ticks>`; `ok` is cleared unless it dealt four mana
        /// ticks of 15% of his maximum mana at 2000/6000 and no health tick above 0, or `hasted` at the client's 1667/5000
        /// with four health ticks of 10% of his maximum health.
        std::string Channel(St const& st, uint32 k, bool hasted, bool& ok) const
        {
            const std::vector<uint32> mana = PeriodicAmounts(k, kEvocation, kObsModMana);
            std::vector<uint32> health = PeriodicAmounts(k, kEvocation, kObsModHealth);
            health.erase(std::remove(health.begin(), health.end(), 0u), health.end());
            const int64 period = Kept(st, k, "period");
            const int64 length = Kept(st, k, "length");
            const uint32 manaWant = uint32(Kept(st, k, "maxMana") * 15 / 100);
            const uint32 healthWant = uint32(Kept(st, k, "maxHealth") * 10 / 100);
            bool fine = mana.size() == 4;
            for (uint32 tick : mana)
            {
                fine = fine && InBand(tick, manaWant, manaWant);
            }
            if (hasted)
            {
                fine = fine && period == 1667 && length == 5000 && health.size() == 4;
                for (uint32 tick : health)
                {
                    fine = fine && InBand(tick, healthWant, healthWant);
                }
            }
            else
            {
                fine = fine && period == 2000 && length == 6000 && health.empty();
            }
            ok = ok && fine;
            return Plus(mana) + "@" + Num(period) + "/" + Num(length) + ":" + Plus(health);
        }
    };

    void RegisterMageEvocationScenarios(Runner& r)
    {
        r.Register(new MageArcaneMana());
    }
}
