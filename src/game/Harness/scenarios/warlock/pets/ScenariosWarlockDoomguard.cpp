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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDoomguard.cpp
 * @brief The Doomguard's scenario: Summon Doomguard (18540) cast by a warlock whose Bane of Doom is on the Camel.
 * Order 1323.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1323 `warlock-doomguard`: Summon Doomguard (18540) cast by a level 85 human warlock with no talents, Summon
         * Doomguard and Bane of Doom learned and Precision (13843, by call), with his Bane of Doom (603) on the Camel
         * ten yards ahead and Shadow Trance (17941, the proc of Nightfall, which makes his Shadow Bolt instant) put on
         * him by call. The Doomguard (creature 11859) stands seven and a half seconds, its casting state read every 100 ms.
         * Steps, each a wait whose act is named:
         *  1. at 0.3 s: his Bane of Doom on the Camel, Shadow Trance on him, then Summon Doomguard as the cast handler
         *     casts it; the step lasts 7.5 s, the sampled casts in it, two Doom Bolts of 3.0 s each in its windows;
         *  2. at 7.8 s: the Doomguards within 60 yards of him are counted, whether he still holds Shadow Trance and
         *     whether the Camel lost health are read, and the Doomguard is ended (Pet::Unsummon).
         *
         * `doomguard`: `doomguard=count=<the Doomguards at the end>,bolts=<the SPELL_GO packets of 85692>,time=<the cast
         * times the samples found a Doom Bolt cast with, in milliseconds, joined by +; none for no cast seen>,at-camel=<1
         * when every sample that found a Doom Bolt cast found the Camel the Doomguard's victim, 0 otherwise, - when none
         * did>,trance=<1 when he held Shadow Trance after the summon>/<at the end>,hurt=<1 when the Camel lost health>`.
         * OK when one Doomguard stands, it cast Doom Bolt at least twice, every cast the samples saw had the cast time the
         * engine gives a guardian of its level (PetCastMs: the client's scaling row gives 3.0 s from level 20; none
         * instant, which Shadow Trance would make of a Shadow Bolt of his) and the Camel for its victim, he holds Shadow
         * Trance at the end (Doom Bolt does not use it up) and the Camel lost health. The master has no AI for the
         * Doomguard that casts it: no casts (BUG).
         */
        class WarlockDoomguard : public WarlockGuardiansScenario
        {
        public:
            WarlockDoomguard() : WarlockGuardiansScenario("warlock-doomguard", 1323, "doomguard") {}

            void Prepare() override
            {
                m_player = ObjectGuid();
                m_camel = ObjectGuid();
                m_castTimes.clear();
                m_atCamel.clear();
                m_doomguardLevel = 0;
                WarlockGuardiansScenario::Prepare();
                for (uint32 i = 1; i <= kSamples; ++i)
                {
                    At(kFirstAtMs + i * kSampleMs, [this]() { Sample(); });
                }
            }

        protected:
            std::vector<uint32> Spells() const override { return { kSummonDoomguard, kBaneOfDoom }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 18540: 26 fields, fnv 813665b7
                    { 18540, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectTriggerSpell", 60478 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 60478: 26 fields, fnv c963618d
                    { 60478, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11859 }, { "eff0.EffectMiscValue_1", 61 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85692: 26 fields, fnv ef715569
                    { 85692, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067748164 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 603: 49 fields, fnv 410f86f8
                    { 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 17941: 26 fields, fnv c414789c
                    { 17941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_player = p.GetObjectGuid();
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    if (!camel)
                    {
                        m_rec.Note("the Camel is not staged");
                        return;
                    }
                    m_camel = camel->GetObjectGuid();
                    m_healthBefore = camel->GetHealth();
                    p->CastSpell(camel, kBaneOfDoom, true);
                    reads["doom"] = camel->Auras().GetSpellAuraHolder(kBaneOfDoom, p->GetObjectGuid()) ? 1 : 0;
                    PutAura(p, kShadowTrance);
                    reads["trance"] = Holds(p, kShadowTrance);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonDoomguard, p, uint8(k + 1)));
                    m_rec.Note(std::string("his Bane of Doom on the Camel: ") + (reads["doom"] ? "held" : "not held") + "; Shadow Trance: " +
                               (reads["trance"] ? "held" : "not held") + "; Summon Doomguard cast " + U(uint32(reads["cast"])));
                    return;
                }
                reads["count"] = int64(Alive(p, kDoomguardEntry).size());
                reads["trance"] = Holds(p, kShadowTrance);
                reads["hurt"] = camel && camel->GetHealth() < m_healthBefore ? 1 : 0;
                m_rec.Note(U(uint32(reads["count"])) + " Doomguards; Shadow Trance " + (reads["trance"] ? "still held" : "gone") + "; the Camel " +
                           (reads["hurt"] ? "lost health" : "lost none"));
                EndGuardians(p, kDoomguardEntry);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = Kept(st, kSummonStep, "ran") == 1 && Kept(st, kEndStep, "ran") == 1;
                ran = ran && Kept(st, kSummonStep, "doom") == 1 && Kept(st, kSummonStep, "trance") == 1 &&
                      Kept(st, kSummonStep, "cast") == int64(kSummonDoomguard);

                // what the samples that found a Doom Bolt cast saw: its cast times and whether the Camel was the victim
                std::vector<int> times;
                uint32 casting = 0, atCamel = 0;
                for (size_t i = 0; i < m_castTimes.size(); ++i)
                {
                    if (m_castTimes[i] < 0)
                    {
                        continue;
                    }
                    ++casting;
                    atCamel += m_atCamel[i] ? 1 : 0;
                    if (std::find(times.begin(), times.end(), m_castTimes[i]) == times.end())
                    {
                        times.push_back(m_castTimes[i]);
                    }
                }
                std::sort(times.begin(), times.end());
                std::string timeText;
                for (size_t i = 0; i < times.size(); ++i)
                {
                    timeText += (i ? "+" : "") + std::to_string(times[i]);
                }
                uint32 const went = WentIn(st, kSummonStep, kDoomBolt);
                std::string const value = "doomguard=count=" + std::to_string(Kept(st, kEndStep, "count")) + ",bolts=" + U(went) +
                                          ",time=" + (timeText.empty() ? std::string("none") : timeText) +
                                          ",at-camel=" + (casting ? std::string(atCamel == casting ? "1" : "0") : std::string("-")) +
                                          ",trance=" + std::to_string(Kept(st, kSummonStep, "trance")) + "/" + std::to_string(Kept(st, kEndStep, "trance")) +
                                          ",hurt=" + std::to_string(Kept(st, kEndStep, "hurt"));
                bool const ok = ran && Kept(st, kEndStep, "count") == 1 && went >= 2 && times.size() == 1 && times[0] == PetCastMs(kDoomBolt, m_doomguardLevel) &&
                                casting > 0 && atCamel == casting && Kept(st, kEndStep, "trance") == 1 && Kept(st, kEndStep, "hurt") == 1;
                std::string const detail =
                    "the Doomguard casts Doom Bolt (" + U(kDoomBolt) + ", 3.0 s at its level) at the target that holds its owner's Bane of Doom (" + U(kBaneOfDoom) +
                    ") and his Shadow Trance (" + U(kShadowTrance) + ") neither shortens it nor is used up by it; the master has no AI that casts it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonDoomguard = 18540;
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kShadowTrance = 17941;
            static constexpr uint32 kDoomBolt = 85692;
            static constexpr uint32 kDoomguardEntry = 11859;
            static constexpr uint32 kSampleMs = 100;
            static constexpr uint32 kSamples = 76;              ///< the samples of the 7.5 s after the act

            static constexpr uint32 kRunMs = 7500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kEndStep = 1;
            static constexpr size_t kSteps = 2;

            ObjectGuid m_player;                                ///< the warlock
            ObjectGuid m_camel;                                 ///< the Camel
            uint32 m_healthBefore = 0;                          ///< the Camel's health at the act
            uint32 m_doomguardLevel = 0;                        ///< the Doomguard's level at the first sample that found it; 0 before
            std::vector<int> m_castTimes;                       ///< each sample: the cast time of the Doom Bolt the Doomguard is casting, -1 when it casts none
            std::vector<bool> m_atCamel;                        ///< each sample: the Doomguard's victim is the Camel

            /// The cast time in milliseconds the engine gives `spellId` for a caster whose guid is a pet's, at `level`:
            /// GetSpellCastTime (SpellRules.cpp:173-188) takes a spell's SpellScaling row for a player or a caster with a
            /// pet guid (a guardian has one): CastTimeMin at level 1, CastTimeMin + (level - 1) * (CastTimeMax -
            /// CastTimeMin) / (CastTimeMaxLevel - 1) below CastTimeMaxLevel, CastTimeMax from it. Doom Bolt's row (629,
            /// the client's SpellScaling.dbc) is 1700, 3000 and level 20: the 1.7 s of its cast time index 90 is the
            /// level 1 value, 3.0 s is the Doomguard's at level 85, as Shadow Bolt's (686). -1 when the spell has no
            /// scaling row (the engine then reads the cast time index).
            static int PetCastMs(uint32 spellId, uint32 level)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!scaling || level == 0)
                {
                    return -1;
                }
                if (level == 1)
                {
                    return int(scaling->CastTimeMin);
                }
                if (level < scaling->CastTimeMaxLevel)
                {
                    return int(uint32(scaling->CastTimeMin + float(level - 1) *
                        (scaling->CastTimeMax - scaling->CastTimeMin) / (scaling->CastTimeMaxLevel - 1)));
                }
                return int(scaling->CastTimeMax);
            }

            /// One look at the Doomguard: the cast time of the Doom Bolt it is casting and whether its victim is the Camel.
            void Sample()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                Pet* doomguard = p ? p->FindGuardianWithEntry(kDoomguardEntry) : NULL;
                int castTime = -1;
                bool atCamel = false;
                if (doomguard)
                {
                    if (!m_doomguardLevel)
                    {
                        m_doomguardLevel = doomguard->getLevel();
                    }
                    Spell* spell = doomguard->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    if (spell && spell->m_spellInfo && spell->m_spellInfo->ID == kDoomBolt)
                    {
                        castTime = int(spell->GetCastTime());
                    }
                    Unit* victim = doomguard->getVictim();
                    atCamel = victim && victim->GetObjectGuid() == m_camel;
                }
                m_castTimes.push_back(castTime);
                m_atCamel.push_back(atCamel);
            }
        };
    }

    void RegisterWarlockDoomguardScenarios(Runner& r)
    {
        r.Register(new WarlockDoomguard());
    }
}
