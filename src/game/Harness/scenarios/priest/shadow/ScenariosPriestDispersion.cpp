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
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestDispersion.cpp
 * @brief The Shadow priest's Dispersion scenario, order 1448: the cast clears the snares and roots already on him.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1448 `priest-dispersion-clears`: Dispersion (47585) "clears all snare and movement impairing effects when
         * cast, and makes you immune to them while dispersed" (the client's text). Claim (#904's close comment): the
         * cast clears the snares and roots already on the priest. The spell holds no script of this server's: its
         * holder's boosts (`AurasHandlers.cpp:2014`, cast when the holder lands, `UnitAura.cpp:852`) cast 60069 (the
         * mana) and 63230, whose two effects are the immunity of the root (7) and snare (11) mechanics and whose
         * attribute SPELL_ATTR_EX_DISPEL_AURAS_ON_IMMUNITY has the immunity's apply take off him the auras of those
         * mechanics (`SpellAuraControl.cpp:1332`, RemoveAurasAtMechanicImmunity). Staged: a level 85 human priest, Shadow
         * his primary tree through Darkness 1 (talent 9032), Dispersion learned by call (its talent sits twenty points
         * deep), Precision on him; the Camel ten yards in front of him. Steps:
         *  1. a wait: Hamstring (1715, a snare) and Net (47021, a root) put on him as the GM aura command puts them;
         *  2. Dispersion cast at himself, read right after it acts and at its read;
         *  3. a wait: the same read again.
         *
         * `dispersion`: `held=<Hamstring>/<Net>/<rooted>/<slowed> before the cast,act=<the same right after the cast>,
         * read=<the same at the cast's read>,late=<the same at step 3>,dispersed=<his 47585>/<63230>/<60069 held at the
         * read>`. OK when before the cast he holds both and is rooted and slowed (1/1/1/1), and at every later read
         * neither holder stands, he is not rooted or slowed (0/0/0/0), and his Dispersion, its immunity (63230) and
         * its mana regeneration (60069) are held at the cast's read. Master reads the same.
         */
        class PriestDispersionClears : public PriestShadowControlScenario
        {
        public:
            PriestDispersionClears() : PriestShadowControlScenario("priest-dispersion-clears", 1448, "dispersion") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kDarkness, 0 } }; }
            std::vector<uint32> Spells() const override { return { kDispersion }; }
            std::vector<Step> Steps() const override
            {
                return { Wait(kPutMs), AuraCast(kDispersion, kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47021: 26 fields, fnv 3c778035
{ 47021, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47585: 72 fields, fnv c022e2ad
{ 47585, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 63230: 49 fields, fnv 114680c8
{ 63230, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60069: 26 fields, fnv 3aee1b4f
{ 60069, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 21 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kCast)
                    {
                        Read(reads, p, "read");
                        reads["dispersion"] = p->Auras().GetSpellAuraHolder(kDispersion) ? 1 : 0;
                        reads["immunity"] = p->Auras().GetSpellAuraHolder(kImmunity) ? 1 : 0;
                        reads["mana"] = p->Auras().GetSpellAuraHolder(kMana) ? 1 : 0;
                        m_rec.Note("his " + U(kDispersion) + " " + Shown(reads["dispersion"]) + ", " + U(kImmunity) + " " +
                                   Shown(reads["immunity"]) + ", " + U(kMana) + " " + Shown(reads["mana"]));
                    }
                    return;
                }
                if (k == kPut)
                {
                    PutAura(p, kHamstring);
                    PutAura(p, kNet);
                    Read(reads, p, "held");
                }
                else if (k == kCast)
                {
                    Read(reads, p, "act");
                }
                else
                {
                    Read(reads, p, "late");
                }
                m_rec.Note("his Hamstring " + HolderOf(p, kHamstring) + ", Net " + HolderOf(p, kNet) + ", rooted " +
                           Shown(p->Auras().HasAuraType(SPELL_AURA_MOD_ROOT) ? 1 : 0));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const std::string held = Text(st, kPut, "held");
                const std::string act = Text(st, kCast, "act");
                const std::string read = Text(st, kCast, "read");
                const std::string late = Text(st, kEnd, "late");
                const int64 dispersion = Kept(st, kCast, "dispersion");
                const int64 immunity = Kept(st, kCast, "immunity");
                const int64 mana = Kept(st, kCast, "mana");
                const bool ok = held == "1/1/1/1" && act == "0/0/0/0" && read == "0/0/0/0" && late == "0/0/0/0" &&
                                dispersion == 1 && immunity == 1 && mana == 1;
                const std::string value = "held=" + held + ",act=" + act + ",read=" + read + ",late=" + late +
                                          ",dispersed=" + Shown(dispersion) + "/" + Shown(immunity) + "/" + Shown(mana);
                return value + (ok ? "(OK: " : "(BUG: ") + "wanted the snare and the root held and felt before the cast " +
                       "(1/1/1/1), none of them after it (0/0/0/0) with " + U(kDispersion) + ", " + U(kImmunity) + " and " +
                       U(kMana) + " held at the read)";
            }

        private:
            static constexpr uint32 kDispersion = 47585;
            static constexpr uint32 kImmunity = 63230;
            static constexpr uint32 kMana = 60069;
            static constexpr uint32 kHamstring = 1715;
            static constexpr uint32 kNet = 47021;
            static constexpr uint32 kPutMs = 900;
            static constexpr uint32 kCastMs = 2400;
            static constexpr uint32 kEndMs = 600;
            static constexpr uint32 kPut = 0;
            static constexpr uint32 kCast = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = kEnd + 1;

            /// What he holds of the snare and the root, kept under `tag`: `<tag>Hamstring`, `<tag>Net` (holders),
            /// `<tag>Rooted` (an aura of root on him) and `<tag>Slowed` (an aura that decreases his speed).
            static void Read(std::map<std::string, int64>& reads, Player* p, char const* tag)
            {
                const std::string prefix = tag;
                reads[prefix + "Hamstring"] = p->Auras().GetSpellAuraHolder(kHamstring) ? 1 : 0;
                reads[prefix + "Net"] = p->Auras().GetSpellAuraHolder(kNet) ? 1 : 0;
                reads[prefix + "Rooted"] = p->Auras().HasAuraType(SPELL_AURA_MOD_ROOT) ? 1 : 0;
                reads[prefix + "Slowed"] = p->Auras().HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED) ? 1 : 0;
            }

            /// The reads `Read` kept for `tag` at step k as `<Hamstring>/<Net>/<rooted>/<slowed>`.
            static std::string Text(St const& st, uint32 k, char const* tag)
            {
                const std::string prefix = tag;
                return Shown(Kept(st, k, (prefix + "Hamstring").c_str())) + "/" + Shown(Kept(st, k, (prefix + "Net").c_str())) +
                       "/" + Shown(Kept(st, k, (prefix + "Rooted").c_str())) + "/" +
                       Shown(Kept(st, k, (prefix + "Slowed").c_str()));
            }
        };
    }

    void RegisterPriestDispersionScenarios(Runner& r)
    {
        r.Register(new PriestDispersionClears());
    }
}
