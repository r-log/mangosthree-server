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
#include "data/dbc/DBCStores.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidSurvivalInstincts.cpp
 * @brief Survival Instincts (2365): half of all damage taken, for as long as it lasts.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2365 `druid-survival-instincts`: a level 85 human druid with no talents takes Bear Form (5487, triggered)
         * and a blow of kBlow is put through his damage-taken steps three times, as the Camel's melee and as its shadow
         * spell: before Survival Instincts (61336, triggered), under it, and after its removal.
         *
         * `melee=<before>/<under>/<after>,spell=<before>/<under>/<after>`: what each blow leaves. OK at
         * `melee=10000/5000/10000,spell=10000/5000/10000`: the client's text, "Reduces all damage taken by 50% for 12
         * sec.", and its data (50322: -50 percent on every school). BUG on a tree that gives 50322 a share of his
         * maximum health as its amount: that many percent more damage.
         */
        class DruidSurvivalInstincts : public StagedCasterScenario
        {
        public:
            DruidSurvivalInstincts()
                : StagedCasterScenario("druid-survival-instincts", 2365, "survivalInstincts", CLASS_DRUID) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// Bear Form with its two passives (1178, 21178), Survival Instincts with what it casts (50322), and the
            /// Eclipse mastery driver (79577) every druid holds with the two spells it triggers (48517, 48518) and
            /// theirs (93430, 93431).
            std::vector<SpellPrint> Prints() const override
            {
                return {
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 61336: 26 fields, fnv ab4632ae
{ 61336, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3458769461631488000 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50322: 49 fields, fnv 2ca2c497
{ 50322, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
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
                if (k != 0 || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->CastSpell(p, kBearForm, true);
                reads["bear"] = p->GetShapeshiftForm() == FORM_BEAR ? 1 : 0;
                ReadBlows(reads, *p, *camel, "Before");
                p->CastSpell(p, kSurvivalInstincts, true);
                ReadBlows(reads, *p, *camel, "Under");
                p->Auras().RemoveAurasDueToSpell(kSurvivalInstincts);
                ReadBlows(reads, *p, *camel, "After");
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || !st.seen[0].reads.count("bear") || !st.seen[0].reads.at("bear"))
                {
                    return "INVALID(the step did not run, or he is not in Bear Form)";
                }
                std::string const value = "melee=" + Three(st, "melee") + ",spell=" + Three(st, "spell");
                bool const ok = value == "melee=10000/5000/10000,spell=10000/5000/10000";
                return value + (ok ? "(OK: " : "(BUG: ") + "Survival Instincts halves all damage taken)";
            }

        private:
            static constexpr uint32 kBearForm = 5487;
            static constexpr uint32 kSurvivalInstincts = 61336;
            static constexpr uint32 kShadowBolt = 686;      ///< the spell whose taken step the shadow blow goes through
            static constexpr uint32 kBlow = 10000;
            static constexpr uint32 kActMs = 1500;

            /// What a melee blow and a shadow spell of kBlow from the Camel leave after his damage-taken steps, kept as
            /// `melee<when>` and `spell<when>`.
            void ReadBlows(std::map<std::string, int64>& reads, Player& p, Creature& camel, std::string const& when)
            {
                SpellEntry const* bolt = sSpellStore.LookupEntry(kShadowBolt);
                reads["melee" + when] = p.Combat().MeleeDamageBonusTaken(&camel, kBlow, BASE_ATTACK);
                reads["spell" + when] =
                    bolt ? p.Combat().SpellDamageBonusTaken(&camel, bolt, kBlow, SPELL_DIRECT_DAMAGE) : 0;
                m_rec.Note(when + ": a blow of " + U(kBlow) + " leaves " + std::to_string(reads["melee" + when]) +
                           " as melee and " + std::to_string(reads["spell" + when]) + " as a shadow spell");
            }

            /// The three reads of `kind`, as `<before>/<under>/<after>`.
            static std::string Three(St const& st, std::string const& kind)
            {
                std::map<std::string, int64> const& reads = st.seen[0].reads;
                return std::to_string(reads.at(kind + "Before")) + "/" + std::to_string(reads.at(kind + "Under")) +
                       "/" + std::to_string(reads.at(kind + "After"));
            }
        };
    }

    void RegisterDruidSurvivalInstinctsScenarios(Runner& r)
    {
        r.Register(new DruidSurvivalInstincts());
    }
}
