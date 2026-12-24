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
#include "Harness/StagedWarriorScenario.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDeathStrike.cpp
 * @brief The scenarios of Death Strike's heal (2266, 2267): the share of the damage of the last 5 seconds with its
 * minimum, and Dark Succor and Improved Death Strike on that minimum.
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DeathStrikePrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 101568: 26 fields, fnv 36630506
{ 101568, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96279: 26 fields, fnv 0538f909
{ 96279, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.EffectTriggerSpell", 101568 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81138: 72 fields, fnv 527f42e9
{ 81138, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 45 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 77513: 49 fields, fnv f36ed01b
{ 77513, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1086849024 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 625 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77535: 26 fields, fnv fdcdaf3e
{ 77535, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63611: 49 fields, fnv 30594cec
{ 63611, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// What the two scenarios share: his health and presence, and one Death Strike with its outcome forced.
        class DeathStrikeBase : public DeathKnightProofScenario
        {
        public:
            DeathStrikeBase(char const* name, int order, char const* category)
                : DeathKnightProofScenario(name, order, category) {}

        protected:
            static constexpr uint32 kDeathStrike = 49998;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kHealth = 40000;

            std::vector<SpellPrint> Prints() const override { return DeathStrikePrints(); }
            std::vector<uint32> KitSpells() const override { return { kDeathStrike }; }
            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }

            /// A two-hander, the presence and the maximum health of 100000; true when all hold.
            bool Stand(Player& p, uint32 presence)
            {
                uint32 const main = HeldIn(p, EQUIPMENT_SLOT_MAINHAND);
                bool const armed = main == kTwoHander || main == kTwoHanderSpare || GiveTwoHander(p) != NULL;
                bool const held = EnterPresence(p, presence);
                return armed && held && StageMaxHealth(p, kMaxHealth) == kMaxHealth;
            }

            /// One Death Strike at the Camel from 40000 health; the health it gave back, and whether it went off.
            int64 Strike(Player& p, Creature& camel, Combat::ForcedOutcome hit, int64& went)
            {
                ReadyCast(p, kDeathStrike);
                p.SetHealth(kHealth);
                ArmStrike(p, hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kDeathStrike, false);
                went = CastsSince(m_rec, from, p, kDeathStrike);
                return int64(p.GetHealth()) - int64(kHealth);
            }
        };

        /**
         * S2266 `deathknight-death-strike-heal`: a level 85 human death knight in Frost Presence with a two-hander, his
         * maximum health 100000, and a Camel three yards ahead that strikes him by call. Each Death Strike is made at
         * 40000 health, and the health it gives back is read at once:
         *  - `none`: before any damage;
         *  - `lost`: after a blow of 50000;
         *  - `again`: at once, with no new damage;
         *  - `old`: after a blow of 50000 and 6 s;
         *  - `absorbed`: after a blow of 50000 of which a shield takes 45000;
         *  - `dodge`: after a blow of 50000, the strike dodged.
         *
         * OK at `none=7000,lost=10000,again=10000,old=7000,absorbed=7000,dodge=10000`: 20 percent of the damage of the
         * last 5 s, at least 7 percent of the maximum. At the base (BUG) the heal counts diseases: all 0.
         */
        class DeathKnightDeathStrikeHeal : public DeathStrikeBase
        {
        public:
            DeathKnightDeathStrikeHeal()
                : DeathStrikeBase("deathknight-death-strike-heal", 2266, "deathknightDeathStrikeHeal") {}

        protected:
            std::vector<Step> Steps() const override
            {
                // the second long wait lets the 5000 of `absorbed` age out before `dodge`
                return { Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kOldMs), Wait(kActMs), Wait(kOldMs),
                         Wait(kActMs) };
            }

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
                if (k == 0)
                {
                    reads["stand"] = Stand(*p, kFrostPresence) ? 1 : 0;
                    reads["enabler"] = Holds(p, kEnabler);
                }
                if (k == kOldBlow)
                {
                    reads["lost"] = Hurt(*camel, *p);
                    return;                             // the strike follows 6 s later
                }
                if (k == 1 || k == kDodged)
                {
                    reads["lost"] = Hurt(*camel, *p);
                }
                if (k == kShielded)
                {
                    PutAura(p, kShield, p);
                    if (SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kShield))
                    {
                        if (Aura* aura = holder->GetAuraByEffectIndex(EFFECT_INDEX_0))
                        {
                            aura->GetModifier()->m_amount = int32(kShieldTakes);
                        }
                    }
                    reads["lost"] = Hurt(*camel, *p);
                    p->Auras().RemoveAurasDueToSpell(kShield);
                }
                reads["heal"] = Strike(*p, *camel, k == kDodged ? Combat::ForcedOutcome::Dodge
                                                                : Combat::ForcedOutcome::Hit, reads["went"]);
                m_rec.Note("Death Strike " + U(k) + " at " + U(kHealth) + " health gives back " +
                           std::to_string(reads["heal"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 0, "stand") != 1 || Kept(st, 0, "enabler") != 1)
                {
                    return "INVALID(his weapon, presence, maximum health or Death Strike Enabler did not hold)";
                }
                for (uint32 k : { 0u, 1u, 2u, 4u, 5u, 6u })
                {
                    if (Kept(st, k, "went") != 1)
                    {
                        return "INVALID(Death Strike of step " + U(k) + " did not go off)";
                    }
                }
                if (Kept(st, 1, "lost") != kBlow || Kept(st, kOldBlow, "lost") != kBlow ||
                    Kept(st, kShielded, "lost") != kBlow - kShieldTakes || Kept(st, kDodged, "lost") != kBlow)
                {
                    return "INVALID(a blow did not take what it should)";
                }
                std::string const value =
                    "none=" + std::to_string(Kept(st, 0, "heal")) + ",lost=" + std::to_string(Kept(st, 1, "heal")) +
                    ",again=" + std::to_string(Kept(st, 2, "heal")) + ",old=" + std::to_string(Kept(st, 4, "heal")) +
                    ",absorbed=" + std::to_string(Kept(st, kShielded, "heal")) +
                    ",dodge=" + std::to_string(Kept(st, kDodged, "heal"));
                bool const ok = value == "none=7000,lost=10000,again=10000,old=7000,absorbed=7000,dodge=10000";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "20 percent of the damage of the last 5 s, at least 7 percent of 100000, on a dodge too; "
                       "absorbed and older damage do not count and a strike keeps the record)";
            }

        private:
            static constexpr uint32 kEnabler = 89832;
            static constexpr uint32 kShield = 17;       ///< Power Word: Shield
            static constexpr uint32 kBlow = 50000;
            static constexpr uint32 kShieldTakes = 45000;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kOldMs = 6000;
            static constexpr uint32 kOldBlow = 3;
            static constexpr uint32 kShielded = 5;
            static constexpr uint32 kDodged = 6;
            static constexpr size_t kSteps = 7;

            /// A blow of 50000 from the Camel at full health; the health it took.
            static int64 Hurt(Creature& camel, Player& p)
            {
                return StagedWarriorScenario::BlowAt(camel, p, kBlow, SPELL_SCHOOL_MASK_NORMAL).lost;
            }
        };

        /**
         * S2267 `deathknight-dark-succor`: the same stage with no damage taken; each Death Strike at 40000 of 100000
         * health:
         *  - `frost`: in Frost Presence with Dark Succor (101568) on him, and `buff`: whether it is still there;
         *  - `blood`: in Blood Presence with Dark Succor on him;
         *  - `improved`: in Frost Presence with Improved Death Strike 3/3 (81138) alone.
         *
         * OK at `frost=20000,buff=gone,blood=7000,improved=10150`: Dark Succor's 20 percent outside Blood Presence,
         * used up, and the talent's 45 percent on the 7000. At the base (BUG) `frost=0,buff=held,blood=0,improved=0`.
         */
        class DeathKnightDarkSuccor : public DeathStrikeBase
        {
        public:
            DeathKnightDarkSuccor() : DeathStrikeBase("deathknight-dark-succor", 2267, "deathknightDarkSuccor") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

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
                reads["stand"] = Stand(*p, k == 1 ? kBloodPresence : kFrostPresence) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kSuccor);
                if (k < 2)
                {
                    PutAura(p, kSuccor, p);
                    reads["put"] = Holds(p, kSuccor);
                }
                else
                {
                    PutAura(p, kImproved, p);
                    reads["put"] = Holds(p, kImproved);
                }
                reads["heal"] = Strike(*p, *camel, Combat::ForcedOutcome::Hit, reads["went"]);
                reads["buff"] = Holds(p, kSuccor);
                m_rec.Note("Death Strike " + U(k) + " gives back " + std::to_string(reads["heal"]) +
                           ", Dark Succor " + (reads["buff"] ? "held" : "gone"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "stand") != 1 || Kept(st, k, "put") != 1 || Kept(st, k, "went") != 1)
                    {
                        return "INVALID(the stage, the aura or the strike of step " + U(k) + " did not hold)";
                    }
                }
                std::string const value = "frost=" + std::to_string(Kept(st, 0, "heal")) +
                                          ",buff=" + (Kept(st, 0, "buff") ? "held" : "gone") +
                                          ",blood=" + std::to_string(Kept(st, 1, "heal")) +
                                          ",improved=" + std::to_string(Kept(st, 2, "heal"));
                bool const ok = value == "frost=20000,buff=gone,blood=7000,improved=10150";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Dark Succor raises the minimum to 20 percent outside Blood Presence and is used up; Improved "
                       "Death Strike raises the heal by 45 percent)";
            }

        private:
            static constexpr uint32 kSuccor = 101568;
            static constexpr uint32 kImproved = 81138;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterDeathKnightDeathStrikeScenarios(Runner& r)
    {
        r.Register(new DeathKnightDeathStrikeHeal());
        r.Register(new DeathKnightDarkSuccor());
    }
}
