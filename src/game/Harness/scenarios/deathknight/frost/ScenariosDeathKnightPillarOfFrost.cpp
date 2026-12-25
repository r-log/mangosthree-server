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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightPillarOfFrost.cpp
 * @brief The scenarios of Pillar of Frost (2299) and of its glyph (2300): what he is immune to while it lasts.
 *
 * Immunity is asked as the engine asks it: a mechanic through IsImmuneToSpell with one client spell of that mechanic, a
 * knock back (Typhoon, 61391) and Death Grip's pull (49560) through IsImmuneToSpellEffect.
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: the Pillar cast, the immunity counts and the fingerprints.
        class DeathKnightPillar : public DeathKnightProofScenario
        {
        public:
            DeathKnightPillar(char const* name, int order, char const* ownCategory)
                : DeathKnightProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kPillar = 51271;
            static constexpr uint32 kGlyph = 58635;
            static constexpr uint32 kGlyphed = 90259;
            static constexpr uint32 kKnockBack = 61391;             ///< Typhoon
            static constexpr uint32 kGripPull = 49560;

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 51271: 49 fields, fnv 9dbb63b9
{ 51271, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 147 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1887 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58635: 26 fields, fnv 21af00c7
{ 58635, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90259: 49 fields, fnv b58640cd
{ 90259, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 147 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1615 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49560: 72 fields, fnv 32cc7726
{ 49560, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 49575 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 6 }, { "eff0.EffectRadiusIndex_1", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff0.ImplicitTarget_1", 47 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 114 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 61391: 72 fields, fnv 74ef31d4
{ 61391, { { "eff0.present", 1 }, { "eff0.Effect", 98 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 150 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 400 }, { "eff1.EffectBonusCoefficient", 1040254501 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 33 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 11 }, { "eff2.EffectRadiusIndex_0", 10 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            /// Pillar of Frost cast at himself, triggered.
            static void CastPillar(Player& p)
            {
                ReadyAgain(p, kPillar);
                p.CastSpell(&p, kPillar, true);
            }

            /// How many of `spells` he is immune to by their mechanic.
            static int64 ImmuneTo(Player& p, std::vector<uint32> const& spells)
            {
                int64 immune = 0;
                for (uint32 const spell : spells)
                {
                    SpellEntry const* entry = sSpellStore.LookupEntry(spell);
                    immune += entry && p.IsImmuneToSpell(entry, false) ? 1 : 0;
                }
                return immune;
            }

            /// `refused` when he is immune to the first effect of `spell`, else `moves`.
            static std::string Moved(Player& p, uint32 spell)
            {
                SpellEntry const* entry = sSpellStore.LookupEntry(spell);
                return entry && p.IsImmuneToSpellEffect(entry, EFFECT_INDEX_0, false) ? "refused" : "moves";
            }
        };

        /**
         * S2299 `deathknight-pillar-of-frost`: Pillar of Frost (51271) cast without its glyph, then taken off.
         *
         * `immune` counts charm, disorient, disarm, distract, fear, root, silence, sleep and snare.
         * OK `strength=120,immune=0,knock=refused,grip=refused,after=moves/moves`.
         */
        class DeathKnightPillarOfFrost : public DeathKnightPillar
        {
        public:
            DeathKnightPillarOfFrost()
                : DeathKnightPillar("deathknight-pillar-of-frost", 2299, "pillarOfFrost") {}

        protected:
            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Mark(st, k, atRead);
                if (k != 0 || atRead || !p)
                {
                    return;
                }
                float const before = p->GetStat(STAT_STRENGTH);
                CastPillar(*p);
                int64 const strength = before > 0 ? int64(p->GetStat(STAT_STRENGTH) * 100.0f / before + 0.5f) : 0;
                // Mind Control, Blind, Disarm, Distract, Fear, Entangling Roots, Silence, Hibernate, Concussive Shot
                int64 const immune = ImmuneTo(*p, { 605, 2094, 676, 1725, 5782, 339, 15487, 2637, 5116 });
                m_value = "strength=" + std::to_string(strength) + ",immune=" + std::to_string(immune) +
                          ",knock=" + Moved(*p, kKnockBack) + ",grip=" + Moved(*p, kGripPull);
                m_ok = strength == 120 && immune == 0 && Moved(*p, kKnockBack) == "refused" &&
                       Moved(*p, kGripPull) == "refused";
                p->Auras().RemoveAurasDueToSpell(kPillar);
                m_value += ",after=" + Moved(*p, kKnockBack) + "/" + Moved(*p, kGripPull);
                m_ok = m_ok && Moved(*p, kKnockBack) == "moves" && Moved(*p, kGripPull) == "moves";
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                return m_value + (m_ok ? "(OK: " : "(BUG: ") + "he is not moved and keeps his other weaknesses)";
            }

        private:
            std::string m_value;
            bool m_ok = false;
        };

        /**
         * S2300 `deathknight-glyph-of-pillar-of-frost`: the glyph (58635) held, Pillar of Frost cast, then cancelled;
         * cast twice over and cancelled once; cast again, its time cut to 500 ms and left to run out.
         *
         * `loss` counts charm, disorient, fear, sleep, stun, freeze, knockout, polymorph, banish, shackle, turn,
         * horror and sap; `other` silence, disarm, snare and root. `again` and `expired` read the knock back, the grip
         * pull and whether 90259 and every root are gone.
         * OK `rooted=yes,loss=13/13,other=0/4,cancelled=free,again=moves/moves/free,expired=moves/moves/free`.
         */
        class DeathKnightGlyphOfPillarOfFrost : public DeathKnightPillar
        {
        public:
            DeathKnightGlyphOfPillarOfFrost()
                : DeathKnightPillar("deathknight-glyph-of-pillar-of-frost", 2300, "glyphOfPillarOfFrost") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                if (k == 1)
                {
                    std::string const expired = Left(*p);
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                    m_value += ",expired=" + expired;
                    m_ok = m_ok && expired == kLeftFree;
                    m_rec.Note(m_value);
                    return;
                }
                PutAura(p, kGlyph, p);
                CastPillar(*p);
                bool const rooted = p->Auras().HasAuraType(SPELL_AURA_MOD_ROOT);
                // Mind Control, Blind, Fear, Hibernate, Hammer of Justice, Freezing Trap, Repentance, Polymorph,
                // Banish, Shackle Undead, Turn Evil, Psychic Horror, Sap
                int64 const loss = ImmuneTo(*p, { 605, 2094, 5782, 2637, 853, 3355, 20066, 118, 710, 9484, 10326,
                                                  34984, 6770 });
                // Silence, Disarm, Concussive Shot, Entangling Roots
                int64 const other = ImmuneTo(*p, { 15487, 676, 5116, 339 });
                p->Auras().RemoveAurasDueToSpellByCancel(kPillar);
                bool const free = Free(*p);
                CastPillar(*p);
                CastPillar(*p);
                p->Auras().RemoveAurasDueToSpellByCancel(kPillar);
                std::string const again = Left(*p);
                CastPillar(*p);
                if (SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kPillar))
                {
                    holder->SetAuraDuration(kCutMs);
                }
                m_value = std::string("rooted=") + Word(rooted) + ",loss=" + std::to_string(loss) + "/13,other=" +
                          std::to_string(other) + "/4,cancelled=" + (free ? "free" : "held") + ",again=" + again;
                m_ok = rooted && loss == 13 && other == 0 && free && again == kLeftFree;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                return m_value + (m_ok ? "(OK: " : "(BUG: ") + "rooted and in control while Pillar of Frost lasts)";
            }

        private:
            static constexpr int32 kCutMs = 500;
            static constexpr char const* kLeftFree = "moves/moves/free";

            /// Whether neither 90259 nor any root is on him.
            static bool Free(Player& p)
            {
                return !p.Auras().HasAura(kGlyphed) && !p.Auras().HasAuraType(SPELL_AURA_MOD_ROOT);
            }

            /// The knock back, the grip pull and the root, as an end of Pillar of Frost leaves them.
            static std::string Left(Player& p)
            {
                return Moved(p, kKnockBack) + "/" + Moved(p, kGripPull) + "/" + (Free(p) ? "free" : "held");
            }

            std::string m_value;
            bool m_ok = false;
        };
    }

    void RegisterDeathKnightPillarOfFrostScenarios(Runner& r)
    {
        r.Register(new DeathKnightPillarOfFrost());
        r.Register(new DeathKnightGlyphOfPillarOfFrost());
    }
}
