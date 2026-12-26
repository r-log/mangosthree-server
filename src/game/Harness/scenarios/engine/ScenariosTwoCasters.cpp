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

#include "Harness/StagedCasterScenario.h"
#include "entities/player/PlayerRegistry.h"

#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosTwoCasters.cpp
 * @brief The scenario of one spell's auras from two casters on one unit (2364): which stand side by side and which
 * replace each other.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2364 `aura-two-casters`: a level 85 human druid with no talents, a second one kSideYards to his side, a
         * Camel ten yards ahead with a million health and another kFarYards to its side. The spells are put on the
         * Camel by call, the druid's aura first and the second's after it, so each line shows what the second caster's
         * aura did to the first's. The class does not matter: the rule is the engine's. Steps:
         *  1. each from both and read, then taken off: Trauma (46857), Seal of Justice (20164), and Bane of Agony
         *     (980), which is read again after the druid's own Bane of Doom (603); each from both and read: Rend's
         *     bleed (94009), Serpent Sting (1978), Rejuvenation (774), which is read again after the druid's Swiftmend
         *     (18562, triggered; the Camel has his faction for that cast), and Haunt (48181), which is read again after
         *     the druid put his Haunt on the far Camel; then the druid's Rend once more;
         *  2. a second later: both cast Death and Decay (43265) and Corrosive Mist (33968), triggered, at the Camel's
         *     feet; the areas' holders read kGroundReadMs later;
         *  3. kTicksMs after step 1: the ticks each Rend has dealt.
         * Swiftmend comes before the ground areas: their damage makes the druid attack the Camel, and nobody can heal
         * the unit he attacks.
         *
         * Each name reads `<his held>/<the second's>`; after a `>`, the same after the druid's own next act. `again`
         * is the holders of Rend after his second application, `ticks` whether each Rend ticked. OK at
         * `rend=1/1,sting=1/1,rejuvenation=1/1,trauma=0/1,seal=0/1,bane=1/1>0/1,haunt=1/1>0/1,again=2,decay=1/1,
         * mist=0/1,ticks=yes/yes,swiftmend=0/1`: damage over time and the spells the client's data marks
         * (SPELL_ATTR_EX3_STACK_PER_CASTER: Serpent Sting, Rejuvenation, Haunt) stand once for each caster; any other
         * aura stands once on the unit, the later caster's (Trauma; a seal, though it only marks its holder; the Mist,
         * whose second aura takes resistance). What one caster replaces, moves or consumes is his own: the second's
         * Bane, Haunt and Rejuvenation stay. The retail 4.3.4 captures hold two casters' Rends, Serpent Stings and
         * Death and Decays on one unit, and show one Trauma take another's place. BUG on a tree that lets the later
         * caster's Rend, Serpent Sting, Rejuvenation or Haunt take the first's off (`rend=0/1`), or that removes by
         * the spell alone (`bane=1/1>0/0`).
         */
        class AuraTwoCasters : public StagedCasterScenario
        {
        public:
            AuraTwoCasters() : StagedCasterScenario("aura-two-casters", 2364, "twoCasters", CLASS_DRUID) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            bool Heals() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, kFarYards } }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kGroundMs), WaitRead(kTicksMs - kGroundMs, kGroundReadMs), Wait(kEndMs) };
            }

            void AfterStage(Player& /*p*/) override
            {
                m_second = ObjectGuid();
                float const y = P0.y + kSideYards;
                Load(P0.x, y);
                if (Player* second = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_DRUID))
                {
                    second->SetLevel(kLevel);
                    second->InitStatsForLevel(true);
                    m_second = second->GetObjectGuid();
                }
            }

            /// The spells the druids put and cast, the seal's judgement (20170), Death and Decay's strike (52212), and
            /// the Eclipse mastery driver (79577) every druid holds with the two spells it triggers (48517, 48518) and
            /// theirs (93430, 93431).
            std::vector<SpellPrint> Prints() const override
            {
                return {
// 46857: 26 fields, fnv 356a9ab8
{ 46857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20164: 26 fields, fnv 6de65eb7
{ 20164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20170 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20170: 49 fields, fnv 22c40ba2
{ 20170, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 191 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1978: 49 fields, fnv 44fb29fb
{ 1978, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectSpellClassMask.Flags", -8610318433772209657 }, { "eff1.EffectSpellClassMask.Flags2", 4440577 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 980: 49 fields, fnv 1bdfccfd
{ 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 603: 49 fields, fnv 410f86f8
{ 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48181: 72 fields, fnv 4258b409
{ 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 43265: 49 fields, fnv 569144cb
{ 43265, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 52212: 26 fields, fnv c2dc6efc
{ 52212, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33968: 49 fields, fnv f46616b1
{ 33968, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 29 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 101 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 29 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79577: 49 fields, fnv 18a81964
{ 79577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 328 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 48517 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 328 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectTriggerSpell", 48518 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48517: 49 fields, fnv a8458ac4
{ 48517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93430 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48518: 49 fields, fnv ebe63150
{ 48518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93431 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 93430: 26 fields, fnv ba87eed9
{ 93430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93431: 26 fields, fnv ba87eed9
{ 93431, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* second = sPlayerRegistry.Find(m_second);
                Creature* farCamel = st.targets.size() == kCamels ? Get(st.targets[1]) : NULL;
                if (!p || !camel || !second || !farCamel || k >= kSteps)
                {
                    m_rec.Note("the second druid or a Camel was not spawned");
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0 && !atRead)
                {
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    PutBoth(reads, *p, *second, *camel, kTrauma, "trauma");
                    camel->Auras().RemoveAurasDueToSpell(kTrauma);
                    PutBoth(reads, *p, *second, *camel, kSeal, "seal");
                    camel->Auras().RemoveAurasDueToSpell(kSeal);
                    PutBoth(reads, *p, *second, *camel, kBaneOfAgony, "bane");
                    PutAura(camel, kBaneOfDoom, p);
                    ReadBoth(reads, *p, *second, *camel, kBaneOfAgony, "baneAfter");
                    camel->Auras().RemoveAurasDueToSpell(kBaneOfAgony);
                    camel->Auras().RemoveAurasDueToSpell(kBaneOfDoom);

                    PutBoth(reads, *p, *second, *camel, kRend, "rend");
                    PutBoth(reads, *p, *second, *camel, kSerpentSting, "sting");
                    PutBoth(reads, *p, *second, *camel, kRejuvenation, "rejuvenation");
                    uint32 const native = camel->getFaction();
                    camel->setFaction(p->getFaction());
                    p->CastSpell(camel, kSwiftmend, true);
                    camel->setFaction(native);
                    ReadBoth(reads, *p, *second, *camel, kRejuvenation, "swiftmend");
                    PutBoth(reads, *p, *second, *camel, kHaunt, "haunt");
                    PutAura(farCamel, kHaunt, p);
                    ReadBoth(reads, *p, *second, *camel, kHaunt, "hauntAfter");
                    PutAura(camel, kRend, p);
                    reads["again"] = Holders(*camel, kRend);
                    m_rec.Note("his second Rend: " + std::to_string(reads["again"]) + " holders of Rend on the Camel");
                }
                else if (k == 1 && !atRead)
                {
                    Geometry::Placement const feet = camel->Where();
                    for (uint32 spell : { kDeathAndDecay, kCorrosiveMist })
                    {
                        p->CastSpell(feet.X(), feet.Y(), feet.Z(), spell, true);
                        second->CastSpell(feet.X(), feet.Y(), feet.Z(), spell, true);
                    }
                }
                else if (k == 1)
                {
                    ReadBoth(reads, *p, *second, *camel, kDeathAndDecay, "decay");
                    ReadBoth(reads, *p, *second, *camel, kCorrosiveMist, "mist");
                }
                else if (k == 2 && !atRead)
                {
                    reads["ticksA"] = Ticks(*camel, *p);
                    reads["ticksB"] = Ticks(*camel, *second);
                    m_rec.Note("the ticks of his Rend " + std::to_string(reads["ticksA"]) + ", of the second druid's " +
                               std::to_string(reads["ticksB"]) + " (-1: not on the Camel)");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || m_second.IsEmpty() || Kept(st, 2, "ticksA") == kUnread)
                {
                    return "INVALID(a step did not run, or the second druid or a Camel was not spawned)";
                }
                std::string const value =
                    "rend=" + Both(st, 0, "rend") + ",sting=" + Both(st, 0, "sting") + ",rejuvenation=" +
                    Both(st, 0, "rejuvenation") + ",trauma=" + Both(st, 0, "trauma") + ",seal=" + Both(st, 0, "seal") +
                    ",bane=" + Both(st, 0, "bane") + ">" + Both(st, 0, "baneAfter") + ",haunt=" + Both(st, 0, "haunt") +
                    ">" + Both(st, 0, "hauntAfter") + ",again=" + std::to_string(Kept(st, 0, "again")) + ",decay=" +
                    Both(st, 1, "decay") + ",mist=" + Both(st, 1, "mist") + ",ticks=" +
                    (Kept(st, 2, "ticksA") > 0 ? "yes" : "no") + "/" + (Kept(st, 2, "ticksB") > 0 ? "yes" : "no") +
                    ",swiftmend=" + Both(st, 0, "swiftmend");
                bool const ok = value == "rend=1/1,sting=1/1,rejuvenation=1/1,trauma=0/1,seal=0/1,bane=1/1>0/1,"
                                         "haunt=1/1>0/1,again=2,decay=1/1,mist=0/1,ticks=yes/yes,swiftmend=0/1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "damage over time and the spells the client marks stand once for each caster, any other aura "
                       "once on the unit, the later caster's; what one caster replaces, moves or consumes is his own)";
            }

        private:
            static constexpr uint32 kTrauma = 46857;
            static constexpr uint32 kSeal = 20164;
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kRend = 94009;
            static constexpr uint32 kSerpentSting = 1978;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kHaunt = 48181;
            static constexpr uint32 kDeathAndDecay = 43265;
            static constexpr uint32 kCorrosiveMist = 33968;
            static constexpr uint32 kSwiftmend = 18562;
            static constexpr uint32 kLevel = 85;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr float kSideYards = 3.0f;
            static constexpr float kFarYards = 25.0f;       ///< out of the ground areas' reach
            static constexpr uint32 kGroundMs = 1000;
            static constexpr uint32 kGroundReadMs = 1500;
            static constexpr uint32 kTicksMs = 4000;        ///< past Rend's first tick at 3 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr int64 kUnread = -2;
            static constexpr size_t kSteps = 3;
            static constexpr size_t kCamels = 2;

            ObjectGuid m_second;                            ///< the second druid, spawned after the stage

            /// What step `k` kept under `name`; kUnread when it kept nothing.
            static int64 Kept(St const& st, uint32 k, std::string const& name)
            {
                std::map<std::string, int64>::const_iterator const i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? kUnread : i->second;
            }

            /// 1 when `unit` holds `spell` from `caster`, else 0.
            static int64 Held(Unit const& unit, uint32 spell, Unit const& caster)
            {
                return unit.Auras().GetSpellAuraHolder(spell, caster.GetObjectGuid()) ? 1 : 0;
            }

            /// How many holders of `spell` `unit` has, whoever cast them.
            static int64 Holders(Unit const& unit, uint32 spell)
            {
                UnitAuras::SpellAuraHolderConstBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(spell);
                return int64(std::distance(bounds.first, bounds.second));
            }

            /// The ticks the Rend of `caster` on `camel` has dealt; -1 when he holds none there.
            static int64 Ticks(Creature const& camel, Unit const& caster)
            {
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kRend, caster.GetObjectGuid());
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetAuraTicks()) : -1;
            }

            /// Which of the two casters' `spell` the Camel holds, kept as `<name>A` and `<name>B`.
            void ReadBoth(std::map<std::string, int64>& reads, Player const& p, Player const& second,
                          Creature const& camel, uint32 spell, std::string const& name)
            {
                reads[name + "A"] = Held(camel, spell, p);
                reads[name + "B"] = Held(camel, spell, second);
                m_rec.Note(name + ": " + U(spell) + " on the Camel, his " + std::to_string(reads[name + "A"]) +
                           ", the second druid's " + std::to_string(reads[name + "B"]));
            }

            /// `spell` put on the Camel by the druid and then by the second, and read.
            void PutBoth(std::map<std::string, int64>& reads, Player& p, Player& second, Creature& camel, uint32 spell,
                         std::string const& name)
            {
                PutAura(&camel, spell, &p);
                PutAura(&camel, spell, &second);
                ReadBoth(reads, p, second, camel, spell, name);
            }

            /// The two reads step `k` kept under `name`, as `<his>/<the second's>`.
            static std::string Both(St const& st, uint32 k, std::string const& name)
            {
                return std::to_string(Kept(st, k, name + "A")) + "/" + std::to_string(Kept(st, k, name + "B"));
            }
        };
    }

    void RegisterTwoCastersScenarios(Runner& r)
    {
        r.Register(new AuraTwoCasters());
    }
}
