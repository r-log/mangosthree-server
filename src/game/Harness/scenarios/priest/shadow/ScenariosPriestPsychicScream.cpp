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
 * @file ScenariosPriestPsychicScream.cpp
 * @brief The Shadow priest's Psychic Scream scenario, order 1242: Psychic Scream's root, which only the glyph gives.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1242 `priest-psychic-scream`: Psychic Scream (8122) fears the enemies within 8 yards (effect 0), quickens
         * them (effect 1) and roots them (effect 2, aura 26, whose value in the client's data is 0). Its text
         * reads "$?s55676[tremble in place][flee]" and its aura text "$?$w3!=0[Trembling in Fear.][Running in Fear.]":
         * the root belongs to the glyph (55676), whose third effect adds 1 to the scream's third effect
         * (SPELLMOD_EFFECT3), and the retail 4.3.4 sniff (build 15595, 2012-05-28) shows all 65 sniffed screams applying
         * effects 0 and 1 only. On master the scream roots its targets every time; on the branch it roots them only
         * while the priest holds the glyph.
         * Staged: a level 85 human priest with Darkness 1 (talent 9032, rank index 0, spell 15259) as his first talent,
         * which makes Shadow his primary tree and teaches its mastery; Psychic Scream learned; three Camels at level 85:
         * the first kCamelAhead yards in front of him, the others kCamelAcross yards to either side of it, so that all
         * three stand within the scream's 8 yards. Precision (13843) put on him before each cast.
         * Steps:
         *  1. a wait: the data read (the scream's third effect and the glyph's), the Camels' places kept;
         *  2. Psychic Scream (the first cast of its cooldown): each Camel's holder of it read right after the cast acts
         *     (which of its effects hold the fear, the speed and the root) and the Camels within 8 yards counted; the
         *     read of the step follows kControlReadMs later;
         *  3. a wait at whose act the scream is taken off the Camels by call, each is moved back to its place
         *     (Unit::NearTeleportTo: the fear sent them off, and a scream reaches only the units within 8 yards), the
         *     scream's cooldown is taken off him by step 4 and Glyph of Psychic Scream is put on him as the GM aura
         *     command puts it, its third effect's amount read;
         *  4. Psychic Scream again, its cooldown taken off him by call first: read as step 2 is, with the root's amount
         *     on the first Camel;
         *  5. a wait: every judgement made.
         * A feared unit runs on the harness's seeded random numbers, so its packets hold run to run, and no place it
         * reaches is judged: the scenario judges the holder's effects and nothing of where the Camel stands.
         *
         * `psychicScream`: `plain=<Camel 1>/<2>/<3>,glyphed=<Camel 1>/<2>/<3>,within=<Camels within 8 yards at the
         * first cast>/<at the second>,rooted=<Camels that hold an aura of root>/<at the second cast>,glyph=<the glyph's
         * third effect amount>,root=<the first Camel's amount of the scream's third effect at the second cast>`. A
         * Camel reads as the sum of 1 (a fear, aura 7, at effect 0), 2 (a speed aura, 31, at effect 1) and 4 (a root,
         * aura 26, at effect 2) its holder of the scream holds, 0 for none or for a holder that is not his. OK when
         * every Camel stood within 8 yards at both casts, plain reads 3/3/3 (the fear and the speed, no root), glyphed
         * reads 7/7/7, no Camel held a root of the scream after the first cast and each did after the second, the glyph's
         * effect read 1 (the data's value) and the root's amount at the second cast was 1. On master plain reads 7/7/7,
         * which is BUG.
         */
        class PriestPsychicScream : public PriestShadowControlScenario
        {
        public:
            PriestPsychicScream() : PriestShadowControlScenario("priest-psychic-scream", 1242, "psychicScream") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kDarkness, 0 } }; }
            std::vector<uint32> Spells() const override { return { kScream }; }
            float TargetDistance() const override { return kCamelAhead; }

            /// The second and third Camels, to either side of the first.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelAcross }, { 0.0f, -kCamelAcross } };
            }

            std::vector<Step> Steps() const override
            {
                Step again = AuraCast(kScream, kScreamMs);
                again.clearCooldown = true;
                return { Wait(kSetupMs), AuraCast(kScream, kScreamMs), Wait(kResetMs), again, Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 8122: 72 fields, fnv 6022a94b
                    { 8122, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
                    // 55676: 72 fields, fnv cf22cc79
                    { 55676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 65536 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 23 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (atRead || k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kSetup)
                {
                    m_places.clear();
                    for (size_t i = 0; i < st.targets.size(); ++i)
                    {
                        Creature* camel = Get(st.targets[i]);
                        m_places.push_back(camel ? std::make_pair(camel->Where().X(), camel->Where().Y())
                                                 : std::make_pair(0.0f, 0.0f));
                    }
                    reads["rootData"] = DataValue(kScream, EFFECT_INDEX_2);
                    reads["glyphData"] = DataValue(kGlyph, EFFECT_INDEX_2);
                    m_rec.Note("the scream's third effect in the client's data " + Shown(reads["rootData"]) + ", the glyph's third " +
                               "effect " + Shown(reads["glyphData"]) + "; " + U(uint32(st.targets.size())) + " Camels, whole yards " +
                               "from him " + Distances(st, p));
                }
                else if (k == kFirst || k == kSecond)
                {
                    ReadScream(st, reads, p, k == kSecond);
                }
                else if (k == kReset)
                {
                    for (size_t i = 0; i < st.targets.size(); ++i)
                    {
                        Creature* camel = Get(st.targets[i]);
                        if (!camel)
                        {
                            continue;
                        }
                        camel->Auras().RemoveAurasDueToSpell(kScream);
                        if (i < m_places.size())
                        {
                            camel->NearTeleportTo(m_places[i].first, m_places[i].second, Ground(m_places[i].first, m_places[i].second, P0.z),
                                                  camel->Where().Facing());
                        }
                    }
                    PutAura(p, kGlyph, p);
                    reads["glyphHeld"] = p->Auras().HasAura(kGlyph) ? 1 : 0;
                    reads["glyphThird"] = AuraThird(p, kGlyph);
                    m_rec.Note("the scream taken off the Camels by call and each put back at its place: whole yards from him " +
                               Distances(st, p) + "; his " + U(kGlyph) + " put on him as the GM aura command puts it: " +
                               HolderOf(p, kGlyph) + ", its third effect's amount " + Shown(reads["glyphThird"]));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 rootData = Kept(st, kSetup, "rootData");
                const int64 glyphData = Kept(st, kSetup, "glyphData");
                const int64 glyphThird = Kept(st, kReset, "glyphThird");
                const int64 glyphHeld = Kept(st, kReset, "glyphHeld");
                const std::string plain = Masks(st, kFirst);
                const std::string glyphed = Masks(st, kSecond);
                const int64 withinFirst = Kept(st, kFirst, "within");
                const int64 withinSecond = Kept(st, kSecond, "within");
                const int64 rootedFirst = Kept(st, kFirst, "rooted");
                const int64 rootedSecond = Kept(st, kSecond, "rooted");
                const int64 rootAmount = Kept(st, kSecond, "rootAmount");
                const int64 camels = int64(st.targets.size());

                const bool ok = camels == int64(kCamels) && rootData == 0 && glyphData == 1 && glyphHeld == 1 &&
                                glyphThird == glyphData && withinFirst == camels && withinSecond == camels &&
                                plain == "3/3/3" && glyphed == "7/7/7" && rootedFirst == 0 && rootedSecond == camels &&
                                rootAmount == glyphData;
                const std::string value = "plain=" + plain + ",glyphed=" + glyphed + ",within=" + Shown(withinFirst) + "/" +
                                          Shown(withinSecond) + ",rooted=" + Shown(rootedFirst) + "/" + Shown(rootedSecond) +
                                          ",glyph=" + Shown(glyphThird) + ",root=" + Shown(rootAmount);
                const std::string detail =
                    "wanted the scream's third effect at " + Shown(rootData) + " in the client's data and the glyph's at " +
                    Shown(glyphData) + "; the " + U(kCamels) + " Camels within 8 yards at both casts; at the first cast, " +
                    "without the glyph, each Camel's holder of " + U(kScream) + " with the fear and the speed (3) and no root; " +
                    "at the second, with " + U(kGlyph) + " on him, the fear, the speed and the root (7), the root's amount " +
                    Shown(glyphData);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kScream = 8122;
            static constexpr uint32 kGlyph = 55676;
            static constexpr uint32 kCamels = 3;
            static constexpr float kCamelAhead = 5.0f;
            static constexpr float kCamelAcross = 3.0f;
            static constexpr float kScreamRange = 8.0f;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kScreamMs = 2400;
            static constexpr uint32 kResetMs = 900;
            static constexpr uint32 kEndMs = 600;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kReset = 2;
            static constexpr uint32 kSecond = 3;
            static constexpr uint32 kEnd = 4;
            static constexpr size_t kSteps = kEnd + 1;

            /// Where each Camel stands at the setup, in the order of St::targets.
            std::vector<std::pair<float, float> > m_places;

            /// The whole yards from him to each Camel, comma-separated.
            std::string Distances(St const& st, Player* p) const
            {
                std::string out;
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    out += (i ? "," : "") + Shown(Yards(p, Get(st.targets[i])));
                }
                return out;
            }

            /// The amount of the third effect of the dummy aura holder of `spell` on `unit`; 0 when it holds none.
            static int64 AuraThird(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_2) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// What a Camel's holder of the scream, his, holds: 1 for a fear at effect 0, 2 for a speed aura at effect 1
            /// and 4 for a root at effect 2; 0 for no holder and for another caster's.
            static int64 ScreamMask(Unit* camel, ObjectGuid priest)
            {
                SpellAuraHolder* holder = camel ? camel->Auras().GetSpellAuraHolder(kScream) : NULL;
                if (!holder || holder->GetCasterGuid() != priest)
                {
                    return 0;
                }
                Aura* fear = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
                Aura* speed = holder->GetAuraByEffectIndex(EFFECT_INDEX_1);
                Aura* root = holder->GetAuraByEffectIndex(EFFECT_INDEX_2);
                return (fear && fear->GetModifier()->m_auraname == SPELL_AURA_MOD_FEAR ? 1 : 0) +
                       (speed && speed->GetModifier()->m_auraname == SPELL_AURA_MOD_INCREASE_SPEED ? 2 : 0) +
                       (root && root->GetModifier()->m_auraname == SPELL_AURA_MOD_ROOT ? 4 : 0);
            }

            /// Right after a scream acts: each Camel's mask, the Camels within the scream's range, the Camels that hold an
            /// aura of root of any spell, and the amount of the scream's third effect on the first Camel.
            void ReadScream(St& st, std::map<std::string, int64>& reads, Player* p, bool second)
            {
                int64 within = 0;
                int64 rooted = 0;
                std::string text;
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    Creature* camel = Get(st.targets[i]);
                    const int64 mask = ScreamMask(camel, p->GetObjectGuid());
                    reads["camel" + U(uint32(i))] = mask;
                    within += camel && p->Where().DistanceTo(camel->Where()) <= kScreamRange ? 1 : 0;
                    rooted += camel && camel->Auras().HasAuraType(SPELL_AURA_MOD_ROOT) ? 1 : 0;
                    text += (i ? ", " : "") + U(uint32(i + 1)) + ": " + Shown(mask) + " (" + HolderOf(camel, kScream) + ")";
                }
                reads["within"] = within;
                reads["rooted"] = rooted;
                reads["rootAmount"] = AuraThird(st.targets.empty() ? NULL : Get(st.targets[0]), kScream);
                m_rec.Note(std::string(second ? "the second" : "the first") + " scream: each Camel's holder as a mask of fear 1, speed 2, root 4: " +
                           text + "; " + Shown(within) + " within " + U(uint32(kScreamRange)) + " yards, " + Shown(rooted) +
                           " holding an aura of root; the first Camel's third effect's amount " + Shown(reads["rootAmount"]));
            }

            /// The three Camels' masks of step k as `a/b/c`.
            static std::string Masks(St const& st, uint32 k)
            {
                std::string out;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    out += (i ? "/" : "") + Shown(Kept(st, k, ("camel" + U(i)).c_str()));
                }
                return out;
            }
        };
    }

    void RegisterPriestPsychicScreamScenarios(Runner& r)
    {
        r.Register(new PriestPsychicScream());
    }
}
