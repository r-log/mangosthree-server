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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorOverpower.cpp
 * @brief The scenario of Overpower after a dodge, with and without its glyph (1840).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Overpower (7384) and of Glyph of Overpower (58386), as prints.py writes them from the client
        /// data; the base prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& OverpowerPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 7384: 49 fields, fnv 3d0de64e
{ 7384, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1062467535 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58386: 49 fields, fnv 269736fd
{ 58386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1840 `warrior-overpower`: a level 85 human warrior in Battle Stance with a two-hander in his main hand and a Camel
         * three yards ahead. Three times his white swing at the Camel is forced to be dodged (the dodge Overpower is usable
         * after) and Overpower (7384) is cast at once, with a plain hit forced, rage set to its maximum and the cooldown taken
         * off him by call first: the third time with Glyph of Overpower (58386) put on him by call, he its caster.
         *
         * The client's text reads "instantly overpower the enemy, causing $m1% weapon damage": the value of the first effect
         * (a weapon-percent effect of 77 and a level scaling that answers 125 at levels 80 and over: 77 + 58 x 0.828 =
         * 125.024) is read here without base points, where the cast passes them; both give 125 since the legacy value rule
         * (#941), which reads a die-0 effect as its base points (a read without base points gave 126 before it); and Glyph
         * of Overpower's 10% as his spell modifiers' damage modifier makes of 1000 (the modifier is the one the glyph's aura
         * holds; the dodge, the hit and the 10% are the rows the cast reads). The aura on the second effect (an aura of 1 ms
         * that carries nothing) is read: it is gone when the cast is read.
         *
         * `overpower`: `casts=<three words>,weapon=<the first effect's value>,mod=<the damage modifier of 1000, three
         * reads>,dummy=<the 1 ms aura on the Camel at each read>`. OK at `casts=hit/hit/hit,weapon=125,mod=1000/1000/1100,
         * dummy=0/0/0` on both trees: the master's dummy handler returns before the generic one for Overpower's mask, the
         * head's lets the 1 ms aura through to it, and neither leaves the aura standing.
         */
        class WarriorOverpower : public WarriorStrikeScenario
        {
        public:
            WarriorOverpower() : WarriorStrikeScenario("warrior-overpower", 1840, "overpower") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kOverpower }; }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                for (uint32 round = 0; round < 3; ++round)
                {
                    steps.push_back(Wait(kDodgeToCastMs));
                    Step overpower = Cast(kOverpower, false);
                    overpower.clearCooldown = true;
                    overpower.critAllowed = true;
                    steps.push_back(overpower);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return OverpowerPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const dodge = k > 0 && k % 2 == 1;
                if (!atRead)
                {
                    if (dodge)
                    {
                        if (k == kThirdDodge)
                        {
                            PutAura(p, kGlyphOfOverpower, p);
                            m_rec.Note("Glyph of Overpower put on him by call, he its caster: " + HolderOf(p, kGlyphOfOverpower));
                        }
                        // his white swing dodged: the Camel becomes his combo target, the mark Overpower asks for
                        DropForced();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Dodge);
                        StrikeAt(*p, camel);
                        reads["mark"] = p->GetComboPoints() > 0 && p->GetComboTargetGuid() == camel->GetObjectGuid() ? 1 : 0;
                        reads["spent"] = ForcedOutcomes::Pending() == 0 ? 1 : 0;
                    }
                    else if (k > 0)
                    {
                        // the cast has been made: what its first effect is worth, and what his modifiers make of 1000
                        SpellEntry const* info = sSpellStore.LookupEntry(kOverpower);
                        reads["weapon"] = info ? int64(p->Combat().CalculateSpellDamage(camel, info, EFFECT_INDEX_0)) : -1;
                        float damage = 1000.0f;
                        if (SpellModMgr* mods = p->GetSpellMods())
                        {
                            mods->ApplySpellMod(kOverpower, SPELLMOD_DAMAGE, damage);
                        }
                        reads["mod"] = int64(std::lround(damage));
                    }
                    return;
                }
                if (!dodge && k > 0)
                {
                    reads["dummy"] = Holds(camel, kOverpower);
                }
                if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                {
                    // the next cast: all the rage, a plain hit forced
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                uint32 const casts[3] = { kFirstCast, kSecondCast, kThirdCast };
                std::string words;
                std::string mods;
                std::string dummies;
                bool hits = true;
                for (uint32 i = 0; i < 3; ++i)
                {
                    std::string const word = CastWord(st, casts[i], kOverpower);
                    std::vector<int64> const amounts = AmountsIn(casts[i], kOverpower);
                    hits = hits && word == "hit" && !amounts.empty() && amounts[0] > 0 && Kept(st, casts[i] - 1, "mark") == 1;
                    words += (i ? "/" : "") + word;
                    mods += (i ? "/" : "") + std::to_string(Kept(st, casts[i], "mod"));
                    dummies += (i ? "/" : "") + std::to_string(Kept(st, casts[i], "dummy"));
                }
                int64 const weapon = Kept(st, kFirstCast, "weapon");
                std::string const value = "casts=" + words + ",weapon=" + std::to_string(weapon) + ",mod=" + mods + ",dummy=" + dummies;
                bool const ok = hits && weapon == 125 && mods == "1000/1000/1100" && dummies == "0/0/0";
                std::string const detail =
                    "Overpower (7384) is cast three times after a dodged swing and hits each time, for the first effect's weapon "
                    "percent of the client's text (125 at level 85), 10% more with Glyph of Overpower (58386), and leaves no aura "
                    "of its 1 ms dummy effect on the Camel";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kOverpower = 7384;
            static constexpr uint32 kGlyphOfOverpower = 58386;
            static constexpr uint32 kDodgeToCastMs = 1200;      ///< a dodged swing to the cast that follows it: inside Overpower's 4000 ms window
            static constexpr uint32 kFirstCast = 2;
            static constexpr uint32 kSecondCast = 4;
            static constexpr uint32 kThirdCast = 6;
            static constexpr uint32 kThirdDodge = 5;
            static constexpr uint32 kSteps = 7;

            bool m_weapon = false;
        };
    }

    void RegisterWarriorOverpowerScenarios(Runner& r)
    {
        r.Register(new WarriorOverpower());
    }
}
