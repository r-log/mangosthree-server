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
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightScourgeStrike.cpp
 * @brief The scenarios of Scourge Strike's Shadow part: its number (2338) and the procs of the strike (2339).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios stage (Spell.dbc).
        constexpr uint32 kStrike = 55090;
        constexpr uint32 kShadowPart = 70890;
        constexpr uint32 kBloodPlague = 55078;
        constexpr uint32 kFrostFever = 55095;
        constexpr uint32 kFire = 99000;
        constexpr uint32 kCamelHealth = 50000000;

        /// The lines one Scourge Strike made: the weapon hit (its damage and absorbed part), the Shadow part, the Fire.
        struct StrikeLines
        {
            int64 weapon = -1;              ///< the damage of the weapon hit's line, -1 without exactly one
            int64 shadow = 0;               ///< the damage of the Shadow part, 0 without a line
            uint32 fires = 0;               ///< the Fire lines
            int64 fire = 0;                 ///< their sum
        };

        /// What both scenarios share: the strike at the Camel and its lines.
        class DeathKnightScourgeStrikeBase : public DeathKnightProofScenario
        {
        public:
            DeathKnightScourgeStrikeBase(char const* name, int order, char const* category)
                : DeathKnightProofScenario(name, order, category) {}

        protected:
            /// One Scourge Strike at the Camel, its rolls forced: normal hits, a dodge behind the first hit roll when
            /// `dodgeBehind` (the roll a Shadow part that could be dodged would take).
            StrikeLines Strike(Player& p, Creature& camel, bool dodgeBehind = false)
            {
                ReadyCast(p, kStrike);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialHit,
                      dodgeBehind ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kStrike, false);
                DropForced();
                p.Combat().AttackStop();

                StrikeLines lines;
                uint32 weapons = 0;
                for (HitLine const& hit : HitLinesSince(m_rec, from, { kStrike, kShadowPart, kFire }))
                {
                    if (hit.spell == kStrike)
                    {
                        ++weapons;
                        lines.weapon = hit.amount;
                    }
                    else if (hit.spell == kShadowPart)
                    {
                        lines.shadow += hit.amount;
                    }
                    else
                    {
                        ++lines.fires;
                        lines.fire += hit.amount;
                    }
                }
                if (weapons != 1)
                {
                    lines.weapon = -1;
                }
                m_rec.Note("strike: weapon " + std::to_string(lines.weapon) + ", shadow " +
                           std::to_string(lines.shadow) + ", fire " + std::to_string(lines.fire) + " in " +
                           std::to_string(lines.fires));
                return lines;
            }

            /// The magic debuff `spell` on the Camel by a triggered cast that hits; whether it holds.
            static bool Debuff(Player& p, Creature& camel, uint32 spell)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
                DropForced();
                p.Combat().AttackStop();
                return Holds(&camel, spell) == 1;
            }

            /// The Camel back at 50 million health.
            static void Restore(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            /// `amount` in thousandths of `weapon`, rounded; a value within 2 of one of `expected` reads as that one.
            static int64 Thousandths(int64 amount, int64 weapon, std::vector<int64> const& expected)
            {
                if (weapon <= 0)
                {
                    return -1;
                }
                int64 const value = (amount * 1000 + weapon / 2) / weapon;
                for (int64 candidate : expected)
                {
                    if (std::llabs(value - candidate) <= 2)
                    {
                        return candidate;
                    }
                }
                return value;
            }
        };

        // --- 2338 --------------------------------------------------------------------------------------------------

        /**
         * S2338 `deathknight-scourge-strike-shadow`: a two-hander, the Unholy tree (Epidemic 49036), its damage held to
         * one value. The Shadow part 70890 in thousandths of the weapon hit's damage, one strike each: `one` with his
         * Blood Plague, then both his diseases for every later one: `two`; `glyph` 58642; `cinder` 53386; `dread`
         * Dreadblade 77515 at mastery 8 (its amount is noted: 20); `magic` 1490; `all` 18159 (+15 percent, every
         * school), both read against the weapon hit of the same strike; `absorbed`, a Power Word: Shield of half the
         * weapon hit on the Camel, read against the hit without it; `dodge`, a dodge armed behind the weapon hit's
         * roll; `killed`, the weapon hit kills, a guard that tells the two codes
         * apart in nothing (a dead Camel has lost its diseases).
         *
         * OK at `one=180,two=360,glyph=468,cinder=432,dread=432,magic=389,all=360,absorbed=360,dodge=360,killed=0`. At
         * the base (BUG)
         * `one=180,two=360,glyph=360,cinder=360,dread=360,magic=389,all=414,absorbed=180,dodge=0,killed=0`.
         */
        class DeathKnightScourgeStrikeShadow : public DeathKnightScourgeStrikeBase
        {
        public:
            DeathKnightScourgeStrikeShadow()
                : DeathKnightScourgeStrikeBase("deathknight-scourge-strike-shadow", 2338,
                                               "deathknightScourgeStrike") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return DeathKnightTalents({ kEpidemic });
            }
            std::vector<uint32> SpellsLearnedLater() const override { return { kMasteryPassive }; }

            /// The last step kills the Camel, so the run counts the kill the last strike makes.
            std::vector<Step> Steps() const override { return { Wait(kActMs), Kill(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55090: 72 fields, fnv e49e10dc
{ 55090, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 18 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 70890: 26 fields, fnv 35fff313
{ 70890, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58642: 49 fields, fnv 9dc9a975
{ 58642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 128 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 9 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 262144 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53386: 26 fields, fnv a413ca29
{ 53386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 48 }, { "eff0.EffectSpellClassMask.Flags", 1922032631591 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77515: 49 fields, fnv c9f3b649
{ 77515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectSpellClassMask.Flags", 432345564227567616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1490: 72 fields, fnv 4bc3085d
{ 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 18159: 26 fields, fnv c6cfff2b
{ 18159, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86471: 26 fields, fnv d7de8265
{ 86471, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6788: 26 fields, fnv 1bb0030d
{ 6788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49036: 26 fields, fnv a7b27e89
{ 49036, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 4000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 432345564227567616 }, { "eff0.EffectSpellClassMask.Flags2", 16464 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 52143: 26 fields, fnv 963521e7
{ 52143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -60000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56835: 26 fields, fnv 17737d52
{ 56835, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 30000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91107: 26 fields, fnv 7c79aebc
{ 91107, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || k != 0 || atRead || !p || !camel)
                {
                    return;
                }

                m_staged = GiveTwoHander(*p) != NULL;
                HoldWeaponDamage(*p, BASE_ATTACK);
                Restore(*camel);
                m_staged = m_staged && Disease(*p, *camel, kBloodPlague);
                StrikeLines const one = Read(*p, *camel);
                m_one = Share(one, one.weapon);

                m_staged = m_staged && Disease(*p, *camel, kFrostFever);
                StrikeLines const two = Read(*p, *camel);
                m_two = Share(two, two.weapon);

                p->CastSpell(p, kGlyph, true);
                m_staged = m_staged && Holds(p, kGlyph) == 1;
                StrikeLines const glyph = Read(*p, *camel);
                m_glyph = Share(glyph, glyph.weapon);
                p->Auras().RemoveAurasDueToSpell(kGlyph);

                p->CastSpell(p, kCinderglacier, true);
                m_staged = m_staged && Holds(p, kCinderglacier) == 1;
                StrikeLines const cinder = Read(*p, *camel);
                m_cinder = Share(cinder, cinder.weapon);
                p->Auras().RemoveAurasDueToSpell(kCinderglacier);

                m_staged = m_staged && Debuff(*p, *camel, kElements);
                StrikeLines const magic = Read(*p, *camel);
                m_magic = Share(magic, magic.weapon);
                camel->Auras().RemoveAurasDueToSpell(kElements);

                m_staged = m_staged && Debuff(*p, *camel, kAllSchools);
                StrikeLines const all = Read(*p, *camel);
                m_all = Share(all, all.weapon);
                camel->Auras().RemoveAurasDueToSpell(kAllSchools);

                m_absorbed = Shielded(*p, *camel, two.weapon);

                Restore(*camel);
                StrikeLines const dodge = Strike(*p, *camel, true);
                m_staged = m_staged && dodge.weapon > 0;
                m_dodge = Share(dodge, dodge.weapon);

                // Dreadblade comes with his tree and has its amount once he holds his Mastery passive
                p->learnSpell(kMasteryPassive, false);
                int32 const amount = AmountOf(*p, kDreadblade, EFFECT_INDEX_0);
                m_rec.Note("Dreadblade's amount " + std::to_string(amount));
                m_staged = m_staged && amount == 20;
                StrikeLines const dread = Read(*p, *camel);
                m_dread = Share(dread, dread.weapon);

                camel->SetHealth(1);
                StrikeLines const killed = Strike(*p, *camel);
                m_staged = m_staged && killed.weapon > 0 && !camel->IsAlive();
                m_killed = Share(killed, killed.weapon);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the weapon, a disease, an aura, the shield or the kill did not hold)";
                }
                std::string const value = "one=" + std::to_string(m_one) + ",two=" + std::to_string(m_two) +
                                          ",glyph=" + std::to_string(m_glyph) + ",cinder=" + std::to_string(m_cinder) +
                                          ",dread=" + std::to_string(m_dread) + ",magic=" + std::to_string(m_magic) +
                                          ",all=" + std::to_string(m_all) + ",absorbed=" + std::to_string(m_absorbed) +
                                          ",dodge=" + std::to_string(m_dodge) + ",killed=" + std::to_string(m_killed);
                bool const ok = value == "one=180,two=360,glyph=468,cinder=432,dread=432,magic=389,all=360,"
                                         "absorbed=360,dodge=360,killed=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the Shadow part is a share of the whole weapon hit for each disease, each bonus once)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEpidemic = 49036;          ///< a first-tier Unholy talent: the tree is Unholy
            static constexpr uint32 kGlyph = 58642;
            static constexpr uint32 kCinderglacier = 53386;
            static constexpr uint32 kDreadblade = 77515;
            static constexpr uint32 kMasteryPassive = 86471;    ///< aura 318 MASTERY, 8 points
            static constexpr uint32 kElements = 1490;
            static constexpr uint32 kAllSchools = 18159;
            static constexpr uint32 kShield = 17;
            static constexpr uint32 kWeakenedSoul = 6788;

            /// The strike at a Camel back at full health; a missing weapon line unstages the run.
            StrikeLines Read(Player& p, Creature& camel)
            {
                Restore(camel);
                StrikeLines const lines = Strike(p, camel);
                m_staged = m_staged && lines.weapon > 0;
                return lines;
            }

            static int64 Share(StrikeLines const& lines, int64 weapon)
            {
                return Thousandths(lines.shadow, weapon, { 0, 180, 360, 389, 414, 432, 468 });
            }

            /// His disease `spell` on the Camel by a triggered cast that hits; whether it holds.
            static bool Disease(Player& p, Creature& camel, uint32 spell)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
                DropForced();
                p.Combat().AttackStop();
                return camel.Auras().GetSpellAuraHolder(spell, p.GetObjectGuid()) != NULL;
            }

            /// The share of the hit `plain` with a shield of half of it on the Camel; the weapon hit must empty it.
            int64 Shielded(Player& p, Creature& camel, int64 plain)
            {
                Restore(camel);
                camel.Auras().RemoveAurasDueToSpell(kWeakenedSoul);
                camel.CastSpell(&camel, kShield, true);
                SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kShield);
                Aura* shield = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!shield)
                {
                    m_staged = false;
                    return -1;
                }
                shield->GetModifier()->m_amount = int32(plain / 2);
                StrikeLines const lines = Strike(p, camel);
                m_staged = m_staged && lines.weapon > 0 && Holds(&camel, kShield) == 0;
                camel.Auras().RemoveAurasDueToSpell(kWeakenedSoul);
                return Share(lines, plain);
            }

            int64 m_one = -1;
            int64 m_two = -1;
            int64 m_glyph = -1;
            int64 m_cinder = -1;
            int64 m_dread = -1;
            int64 m_magic = -1;
            int64 m_all = -1;
            int64 m_absorbed = -1;
            int64 m_dodge = -1;
            int64 m_killed = -1;
            bool m_staged = false;
        };

        // --- 2339 --------------------------------------------------------------------------------------------------

        /**
         * S2339 `deathknight-scourge-strike-procs`: a two-hander, its damage held to one value, both his diseases on
         * the Camel. `gain`: the times Crimson Scourge's free Blood Boil (81141) is put on him by one strike with 81136
         * on him and its rolls forced to land. `fire`: the lines of Flaming Torment 99000 that one strike with the
         * tier 12 four pieces 98996 makes, then their sum in thousandths of the weapon hit. `cursed`: the same with
         * Curse of the Elements 1490 (+8 percent magic damage taken) on the Camel.
         *
         * OK at `gain=1,fire=2/82,cursed=2/83` (6 percent of the hit and of its Shadow part, 36 percent of the hit and
         * 8 percent more under the curse; the curse does not raise the Fire again); at the base (BUG)
         * `gain=2,fire=1/60,cursed=1/65`.
         */
        class DeathKnightScourgeStrikeProcs : public DeathKnightScourgeStrikeBase
        {
        public:
            DeathKnightScourgeStrikeProcs()
                : DeathKnightScourgeStrikeBase("deathknight-scourge-strike-procs", 2339,
                                               "deathknightScourgeStrikeProcs") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kStrike }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55090: 72 fields, fnv e49e10dc
{ 55090, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 18 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 70890: 26 fields, fnv 35fff313
{ 70890, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81136: 49 fields, fnv dffdaeac
{ 81136, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 81141 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81141: 26 fields, fnv 54bf6ce8
{ 81141, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98996: 26 fields, fnv 2139e292
{ 98996, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99000: 26 fields, fnv 3284c579
{ 99000, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1490: 72 fields, fnv 4bc3085d
{ 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_staged = GiveTwoHander(*p) != NULL;
                HoldWeaponDamage(*p, BASE_ATTACK);
                Restore(*camel);
                m_staged = m_staged && PutDiseases(*p, *camel) == 2;

                PutAura(p, kCrimsonScourge, p);
                m_staged = m_staged && Holds(p, kCrimsonScourge) == 1;
                p->Auras().RemoveAurasDueToSpell(kFreeBoil);
                DropForcedProcs();
                ForceProcs(*p, kCrimsonScourge, true);
                size_t const from = m_rec.Packets().size();
                StrikeLines const gained = Strike(*p, *camel);
                m_gain = AurasSince(m_rec, from, kFreeBoil);
                DropForcedProcs();
                p->Auras().RemoveAurasDueToSpell(kCrimsonScourge);
                p->Auras().RemoveAurasDueToSpell(kFreeBoil);

                p->CastSpell(p, kFourPieces, true);
                m_staged = m_staged && Holds(p, kFourPieces) == 1;
                Restore(*camel);
                StrikeLines const burnt = Strike(*p, *camel);
                m_staged = m_staged && gained.weapon > 0 && burnt.weapon > 0;
                m_fires = burnt.fires;
                m_share = Thousandths(burnt.fire, burnt.weapon, { 60, 82 });

                m_staged = m_staged && Debuff(*p, *camel, kElements);
                Restore(*camel);
                StrikeLines const cursed = Strike(*p, *camel);
                m_staged = m_staged && cursed.weapon > 0;
                m_cursedFires = cursed.fires;
                m_cursedShare = Thousandths(cursed.fire, cursed.weapon, { 65, 83, 90 });
                camel->Auras().RemoveAurasDueToSpell(kElements);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the weapon, the diseases, the talent, the set bonus or the curse did not hold)";
                }
                std::string const value = "gain=" + std::to_string(m_gain) + ",fire=" + std::to_string(m_fires) + "/" +
                                          std::to_string(m_share) + ",cursed=" + std::to_string(m_cursedFires) + "/" +
                                          std::to_string(m_cursedShare);
                return value + (value == "gain=1,fire=2/82,cursed=2/83" ? "(OK: " : "(BUG: ") +
                       "the Shadow part starts no procs and both parts burn, the Fire raised by no debuff again)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCrimsonScourge = 81136;    ///< rank 2
            static constexpr uint32 kFreeBoil = 81141;
            static constexpr uint32 kFourPieces = 98996;
            static constexpr uint32 kElements = 1490;

            uint32 m_gain = 0;
            uint32 m_fires = 0;
            int64 m_share = -1;
            uint32 m_cursedFires = 0;
            int64 m_cursedShare = -1;
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightScourgeStrikeScenarios(Runner& r)
    {
        r.Register(new DeathKnightScourgeStrikeShadow());
        r.Register(new DeathKnightScourgeStrikeProcs());
    }
}
