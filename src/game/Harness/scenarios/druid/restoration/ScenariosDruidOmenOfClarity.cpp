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
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidOmenOfClarity.cpp
 * @brief Clearcasting (2424): which casts spend it, and whose auto-attacks start it.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2424 `druid-clearcasting`: Clearcasting (16870) is put on a druid before each of five triggered casts:
         * Shadowmeld (58984), Moonfire (8921) on the Camel, Wild Mushroom's own damage (78777, at the Camel's feet),
         * Wrath (5176) and Shred (5221) from behind. Each reads `spent` or `kept`. Then he learns Omen of Clarity
         * (16864), its roll is forced to land and one white swing of his hits, without Mangle (33876) and with it:
         * `swing` says whether it started Clearcasting each time.
         *
         * OK at `racial=kept,moonfire=kept,free=kept,wrath=spent,shred=spent,swing=no/yes` (the client's text: the next
         * cast that costs mana, rage or energy; auto-attacks for a Feral druid). BUG when a racial and a spell with no
         * cost spend it and any druid's swing starts it: `racial=spent,moonfire=kept,free=spent,wrath=spent,
         * shred=spent,swing=yes/yes`.
         */
        class DruidOmenOfClarity : public DruidProofScenario
        {
        public:
            DruidOmenOfClarity() : DruidProofScenario("druid-clearcasting", 2424, "clearcasting") {}

        protected:
            bool TakesDamage() const override { return true; }      // his casts draw the Camel

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16864: 26 fields, fnv 18976111
{ 16864, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16870 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16870: 26 fields, fnv 0f08cd48
{ 16870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4512125146085997 }, { "eff0.EffectSpellClassMask.Flags2", 465830912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58984: 72 fields, fnv 27d56a72
{ 58984, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 103 }, { "eff0.EffectBasePoints", -90000000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectRadiusIndex_1", 12 }, { "eff1.ImplicitTarget_0", 18 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 16 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1084227584 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78777: 26 fields, fnv ee360cdb
{ 78777, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1058696017 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 29 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5176: 49 fields, fnv 271acc0b
{ 5176, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063323173 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 13 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);

                Ready(*p, reads, "racial");
                p->CastSpell(p, kShadowmeld, true);
                reads["racialWent"] = Holds(p, kShadowmeld);
                Spent(*p, reads, "racial");

                Ready(*p, reads, "moonfire");
                p->CastSpell(camel, kMoonfire, true);
                reads["moonfireWent"] = Holds(camel, kMoonfire);
                Spent(*p, reads, "moonfire");

                Ready(*p, reads, "free");
                size_t from = m_rec.Packets().size();
                p->CastSpell(camel->Where().X(), camel->Where().Y(), camel->Where().Z(), kMushroomDamage, true);
                reads["freeWent"] = HitsSince(m_rec, from, kMushroomDamage) ? 1 : 0;
                Spent(*p, reads, "free");

                Ready(*p, reads, "wrath");
                from = m_rec.Packets().size();
                p->CastSpell(camel, kWrath, true);
                reads["wrathWent"] = CastsSince(m_rec, from, *p, kWrath) == 1 ? 1 : 0;
                Spent(*p, reads, "wrath");

                TurnAway(*camel, *p);                               // Shred is from behind
                Ready(*p, reads, "shred");
                from = m_rec.Packets().size();
                p->CastSpell(camel, kShred, true);
                reads["shredWent"] = CastsSince(m_rec, from, *p, kShred) == 1 ? 1 : 0;
                Spent(*p, reads, "shred");
                p->Combat().AttackStop();

                p->learnSpell(kOmen, false);
                reads["omen"] = Holds(p, kOmen);
                reads["swingPlain"] = Swing(*p, *camel, reads, "plainWent");
                p->learnSpell(kMangle, false);
                reads["known"] = p->HasSpell(kMangle) ? 1 : 0;
                reads["swingFeral"] = Swing(*p, *camel, reads, "feralWent");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                std::string value;
                for (char const* name : { "racial", "moonfire", "free", "wrath", "shred" })
                {
                    std::string const key(name);
                    if (Kept(st, 0, (key + "Held").c_str()) != 1 || Kept(st, 0, (key + "Went").c_str()) != 1)
                    {
                        return "INVALID(Clearcasting did not hold before the " + key + " cast, or the cast did not go)";
                    }
                    value += key + "=" + (Kept(st, 0, name) == 1 ? "spent" : "kept") + ",";
                }
                if (Kept(st, 0, "omen") != 1 || Kept(st, 0, "known") != 1 || Kept(st, 0, "plainWent") != 1 ||
                    Kept(st, 0, "feralWent") != 1)
                {
                    return "INVALID(Omen of Clarity or Mangle was not learned, or a swing did not land)";
                }
                value += std::string("swing=") + Word(Kept(st, 0, "swingPlain") == 1) + "/" +
                         Word(Kept(st, 0, "swingFeral") == 1);
                bool const ok = value == "racial=kept,moonfire=kept,free=kept,wrath=spent,shred=spent,swing=no/yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "only a cast that costs spends Clearcasting, and only a Feral druid's swings start it)";
            }

        private:
            static constexpr uint32 kClearcasting = 16870;
            static constexpr uint32 kOmen = 16864;
            static constexpr uint32 kShadowmeld = 58984;
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kMushroomDamage = 78777;
            static constexpr uint32 kWrath = 5176;
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kMangle = 33876;
            static constexpr uint32 kActMs = 2000;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr int32 kHeldMs = 15000;

            /// Clearcasting put on him afresh, kept as `<name>Held`; a hit of the cast is forced.
            void Ready(Player& p, std::map<std::string, int64>& reads, std::string const& name)
            {
                p.Auras().RemoveAurasDueToSpell(kClearcasting);
                PutReadyAura(&p, kClearcasting, kHeldMs);
                reads[name + "Held"] = Holds(&p, kClearcasting);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
            }

            /// The Camel turned on the spot, its back to him.
            static void TurnAway(Creature& camel, Player const& p)
            {
                float const x = camel.Where().X();
                float const y = camel.Where().Y();
                camel.NearTeleportTo(x, y, camel.Where().Z(), std::atan2(y - p.Where().Y(), x - p.Where().X()));
            }

            /// Under `name`, 1 when the cast spent the charge.
            void Spent(Player& p, std::map<std::string, int64>& reads, std::string const& name)
            {
                DropForced();
                reads[name] = 1 - Holds(&p, kClearcasting);
            }

            /// One white swing of his that hits, Omen of Clarity's roll forced to land; 1 when it started
            /// Clearcasting. `went` keeps whether the swing took health from the Camel.
            int64 Swing(Player& p, Creature& camel, std::map<std::string, int64>& reads, char const* went)
            {
                p.Auras().RemoveAurasDueToSpell(kClearcasting);
                DropForced();
                DropForcedProcs();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                ForceProcs(p, kOmen, true);
                reads[went] = StrikeRead(p, &camel).damage > 0 ? 1 : 0;
                DropForced();
                DropForcedProcs();
                return Holds(&p, kClearcasting);
            }
        };
    }

    void RegisterDruidOmenOfClarityScenarios(Runner& r)
    {
        r.Register(new DruidOmenOfClarity());
    }
}
