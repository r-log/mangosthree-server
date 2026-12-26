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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "maps/Map.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidSwiftmend.cpp
 * @brief Swiftmend's amount and which heal over time it uses (2540), and the tier 12 second heal (2542).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2540 `druid-swiftmend`: a level 85 night elf druid of the Restoration tree with 10000 spell power and
         * Harmony at 10 percent casts Swiftmend (18562) three times. First on a friend who holds his Rejuvenation
         * (774); then the same with Glyph of Swiftmend (54824); then on a second friend who holds his fresh
         * Rejuvenation and a second druid's Regrowth (8936), which has less time left.
         *
         * `heal=<the first Swiftmend>,hot=<his Rejuvenations left after it>,glyph=<1 when the glyph's Swiftmend leaves
         * the Rejuvenation>,other=<used or kept, the second druid's Regrowth>`. OK at
         * `heal=14295,hot=0,glyph=1,other=used`: (5229 + 0.536 x 10000) x (1 + 0.25 Gift of Nature + 0.10 Harmony).
         * BUG on a tree that adds the ticks of the heal over time: `heal=27692,hot=0,glyph=1,other=used`
         * ((5229 + 3 x 3308 + 5360) x 1.35).
         */
        class DruidSwiftmend : public DruidProofScenario
        {
        public:
            DruidSwiftmend() : DruidProofScenario("druid-swiftmend", 2540, "druidSwiftmend") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<uint32> KitSpells() const override { return { kRejuvenation }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kStepMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54824: 26 fields, fnv 7ec2c58c
{ 54824, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 4503599627374592 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Player* first = FriendCaster(CLASS_WARRIOR);
                    Player* second = FriendCaster(CLASS_WARRIOR);
                    Player* other = FriendCaster(CLASS_DRUID);
                    m_staged = StageNumbers(*p) && first && second && other;
                    if (m_staged)
                    {
                        m_first = first->GetObjectGuid();
                        m_second = second->GetObjectGuid();
                        m_other = other->GetObjectGuid();
                    }
                }
                Player* first = m_first ? sPlayerRegistry.Find(m_first) : NULL;
                Player* second = m_second ? sPlayerRegistry.Find(m_second) : NULL;
                Player* other = m_other ? sPlayerRegistry.Find(m_other) : NULL;
                if (!m_staged || !first || !second || !other)
                {
                    return;
                }
                ObjectGuid const mine = p->GetObjectGuid();
                Player& target = k == kSteps - 1 ? *second : *first;
                if (!atRead)
                {
                    SetShare(target, kHurt);
                    if (k == 1)
                    {
                        PutAura(p, kGlyph, p);
                    }
                    p->CastSpell(&target, kRejuvenation, true);
                    m_staged = Held(target, kRejuvenation, mine) && m_staged;
                    if (k == 2)
                    {
                        other->CastSpell(&target, kRegrowth, true);
                        m_staged = Held(target, kRegrowth, m_other) && m_staged;
                    }
                    m_from = m_rec.Packets().size();
                    Swiftmend(*p, target);
                    return;
                }
                int64 const healed = HealedSince(m_rec, m_from, *p, target, kSwiftmend);
                m_staged = healed > 0 && m_staged;
                if (k == 0)
                {
                    m_heal = healed;
                    m_hot = Held(target, kRejuvenation, mine) ? 1 : 0;
                }
                else if (k == 1)
                {
                    m_glyph = Held(target, kRejuvenation, mine) ? 1 : 0;
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                }
                else
                {
                    bool const used = !Held(target, kRegrowth, m_other) && Held(target, kRejuvenation, mine);
                    m_value = "heal=" + std::to_string(m_heal) + ",hot=" + std::to_string(m_hot) + ",glyph=" +
                              std::to_string(m_glyph) + ",other=" + (used ? "used" : "kept");
                    m_rec.Note(m_value);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_value.empty())
                {
                    return "INVALID(a friend, a heal over time or a Swiftmend did not land)";
                }
                bool const ok = m_value == "heal=14295,hot=0,glyph=1,other=used";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "Swiftmend heals for its own value and uses up the heal "
                       "over time with the least time left, none with the glyph)";
            }

        private:
            static constexpr uint32 kSwiftmend = 18562;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kHarmonyMastery = 77495;
            static constexpr int32 kHarmonyDirect = 10;
            static constexpr int32 kSpellPower = 10000;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kRegrowth = 8936;
            static constexpr uint32 kGlyph = 54824;
            static constexpr uint32 kHurt = 10;
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kSteps = 3;

            ObjectGuid m_first;
            ObjectGuid m_second;
            ObjectGuid m_other;
            std::string m_value;
            size_t m_from = 0;
            int64 m_heal = 0;
            int64 m_hot = 0;
            int64 m_glyph = 0;
            bool m_staged = false;

            /// His spell power to 10000 and Harmony's direct half to 10 percent (8 mastery); true when both hold.
            bool StageNumbers(Player& p)
            {
                bool const power = StageSpellPower(p, kSpellPower);
                Aura* harmony = p.Auras().GetAura(kHarmonyMastery, EFFECT_INDEX_0);
                if (!harmony)
                {
                    return false;
                }
                m_rec.Note("Harmony's direct half as learned: " + std::to_string(harmony->GetModifier()->m_amount));
                if (harmony->GetModifier()->m_amount != kHarmonyDirect)
                {
                    harmony->SetModifierValue(float(kHarmonyDirect));
                }
                return power;
            }

            /// `friendPlayer`'s health: `percent` of a maximum of a million, so that no heal here moves his place
            /// among the hurt.
            static void SetShare(Player& friendPlayer, uint32 percent)
            {
                friendPlayer.SetMaxHealth(kHealth);
                friendPlayer.SetHealth(kHealth / 100 * percent);
            }

            /// Swiftmend (18562) at `target` as the client casts it, its heal armed not to crit.
            void Swiftmend(Player& p, Unit& target)
            {
                ReadyCast(p, kSwiftmend);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                CastAsClient(&p, kSwiftmend, &target, 1);
            }

            /// The heals of `spell` he dealt since `from` on `target`, summed.
            static int64 HealedSince(Recorder const& log, size_t from, Unit const& caster, Unit const& target,
                                     uint32 spell)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                int64 sum = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog heal;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), heal) &&
                        heal.caster == caster.GetObjectGuid().GetRawValue() &&
                        heal.target == target.GetObjectGuid().GetRawValue() && heal.spell == spell)
                    {
                        sum += int64(heal.heal);
                    }
                }
                return sum;
            }

            static bool Held(Unit const& unit, uint32 spell, ObjectGuid caster)
            {
                return unit.Auras().GetSpellAuraHolder(spell, caster) != NULL;
            }
        };

        /**
         * S2542 `druid-firebloom`: the same druid with the tier 12 four piece bonus (99015) casts Swiftmend on a friend
         * at 30 percent health who holds his Rejuvenation. Beside that friend stand one at 40 and one at 70 percent,
         * and 20 yards from him one at 20 percent.
         *
         * `b=<heals of 99017 on the friend at 40 percent>,c=<at 70>,d=<20 yards away>`. OK at `b=14295,c=0,d=0`: the
         * whole Swiftmend, once, on the most hurt other member within 15 yards. BUG on a tree with no rule for the
         * bonus: `b=0,c=0,d=0`.
         */
        class DruidFirebloom : public DruidProofScenario
        {
        public:
            DruidFirebloom() : DruidProofScenario("druid-firebloom", 2542, "druidFirebloom") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<uint32> KitSpells() const override { return { kRejuvenation }; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 99015: 26 fields, fnv b4225a97
{ 99015, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99017: 26 fields, fnv 50c6b6c3
{ 99017, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 18 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                if (!atRead)
                {
                    Cast(*p);
                    return;
                }
                std::vector<Player*> friends;
                for (ObjectGuid guid : m_friends)
                {
                    if (Player* found = sPlayerRegistry.Find(guid))
                    {
                        friends.push_back(found);
                    }
                }
                if (!m_staged || friends.size() != kFriends)
                {
                    return;
                }
                m_staged = HealedSince(m_rec, m_from, *p, *friends[0], kSwiftmend) > 0;
                m_value = "b=" + std::to_string(HealedSince(m_rec, m_from, *p, *friends[1], kFirebloom)) +
                          ",c=" + std::to_string(HealedSince(m_rec, m_from, *p, *friends[2], kFirebloom)) +
                          ",d=" + std::to_string(HealedSince(m_rec, m_from, *p, *friends[3], kFirebloom));
                m_rec.Note(m_value);
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_value.empty())
                {
                    return "INVALID(a friend, his Rejuvenation or the Swiftmend did not land)";
                }
                bool const ok = m_value == "b=14295,c=0,d=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "with the four piece bonus Swiftmend also heals the most "
                       "hurt other member within 15 yards for the same amount)";
            }

        private:
            static constexpr uint32 kSwiftmend = 18562;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kHarmonyMastery = 77495;
            static constexpr int32 kHarmonyDirect = 10;
            static constexpr int32 kSpellPower = 10000;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kBonus = 99015;
            static constexpr uint32 kFirebloom = 99017;
            static constexpr uint32 kFriends = 4;
            static constexpr uint32 kShares[kFriends] = { 30, 40, 70, 20 };
            static constexpr float kFarSide = 24.0f;       ///< yards to his side: 20 from the first friend
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kSteps = 1;

            std::vector<ObjectGuid> m_friends;
            std::string m_value;
            size_t m_from = 0;
            bool m_staged = false;

            /// His spell power to 10000 and Harmony's direct half to 10 percent (8 mastery); true when both hold.
            bool StageNumbers(Player& p)
            {
                bool const power = StageSpellPower(p, kSpellPower);
                Aura* harmony = p.Auras().GetAura(kHarmonyMastery, EFFECT_INDEX_0);
                if (!harmony)
                {
                    return false;
                }
                m_rec.Note("Harmony's direct half as learned: " + std::to_string(harmony->GetModifier()->m_amount));
                if (harmony->GetModifier()->m_amount != kHarmonyDirect)
                {
                    harmony->SetModifierValue(float(kHarmonyDirect));
                }
                return power;
            }

            /// `friendPlayer`'s health: `percent` of a maximum of a million, so that no heal here moves his place
            /// among the hurt.
            static void SetShare(Player& friendPlayer, uint32 percent)
            {
                friendPlayer.SetMaxHealth(kHealth);
                friendPlayer.SetHealth(kHealth / 100 * percent);
            }

            /// Swiftmend (18562) at `target` as the client casts it, its heal armed not to crit.
            void Swiftmend(Player& p, Unit& target)
            {
                ReadyCast(p, kSwiftmend);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                CastAsClient(&p, kSwiftmend, &target, 1);
            }

            /// The heals of `spell` he dealt since `from` on `target`, summed.
            static int64 HealedSince(Recorder const& log, size_t from, Unit const& caster, Unit const& target,
                                     uint32 spell)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                int64 sum = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog heal;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), heal) &&
                        heal.caster == caster.GetObjectGuid().GetRawValue() &&
                        heal.target == target.GetObjectGuid().GetRawValue() && heal.spell == spell)
                    {
                        sum += int64(heal.heal);
                    }
                }
                return sum;
            }

            /// The four friends, the bonus, the Rejuvenation and the Swiftmend.
            void Cast(Player& p)
            {
                std::vector<Player*> friends;
                for (uint32 percent : kShares)
                {
                    if (Player* mate = FriendCaster(CLASS_WARRIOR))
                    {
                        SetShare(*mate, percent);
                        m_friends.push_back(mate->GetObjectGuid());
                        friends.push_back(mate);
                    }
                }
                if (friends.size() != kFriends || !StageNumbers(p))
                {
                    return;
                }
                float const y = P0.y + kFarSide;
                friends[3]->GetMap()->PlayerRelocation(friends[3], P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing());
                PutAura(&p, kBonus, &p);
                p.CastSpell(friends[0], kRejuvenation, true);
                m_staged = p.Auras().HasAura(kBonus) && friends[0]->Auras().HasAura(kRejuvenation);
                m_from = m_rec.Packets().size();
                Swiftmend(p, *friends[0]);
            }
        };
    }

    void RegisterDruidSwiftmendScenarios(Runner& r)
    {
        r.Register(new DruidSwiftmend());
        r.Register(new DruidFirebloom());
    }
}
