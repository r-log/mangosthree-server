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

#include "scenarios/paladin/PaladinScenarioHelpers.h"
#include "DBCStores.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinHolyRadiance.cpp
 * @brief The scenario of Holy Radiance (2041): the heal of the friend and the allies around him, the three pulses each
 * second after it, and the share each ally takes past six.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2041 casts or puts on him beyond the base prints (the seals, the auras and
        /// what they trigger): Holy Radiance (82327), its pulse (86452) and the crit aura (23434), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& HolyRadiancePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 82327: 72 fields, fnv bdf01644
{ 82327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 48 }, { "eff1.EffectBonusCoefficient", 1048877990 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 63 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86452: 26 fields, fnv ac1a9d42
{ 86452, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1027906470 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The scaled base of effect `eff` of `spellId` for a caster of `level`, as Unit::CalculateSpellDamage reckons
        /// it: the class table's value with the cast-time and the nerf factors, times the effect's coefficient (a heal
        /// effect keeps the integer part), and the half range of its roll (the base runs from `mid - half` to `mid +
        /// half`).
        struct ScaledBase
        {
            bool ok = false;
            int32 mid = 0;
            int32 half = 0;
            float coefficient = 0.0f;       ///< the effect's spell power coefficient
        };

        ScaledBase ScaledBaseOf(uint32 spellId, SpellEffectIndex eff, uint32 level)
        {
            ScaledBase out;
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            SpellScalingEntry const* scaling = spell ? spell->GetSpellScaling() : NULL;
            SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(eff) : NULL;
            if (!scaling || !effect || !scaling->IsScalableEffect(eff))
            {
                return out;
            }
            uint32 const classRow = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : uint32(scaling->Class - 1);
            GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(classRow * GT_MAX_LEVEL + level - 1);
            if (!gt)
            {
                return out;
            }
            float scale = gt->value;
            if (uint32(scaling->CastTimeMax) > 0 && uint32(scaling->CastTimeMaxLevel) > level)
            {
                scale *= float(scaling->CastTimeMin + float(level - 1) * (scaling->CastTimeMax - scaling->CastTimeMin) /
                               (scaling->CastTimeMaxLevel - 1)) / float(scaling->CastTimeMax);
            }
            if (uint32(scaling->NerfMaxLevel) > level)
            {
                scale *= (1.0f - scaling->NerfFactor) * (level - 1) / (scaling->NerfMaxLevel - 1) + scaling->NerfFactor;
            }
            out.mid = int32(scaling->Coefficient[eff] * scale);
            out.half = int32(scaling->Coefficient[eff] * scale * scaling->Variance[eff]) / 2;
            out.coefficient = effect->EffectBonusCoefficient;
            out.ok = true;
            return out;
        }

        /**
         * S2041 `paladin-holy-radiance`: a level 85 human paladin with no talents and no gear, taught Holy Radiance
         * (82327), his spell crit taken to none (the crit aura 23434 at -100), seven level 85 human mages behind him
         * (4 yards, 1.5 yards apart across his side: the harness holds eight player guids, his the first) and the Camel
         * three yards ahead. All the mages stand within 5 yards of the fourth, whom he casts at, and he within 4. Two
         * steps 9 s apart, each acting at its start with his mana full, the cast made as the cast handler makes it
         * (CastAsHandler, 3 s) and every unit at half its health:
         *  - 0: all but the fourth and fifth mage made hostile to him by call (faction 14), so that Holy Radiance's
         *    area of 10 yards around the fourth takes three allies: the fourth, the fifth and himself;
         *  - 1: their factions given back, so that the same cast takes eight: the seven mages and himself.
         * Each step holds the first heal (82327 at 3 s) and the three pulses (86452 at 1, 2 and 3 s after the aura
         * lands) on every ally. A heal is judged in the band of its effect: the scaled value of the effect at level 85
         * (82327's second effect: the class 4 table's value times 2.59, with the roll the variance 0.2 gives; the
         * pulse: the class 2 table's value times 0.479, no roll), his spell power share, his healing-done percents and
         * the percent the spell modifiers make of 100, times the share each ally takes, 1 for up to six allies and 6 /
         * n for n allies past six (82327's text, "beyond 6"), with a slack of 1.5 percent and 4 points.
         *
         * `holyRadiance`: `healed=<allies healed in step 0>/<in step 1>,pulses=<pulse logs in step 0>/<in step 1>,
         * split=<yes|no>/<yes|no>`, where `split` is whether every heal of the step lay in its band. OK at
         * `healed=3/8,pulses=9/24,split=yes/yes`: the first heal and three pulses on each ally, whole for three allies
         * and at 6 / 8 of the whole for eight. At the W1 master the pulses are never cast and every ally takes the
         * whole heal: `healed=3/8,pulses=0/0,split=yes/no` (BUG).
         */
        class PaladinHolyRadiance : public PaladinProofScenario
        {
        public:
            PaladinHolyRadiance() : PaladinProofScenario("paladin-holy-radiance", 2041, "holyRadiance") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHolyRadiance }; }

            /// His heals and their pulses are declared.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (p.HasAura(kCritAura) ? "held" : "not held"));
                m_friends.clear();
                for (uint32 i = 0; i < kFriends; ++i)
                {
                    float const x = P0.x - kBehind;
                    float const y = P0.y + (float(i) - float(kFriends - 1) / 2.0f) * kSpacing;
                    Load(x, y);
                    if (Player* mate = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                    {
                        mate->SetLevel(kFriendLevel);
                        mate->InitStatsForLevel(true);
                        m_friends.push_back(mate->GetObjectGuid());
                        m_native.push_back(mate->getFaction());
                    }
                }
                m_rec.Note(U(uint32(m_friends.size())) + " of " + U(kFriends) + " friends spawned");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return HolyRadiancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["friends"] = int64(m_friends.size());
                if (m_friends.size() != kFriends)
                {
                    m_rec.Note("the friends were not all spawned");
                    return;
                }
                // step 0: the fourth and the fifth stay his allies; step 1: every one is
                uint32 friendly = 0;
                for (uint32 i = 0; i < kFriends; ++i)
                {
                    Player* mate = sPlayerRegistry.Find(m_friends[i]);
                    if (!mate)
                    {
                        continue;
                    }
                    bool const ally = k == 1 || i == kTarget || i == kTarget + 1;
                    mate->setFaction(ally ? m_native[i] : kHostileFaction);
                    mate->SetHealth(mate->GetMaxHealth() / 2);
                    friendly += p->IsFriendlyTo(mate) ? 1 : 0;
                }
                reads["friendly"] = friendly;
                p->SetHealth(p->GetMaxHealth() / 2);
                ReadyAgain(*p, kHolyRadiance);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                KeepTerms(*p, reads);
                Player* target = sPlayerRegistry.Find(m_friends[kTarget]);
                reads["cast"] = target ? int64(CastAsHandler(p, kHolyRadiance, target, uint8(k + 1))) : 0;
                m_rec.Note("step " + U(k) + ": Holy Radiance at his fourth friend with " + std::to_string(friendly) +
                           " of the seven his allies: cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (m_friends.size() != kFriends || Kept(st, 0, "friendly") != 2 || Kept(st, 1, "friendly") != 7)
                {
                    return "INVALID(the seven friends were not staged, or the allies of each step were not the two "
                           "and the seven wanted: " + std::to_string(Kept(st, 0, "friendly")) + " and " +
                           std::to_string(Kept(st, 1, "friendly")) + ")";
                }
                if (Kept(st, 0, "cast") != int64(kHolyRadiance) || Kept(st, 1, "cast") != int64(kHolyRadiance) ||
                    Kept(st, 0, "term") != 1)
                {
                    return "INVALID(a cast was refused by the spellbook, or the data did not hold the scaled values)";
                }
                std::vector<Heal> const logs = HealLogs(st.player.GetRawValue());
                uint32 healed[kSteps] = {};
                uint32 pulses[kSteps] = {};
                bool whole[kSteps] = { true, true };
                bool eachOnce[kSteps] = { true, true };
                std::string amounts;
                for (uint32 s = 0; s < kSteps; ++s)
                {
                    std::map<uint64, std::pair<uint32, uint32> > perUnit;      // first heals, pulses
                    uint32 const allies = s == 0 ? 3 : 8;
                    double const share = allies > kFullTargets ? double(kFullTargets) / double(allies) : 1.0;
                    for (Heal const& heal : logs)
                    {
                        if (heal.step != s)
                        {
                            continue;
                        }
                        (heal.pulse ? perUnit[heal.target].second : perUnit[heal.target].first)++;
                        pulses[s] += heal.pulse ? 1 : 0;
                        if (!heal.crit)
                        {
                            whole[s] = whole[s] && InBand(st, s, heal, share);
                        }
                        amounts += (amounts.empty() ? "" : ",") + std::to_string(s + 1) + (heal.pulse ? "p" : "h") +
                                   "=" + std::to_string(heal.amount);
                    }
                    healed[s] = uint32(perUnit.size());
                    for (std::map<uint64, std::pair<uint32, uint32> >::const_iterator i = perUnit.begin();
                         i != perUnit.end(); ++i)
                    {
                        eachOnce[s] = eachOnce[s] && i->second.first == 1 && i->second.second == kPulses;
                    }
                }
                std::string const value = "healed=" + U(healed[0]) + "/" + U(healed[1]) + ",pulses=" + U(pulses[0]) +
                                          "/" + U(pulses[1]) + ",split=" + Word(whole[0]) + "/" + Word(whole[1]);
                bool const ok = healed[0] == 3 && healed[1] == 8 && pulses[0] == 3 * kPulses &&
                                pulses[1] == 8 * kPulses && whole[0] && whole[1] && eachOnce[0] && eachOnce[1];
                std::string const detail =
                    "cast at his fourth friend with three allies in the area (the fourth, the fifth and himself) the "
                    "first heal and " + U(kPulses) + " pulses reach each ally, each heal whole; cast again with eight "
                    "(the seven friends and himself) each of the eight takes the first heal and " + U(kPulses) +
                    " pulses, each heal at 6 / 8 of the whole (each ally's heals once and its pulses " + U(kPulses) +
                    " times: " + Word(eachOnce[0] && eachOnce[1]) + "); the first heals and pulses by step: " +
                    (amounts.empty() ? std::string("none") : amounts);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHolyRadiance = 82327;
            static constexpr uint32 kPulse = 86452;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kFriends = 7;                   ///< the harness's eight player guids, his the first
            static constexpr uint32 kTarget = 3;                    ///< the friend he casts at: the middle one of seven
            static constexpr float kBehind = 4.0f;
            static constexpr float kSpacing = 1.5f;
            /// The faction a friend is given while he is no ally: Monster, hostile to every player.
            static constexpr uint32 kHostileFaction = 14;
            /// The most allies each heal reaches in full: 82327's text, "beyond 6".
            static constexpr uint32 kFullTargets = 6;
            /// The pulses of the 3 s aura, one a second.
            static constexpr uint32 kPulses = 3;
            /// A step holds the 3 s cast, the aura's 3 s and a margin.
            static constexpr uint32 kStepMs = 9000;
            static constexpr uint32 kSteps = 2;

            std::vector<ObjectGuid> m_friends;
            std::vector<uint32> m_native;           ///< each friend's own faction

            /// One heal log of his: the 0-based step whose windows hold it, the unit healed, whether it is a pulse's
            /// (86452) or the first heal's (82327), the heal with what a shield took, and whether it crit.
            struct Heal
            {
                uint32 step = 0;
                uint64 target = 0;
                bool pulse = false;
                int64 amount = 0;
                bool crit = false;
            };

            /// What the act reads of the terms of both heals, kept in `reads`: the mid and the half roll of each
            /// effect, his healing power, the share it gives each (the effect's coefficient), the done percents
            /// (thousandths) and the percent the spell modifiers of each spell make of 100. `term` is 1 when the data
            /// held the scaled values.
            void KeepTerms(Player& p, std::map<std::string, int64>& reads)
            {
                ScaledBase const first = ScaledBaseOf(kHolyRadiance, EFFECT_INDEX_1, p.getLevel());
                ScaledBase const pulse = ScaledBaseOf(kPulse, EFFECT_INDEX_0, p.getLevel());
                reads["term"] = first.ok && pulse.ok ? 1 : 0;
                int32 const power = std::max(p.SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY), 0);
                float done = 1.0f;
                Unit::AuraList const& percents = p.GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (Unit::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                }
                float firstMod = 100.0f;
                float pulseMod = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kHolyRadiance, SPELLMOD_DAMAGE, firstMod);
                    mods->ApplySpellMod(kPulse, SPELLMOD_DAMAGE, pulseMod);
                }
                reads["firstMid"] = first.mid;
                reads["firstHalf"] = first.half;
                reads["firstShare"] = int64(int32(float(power) * first.coefficient));
                reads["pulseMid"] = pulse.mid;
                reads["pulseHalf"] = pulse.half;
                reads["pulseShare"] = int64(int32(float(power) * pulse.coefficient));
                reads["done"] = int64(std::lround(done * 1000.0f));
                reads["firstMod"] = int64(std::lround(firstMod));
                reads["pulseMod"] = int64(std::lround(pulseMod));
                m_rec.Note("his healing power " + std::to_string(power) + "; the first heal's scaled base " +
                           std::to_string(first.mid) + " (a roll of " + std::to_string(first.half) + " either way), "
                           "the pulse's " + std::to_string(pulse.mid) + "; his done percents " +
                           std::to_string(reads["done"]) + " thousandths");
            }

            /// Whether `heal` of step `s` lies in its band for `share` of the whole: `(mid +- half + the spell power
            /// share) x the done percents x the modifiers' percent x share`, with a slack of 1.5 percent and 4 points.
            static bool InBand(St const& st, uint32 s, Heal const& heal, double share)
            {
                char const* mid = heal.pulse ? "pulseMid" : "firstMid";
                char const* half = heal.pulse ? "pulseHalf" : "firstHalf";
                char const* power = heal.pulse ? "pulseShare" : "firstShare";
                double const factor = double(Kept(st, s, "done")) / 1000.0 *
                                      double(Kept(st, s, heal.pulse ? "pulseMod" : "firstMod")) / 100.0 * share;
                double const centre = double(Kept(st, s, mid) + Kept(st, s, power)) * factor;
                double const reach = double(Kept(st, s, half)) * factor + 0.015 * centre + 4.0;
                return std::fabs(double(heal.amount) - centre) <= reach;
            }

            /// Every heal log of his Holy Radiance (82327) and its pulse (86452) in the steps' windows, in order: the
            /// heal with what a shield took, before the overheal.
            std::vector<Heal> HealLogs(uint64 self) const
            {
                std::vector<Heal> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    unsigned int number = 0;
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        sscanf(packets[i].window.c_str(), "step%u", &number) == 1 && number > 0 &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        (log.spell == kHolyRadiance || log.spell == kPulse) && log.caster == self)
                    {
                        Heal heal;
                        heal.step = number - 1;
                        heal.target = log.target;
                        heal.pulse = log.spell == kPulse;
                        heal.amount = int64(log.heal) + int64(log.absorb);
                        heal.crit = log.critical != 0;
                        out.push_back(heal);
                    }
                }
                return out;
            }
        };
    }

    void RegisterPaladinHolyRadianceScenarios(Runner& r)
    {
        r.Register(new PaladinHolyRadiance());
    }
}
