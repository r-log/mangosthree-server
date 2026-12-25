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
 * @file ScenariosDeathKnightFreeCastBuffs.cpp
 * @brief The buffs of one charge that make a spell free (2335): a cast with no class options does not spend them.
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario below stages (Spell.dbc).
        constexpr uint32 kFogBuff = 59052;              ///< Freezing Fog: Howling Blast free
        constexpr uint32 kScourgeBuff = 81141;          ///< Crimson Scourge: Blood Boil free
        constexpr uint32 kNecropolisBuff = 96171;       ///< Will of the Necropolis: Rune Tap free
        constexpr uint32 kFallenCrusader = 53365;       ///< Unholy Strength, a positive cast with no class options
        constexpr uint32 kTorrent = 50613;              ///< Arcane Torrent, a negative one
        constexpr uint32 kFreedTap = 48982;             ///< Rune Tap
        constexpr uint32 kFreedBoil = 48721;            ///< Blood Boil
        constexpr uint32 kFreedBlast = 49184;           ///< Howling Blast

        // --- 2335 --------------------------------------------------------------------------------------------------

        /**
         * S2335 `deathknight-free-cast-kept`: each buff is put on him by a triggered cast; then a spell with no class
         * options is cast on him, and whether the buff is still held is read; then the spell it frees is cast, and
         * whether it is gone. The first cast must be of the kind the buff's proc flags take: Unholy Strength 53365
         * (positive) for 96171, Arcane Torrent 50613 (negative) for 81141 and 59052.
         *  - `tap`: 96171, 53365, Rune Tap at himself;
         *  - `boil`: 81141, 50613, Blood Boil;
         *  - `fog`: 59052, 50613, Howling Blast at the Camel.
         *
         * Each reads `<held>/<spent>`; `spent` is `gone` when the buff was lost before the freeing cast. OK at
         * `tap=yes/yes,boil=yes/yes,fog=yes/yes`; at the base (BUG) the first cast spends the charge:
         * `tap=no/gone,boil=no/gone,fog=no/gone`.
         */
        class DeathKnightFreeCastKept : public DeathKnightProofScenario
        {
        public:
            DeathKnightFreeCastKept()
                : DeathKnightProofScenario("deathknight-free-cast-kept", 2335, "deathknightFreeCast") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kFreedTap, kFreedBoil, kFreedBlast }; }
            bool Heals() const override { return true; }            // Rune Tap, Unholy Strength's heal
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, Wait(kEveryMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 96171: 26 fields, fnv fa35cb84
{ 96171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 134217728 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81141: 26 fields, fnv 54bf6ce8
{ 81141, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59052: 26 fields, fnv 83b9edb3
{ 59052, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934594 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53365: 49 fields, fnv 25dae5ec
{ 53365, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 136 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50613: 49 fields, fnv 3a6c0939
{ 50613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48982: 26 fields, fnv 6a5ed4fe
{ 48982, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48721: 26 fields, fnv 81296252
{ 48721, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                uint32 const buff = k == 0 ? kNecropolisBuff : k == 1 ? kScourgeBuff : kFogBuff;
                uint32 const freed = k == 0 ? kFreedTap : k == 1 ? kFreedBoil : kFreedBlast;
                for (uint32 held : { kNecropolisBuff, kScourgeBuff, kFogBuff, kFallenCrusader })
                {
                    p->Auras().RemoveAurasDueToSpell(held);
                }

                p->CastSpell(p, buff, true);
                bool staged = Holds(p, buff) == 1;
                if (k == 0)
                {
                    p->CastSpell(p, kFallenCrusader, true);
                    staged = staged && Holds(p, kFallenCrusader) == 1;
                }
                else
                {
                    // Arcane Torrent gives runic power: the sign that it was cast
                    SetRunicPower(*p, 0);
                    ReadyAgain(*p, kTorrent);
                    p->CastSpell(p, kTorrent, true);
                    staged = staged && RunicPower(*p) > 0;
                }
                bool const kept = Holds(p, buff) == 1;

                ReadyCast(*p, freed);
                size_t const from = m_rec.Packets().size();
                p->CastSpell(freed == kFreedBlast ? static_cast<Unit*>(camel) : p, freed, false);
                bool const went = CastsSince(m_rec, from, *p, freed) == 1;
                m_staged = m_staged && staged && went;

                m_read[k] = std::string(Word(kept)) + "/" + (kept ? Word(Holds(p, buff) == 0) : "gone");
                m_rec.Note("buff " + U(buff) + ": held and spent " + m_read[k]);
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
                    return "INVALID(a buff, a cast with no class options or a freed spell did not go off)";
                }
                std::string const value = "tap=" + m_read[0] + ",boil=" + m_read[1] + ",fog=" + m_read[2];
                bool const ok = value == "tap=yes/yes,boil=yes/yes,fog=yes/yes";
                return value + (ok ? "(OK: " : "(BUG: ") + "only the spell a buff frees spends it)";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kEveryMs = 2000;

            std::string m_read[kSteps];
            bool m_staged = true;
        };
    }

    void RegisterDeathKnightFreeCastBuffsScenarios(Runner& r)
    {
        r.Register(new DeathKnightFreeCastKept());
    }
}
