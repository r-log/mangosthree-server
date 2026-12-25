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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightHowlingBlast.cpp
 * @brief The scenarios of Howling Blast: its share on the other targets (2295) and Rime's free cast of it (2296).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& HowlingBlastPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        std::vector<SpellPrint> const& RimePrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
// 49188: 26 fields, fnv a82c8b1a
{ 49188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 59052 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59057: 26 fields, fnv a82c8b1a
{ 59057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 59052 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59052: 26 fields, fnv 83b9edb3
{ 59052, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934594 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50115: 26 fields, fnv dc00af51
{ 50115, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.EffectTriggerSpell", 50480 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50480: 26 fields, fnv 3ed98dac
{ 50480, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// `amount` in percent of `whole`, rounded; a value one point from 50 or 100 reads as that number.
        int64 BlastPercent(int64 amount, int64 whole)
        {
            if (whole <= 0)
            {
                return -1;
            }
            int64 const percent = (amount * 100 + whole / 2) / whole;
            for (int64 expected : { int64(50), int64(100) })
            {
                if (std::llabs(percent - expected) <= 1)
                {
                    return expected;
                }
            }
            return percent;
        }

        /**
         * S2295 `deathknight-howling-blast-targets`: three Camels within ten yards of one another and one Howling Blast
         * (49184) at the second, normal hits forced, his attack power staged to 10000; then again with 2000 more.
         *
         * `chosen`, `others`: each hit in percent of the chosen Camel's; `power`: the other two with the added attack
         * power. OK at `others=50/50,power=50/50`; at the base (BUG) every hit is a full one.
         */
        class DeathKnightHowlingBlastTargets : public DeathKnightProofScenario
        {
        public:
            DeathKnightHowlingBlastTargets()
                : DeathKnightProofScenario("deathknight-howling-blast-targets", 2295, "deathknightHowlingBlast") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return HowlingBlastPrints(); }
            std::vector<uint32> KitSpells() const override { return { kHowlingBlast }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 4.0f), std::make_pair(0.0f, -4.0f) };
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || st.targets.size() < 3)
                {
                    return;
                }
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    Creature* one = Get(guid);
                    if (!one)
                    {
                        return;
                    }
                    camels.push_back(one);
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                StageAttackPower(*p, kAttackPower);
                Blast(*p, camels, reads, "plain");
                StageAttackPower(*p, kAttackPower + kMorePower);
                Blast(*p, camels, reads, "power");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "plainHits") != 3 || Kept(st, 0, "powerHits") != 3 ||
                    Kept(st, 0, "powerChosen") <= Kept(st, 0, "plainChosen"))
                {
                    return "INVALID(Howling Blast did not hit all three Camels, or the attack power added nothing)";
                }
                std::string const value = "chosen=100,others=" + Others(st, "plain") + ",power=" + Others(st, "power");
                return value + (value == "chosen=100,others=50/50,power=50/50" ? "(OK: " : "(BUG: ") +
                       "every target but the chosen one takes half)";
            }

        private:
            static constexpr uint32 kHowlingBlast = 49184;
            static constexpr uint32 kAttackPower = 10000;
            static constexpr uint32 kMorePower = 2000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            static void StageAttackPower(Player& p, uint32 value)
            {
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE,
                                     float(value) - p.GetTotalAttackPowerValue(BASE_ATTACK), true);
            }

            static std::string Others(St const& st, std::string const& pass)
            {
                int64 const chosen = Kept(st, 0, (pass + "Chosen").c_str());
                return std::to_string(BlastPercent(Kept(st, 0, (pass + "First").c_str()), chosen)) + "/" +
                       std::to_string(BlastPercent(Kept(st, 0, (pass + "Third").c_str()), chosen));
            }

            /// One Howling Blast at the second Camel; the three damage lines kept under `pass`.
            void Blast(Player& p, std::vector<Creature*> const& camels, std::map<std::string, int64>& reads,
                       std::string const& pass)
            {
                for (Creature* one : camels)
                {
                    one->SetMaxHealth(kCamelHealth);
                    one->SetHealth(kCamelHealth);
                }
                ReadyCast(p, kHowlingBlast);
                DropForced();
                for (size_t n = 0; n < camels.size(); ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                p.CastSpell(camels[1], kHowlingBlast, false);
                DropForced();
                std::vector<HitLine> const hits = HitLinesSince(m_rec, from, { kHowlingBlast });
                reads[pass + "Hits"] = int64(hits.size());
                static char const* const names[] = { "First", "Chosen", "Third" };
                for (HitLine const& hit : hits)
                {
                    for (size_t i = 0; i < camels.size() && i < 3; ++i)
                    {
                        if (hit.target == camels[i]->GetObjectGuid().GetRawValue())
                        {
                            reads[pass + names[i]] = hit.amount;
                            m_rec.Note(pass + " Howling Blast on the " + names[i] + " Camel: " +
                                       std::to_string(hit.amount));
                        }
                    }
                }
            }
        };

        /**
         * S2296 `deathknight-rime-freezing-fog`: Rime (59057) and Chill of the Grave (50115), one Obliterate with a
         * two-hander and its proc roll forced to land, then one Howling Blast.
         *
         * `rolls`: the chance rolls of Rime the Obliterate made; `rune`: the runes Howling Blast used; `gain`: its
         * runic power in tenths; `left`: Freezing Fog (59052) held after it. OK at
         * `rolls=1,rune=0,gain=100,left=no`: the free cast gives no base runic power but does give Chill of the
         * Grave's.
         */
        class DeathKnightRimeFreezingFog : public DeathKnightProofScenario
        {
        public:
            DeathKnightRimeFreezingFog()
                : DeathKnightProofScenario("deathknight-rime-freezing-fog", 2296, "deathknightRimeFreezingFog") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return RimePrints(); }
            std::vector<uint32> KitSpells() const override { return { kObliterate, kHowlingBlast }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["armed"] = GiveTwoHander(*p) != NULL ? 1 : 0;
                p->CastSpell(p, kRime, true);
                p->CastSpell(p, kChillOfTheGrave, true);
                reads["held"] = Holds(p, kRime) + Holds(p, kChillOfTheGrave);

                ReadyCast(*p, kObliterate);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                DropForcedProcs();
                ForceProcs(*p, kRime, true);
                size_t const asked = ForcedProcs::LogSize();
                p->CastSpell(camel, kObliterate, false);
                DropForced();
                int64 rolls = 0;
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(asked))
                {
                    rolls += ask.aura == kRime ? 1 : 0;
                }
                reads["rolls"] = rolls;
                reads["fog"] = Holds(p, kFreezingFog);
                DropForcedProcs();

                ReadyCast(*p, kHowlingBlast);
                SetRunicPower(*p, 0);
                Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p->CastSpell(camel, kHowlingBlast, false);
                DropForced();
                reads["went"] = CastsSince(m_rec, from, *p, kHowlingBlast);
                RuneRead const runes = ReadRunes(*p);
                int64 used = 0;
                for (uint32 slot = 0; slot < MAX_RUNES; ++slot)
                {
                    used += (runes.ready & (1u << slot)) ? 0 : 1;
                }
                reads["rune"] = used;
                reads["gain"] = RunicPower(*p);
                reads["left"] = Holds(p, kFreezingFog);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "armed") != 1 || Kept(st, 0, "held") != 2 || Kept(st, 0, "fog") != 1 ||
                    Kept(st, 0, "went") != 1)
                {
                    return "INVALID(the weapon, the talents, Freezing Fog or Howling Blast did not hold)";
                }
                std::string const value = "rolls=" + std::to_string(Kept(st, 0, "rolls")) +
                                          ",rune=" + std::to_string(Kept(st, 0, "rune")) +
                                          ",gain=" + std::to_string(Kept(st, 0, "gain")) +
                                          ",left=" + Word(Kept(st, 0, "left") != 0);
                return value + (value == "rolls=1,rune=0,gain=100,left=no" ? "(OK: " : "(BUG: ") +
                       "the free Howling Blast uses no rune and gives Chill of the Grave's runic power)";
            }

        private:
            static constexpr uint32 kObliterate = 49020;
            static constexpr uint32 kHowlingBlast = 49184;
            static constexpr uint32 kRime = 59057;
            static constexpr uint32 kFreezingFog = 59052;
            static constexpr uint32 kChillOfTheGrave = 50115;
            static constexpr uint32 kActMs = 1500;
        };
    }

    void RegisterDeathKnightHowlingBlastScenarios(Runner& r)
    {
        r.Register(new DeathKnightHowlingBlastTargets());
        r.Register(new DeathKnightRimeFreezingFog());
    }
}
