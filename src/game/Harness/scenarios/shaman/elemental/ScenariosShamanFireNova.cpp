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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanFireNova.cpp
 * @brief Fire Nova (1660): each enemy holding the shaman's Flame Shock emits a wave of fire at the enemies around it.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Fire Nova (1535), its wave (8349), Flame Shock (8050) and Glyph of Fire Nova (55450), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& FireNovaPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 1535: 26 fields, fnv 7a960212
                { 1535, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8349: 72 fields, fnv 39dced30
                { 8349, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 47 }, { "eff1.EffectBonusCoefficient", 1042804638 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 9 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectRealPointsPerLevel", 1066192077 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 53 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55450: 49 fields, fnv 7edc958e
                { 55450, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 1125899906842624 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1660 `shaman-fire-nova`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Fire
         * Nova (1535) and Flame Shock (8050), and four Camels: A 10 yards ahead of him, B and C 4 yards to either side of A
         * (8 yards from each other, so each within the wave's 10 yards of the other two) and D 20 yards beyond A. Each step
         * is a wait whose act puts the Flame Shock on the Camels the step names, as the GM aura command puts it with him as
         * its caster, takes the cooldown off Fire Nova and casts it at A, triggered:
         *  1. only A holds his Flame Shock;
         *  2. A, B and C hold it.
         * Each wave (8349) is read as its SPELL_GO and the damage logs that follow it before the next SPELL_GO: its unit
         * target is the Camel it comes from, its hit and miss lists name the units it targeted (the unit target is in them
         * for its dummy effect; a unit whose hit missed is still named), and its logs name the units it hurt.
         *
         * `fireNova`: `fireNova=first=<emitters><targeted>,second=<emitters><targeted>,range=<lowest>-<highest>`: for each step
         * the number of waves and, for each Camel, whether it was targeted by a wave that did not come from it (A, B, C, D in
         * order). OK when step 1 sends one wave from A that names B and C and not D, and no log of it names A or D; step 2
         * sends three waves, one from each of A, B and C, each naming the other two of them and not D, no log of a wave
         * naming the Camel it came from; and each landed hit that did not crit deals (its damage and what was absorbed and
         * resisted) 8349's scaled range of the client's rule, 0.785 x the level's scaling 1004.4879 less or plus half
         * 0.112 of it, and 0.164 of his fire spell power through his done percents. A hit may miss or be resisted, so the
         * judge counts the units a wave named and never requires a landed hit. The master's 1535 has the 3.3.5 totem path:
         * no wave is cast at all, BUG at `first=0----`.
         */
        class ShamanFireNova : public ShamanProofScenario
        {
        public:
            ShamanFireNova() : ShamanProofScenario("shaman-fire-nova", 1660, "fireNova") {}

        protected:
            std::vector<uint32> Spells() const override { return { kFireNova, kFlameShock }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 0.0f, -4.0f }, { 20.0f, 0.0f } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), FireNovaPrints().begin(), FireNovaPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                Creature* camels[kCamels];
                bool all = st.targets.size() == kCamels;
                for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                {
                    camels[c] = Get(st.targets[c]);
                    all = all && camels[c] != NULL;
                }
                reads["camels"] = all ? 1 : 0;
                if (!all)
                {
                    m_rec.Note("the four Camels were not all spawned");
                    return;
                }
                size_t const first = k == 0 ? kCamelA : kCamelB;
                size_t const last = k == 0 ? kCamelA : kCamelC;
                for (size_t c = first; c <= last; ++c)
                {
                    PutAura(camels[c], kFlameShock, p);
                }
                std::string held;
                for (size_t c = 0; c < kCamels; ++c)
                {
                    int64 const holds = camels[c]->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid()) ? 1 : 0;
                    held += (c ? "/" : "") + U(uint32(holds));
                }
                SpellEntry const* nova = sSpellStore.LookupEntry(kFireNovaWave);
                SpellEffectEntry const* effect = nova ? nova->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                int64 const power = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
                if (nova && effect)
                {
                    reads["low"] = int64(p->Combat().SpellDamageBonusDone(camels[kCamelA], nova, uint32(ScaledLow()), SPELL_DIRECT_DAMAGE));
                    reads["high"] = int64(p->Combat().SpellDamageBonusDone(camels[kCamelA], nova, uint32(ScaledHigh()), SPELL_DIRECT_DAMAGE));
                }
                m_rec.Note("his Flame Shock on the Camels A/B/C/D: " + held + "; his fire spell power " + std::to_string(power) +
                           "; the range of a wave " + std::to_string(Kept(st, k, "low")) + " to " + std::to_string(Kept(st, k, "high")));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(kFireNova, true);
                p->CastSpell(camels[kCamelA], kFireNova, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "camels") != 1)
                {
                    return "BUG(the steps did not all run or the Camels were not spawned)";
                }
                std::vector<Emission> const waves[kSteps] = { EmissionsOf(st, 0, kFireNovaWave), EmissionsOf(st, 1, kFireNovaWave) };
                int64 const low = Kept(st, 0, "low");
                int64 const high = Kept(st, 0, "high");

                // Step 1: one wave from A naming B and C and not D; no log of it names A or D.
                bool firstOk = waves[0].size() == 1 && waves[0][0].from == int(kCamelA) && NamesOthers(waves[0][0], { kCamelB, kCamelC }) &&
                               !waves[0][0].named[kCamelD];
                firstOk = firstOk && (waves[0].empty() || (HurtOnly(waves[0][0], { kCamelB, kCamelC })));
                // Step 2: three waves, one from each of A, B and C, each naming the other two of them and not D.
                bool secondOk = waves[1].size() == 3;
                bool fromA = false, fromB = false, fromC = false;
                for (size_t i = 0; i < waves[1].size(); ++i)
                {
                    Emission const& wave = waves[1][i];
                    size_t const a = kCamelA, b = kCamelB, c = kCamelC;
                    fromA = fromA || wave.from == int(a);
                    fromB = fromB || wave.from == int(b);
                    fromC = fromC || wave.from == int(c);
                    std::vector<size_t> others;
                    for (size_t camel : { a, b, c })
                    {
                        if (int(camel) != wave.from)
                        {
                            others.push_back(camel);
                        }
                    }
                    secondOk = secondOk && wave.from >= 0 && others.size() == 2 && NamesOthers(wave, others) && !wave.named[kCamelD] &&
                               HurtOnly(wave, others);
                }
                secondOk = secondOk && fromA && fromB && fromC;
                bool rangeOk = low > 0 && high >= low;
                std::string hits;
                for (uint32 step = 0; step < kSteps; ++step)
                {
                    for (size_t i = 0; i < waves[step].size(); ++i)
                    {
                        for (size_t h = 0; h < waves[step][i].logs.size(); ++h)
                        {
                            Hurt const& log = waves[step][i].logs[h];
                            if (!log.crit)
                            {
                                rangeOk = rangeOk && log.total + kSlack >= low && log.total <= high + kSlack;
                            }
                            hits += (hits.empty() ? "" : ",") + std::string(1, char('A' + log.camel)) + "@" + U(step + 1) + "=" + std::to_string(log.total);
                        }
                    }
                }
                bool const ok = firstOk && secondOk && rangeOk;
                std::string const line = "first=" + WaveText(waves[0]) + ",second=" + WaveText(waves[1]) + ",range=" + std::to_string(low) + "-" +
                                         std::to_string(high);
                std::string const detail =
                    "Fire Nova (1535), cast at A with only A holding his Flame Shock (8050), sends one wave (8349) from A that names B and C "
                    "(within 10 yards of A) and not D, 20 yards beyond A, and no log of it hurts A (" + std::string(firstOk ? "so it did" : "it did not") +
                    "); with A, B and C holding it, it sends three waves, one from each, each naming the other two and not D, none hurting "
                    "the Camel it comes from (" + (secondOk ? "so they did" : "they did not") + "); each landed hit that did not crit dealt "
                    "within " + std::to_string(low) + " to " + std::to_string(high) + " (" + (rangeOk ? "all did" : "not all did") +
                    "); the logs by Camel and step: " + (hits.empty() ? std::string("none") : hits);
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFireNova = 1535;
            static constexpr uint32 kFireNovaWave = 8349;
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 2;
            static constexpr size_t kCamels = 4;
            static constexpr size_t kCamelA = 0;
            static constexpr size_t kCamelB = 1;
            static constexpr size_t kCamelC = 2;
            static constexpr size_t kCamelD = 3;
            static constexpr int64 kSlack = 3;                     ///< what a rounding of the bonus or of the half range may change
            /// 8349's effect 1 as the client's scaling gives it (spell scaling class 7, coefficient 0.785, variance 0.112): the
            /// level 85 value of the class's table is 1004.4879, the base points are the coefficient times it and the
            /// roll is up to half the variance of that, either way.
            static constexpr float kLevelScale = 1004.4879f;
            static constexpr float kCoefficient = 0.785f;
            static constexpr float kVariance = 0.112f;

            static int32 ScaledBase() { return int32(kCoefficient * kLevelScale); }
            static int32 ScaledRandom() { return int32(kCoefficient * kLevelScale * kVariance); }
            static int32 ScaledLow() { return ScaledBase() + (-ScaledRandom()) / 2; }
            static int32 ScaledHigh() { return ScaledBase() + ScaledRandom() / 2; }

            /// One hit of a wave's damage log: the Camel it hurt, its total (damage, absorbed and resisted) and whether it crit.
            struct Hurt
            {
                size_t camel = 0;
                int64 total = 0;
                bool crit = false;
            };

            /// One SPELL_GO of a wave: the Camel its unit target names (-1 for none), which Camels its hit and miss lists
            /// name, and the damage logs that followed it before the next SPELL_GO.
            struct Emission
            {
                int from = -1;
                bool named[kCamels] = { false, false, false, false };
                std::vector<Hurt> logs;
            };

            /// Whether the wave names every Camel of `camels`.
            static bool NamesOthers(Emission const& wave, std::vector<size_t> const& camels)
            {
                bool all = true;
                for (size_t camel : camels)
                {
                    all = all && wave.named[camel];
                }
                return all;
            }

            /// Whether every log of the wave names a Camel of `camels`.
            static bool HurtOnly(Emission const& wave, std::vector<size_t> const& camels)
            {
                bool only = true;
                for (size_t i = 0; i < wave.logs.size(); ++i)
                {
                    bool among = false;
                    for (size_t camel : camels)
                    {
                        among = among || camel == wave.logs[i].camel;
                    }
                    only = only && among;
                }
                return only;
            }

            /// Whether the list `open` (" hit=[" or " miss=[") of a decoded SPELL_GO names the role `target`.
            static bool ListNames(std::string const& go, char const* open)
            {
                size_t const at = go.find(open);
                if (at == std::string::npos)
                {
                    return false;
                }
                size_t const from = at + strlen(open);
                size_t const close = go.find(']', from);
                return close != std::string::npos && go.substr(from, close - from).find("target") != std::string::npos;
            }

            /// The waves of `spell` in step k's windows, in order of their SPELL_GO packets.
            std::vector<Emission> EmissionsOf(St const& st, uint32 k, uint32 spell) const
            {
                std::vector<Emission> waves;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    if (packet.payload.empty() || std::find(windows.begin(), windows.end(), packet.window) == windows.end())
                    {
                        continue;
                    }
                    if (packet.opcode == SMSG_SPELL_GO)
                    {
                        std::string text;
                        uint32 id = 0;
                        if (!Trace::DecodeSpellCast(true, &packet.payload[0], packet.payload.size(), m_rec.Roles(), text) ||
                            sscanf(text.c_str(), "spell=%u", &id) != 1 || id != spell)
                        {
                            continue;
                        }
                        Emission wave;
                        for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                        {
                            Trace::Roles roles = m_rec.Roles();
                            roles.target = st.targets[c].GetRawValue();
                            std::string as;
                            if (Trace::DecodeSpellCast(true, &packet.payload[0], packet.payload.size(), roles, as))
                            {
                                wave.named[c] = ListNames(as, " hit=[") || ListNames(as, " miss=[");
                                if (as.find(" target=target") != std::string::npos)
                                {
                                    wave.from = int(c);
                                }
                            }
                        }
                        waves.push_back(wave);
                    }
                    else if (packet.opcode == SMSG_SPELLNONMELEEDAMAGELOG && !waves.empty())
                    {
                        Trace::SpellDamageLog log;
                        if (!Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) || log.spell != spell)
                        {
                            continue;
                        }
                        for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                        {
                            if (st.targets[c].GetRawValue() == log.target)
                            {
                                Hurt hurt;
                                hurt.camel = c;
                                hurt.total = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                                hurt.crit = (log.hitInfo & 0x2) != 0;
                                waves.back().logs.push_back(hurt);
                            }
                        }
                    }
                }
                return waves;
            }

            /// `waves` as `<count><Camels they named that did not send them, by letter>`: `0` and then `-` for no wave.
            static std::string WaveText(std::vector<Emission> const& waves)
            {
                std::string named;
                for (size_t c = 0; c < kCamels; ++c)
                {
                    bool byOther = false;
                    for (size_t i = 0; i < waves.size(); ++i)
                    {
                        byOther = byOther || (waves[i].named[c] && waves[i].from != int(c));
                    }
                    named += byOther ? char('A' + c) : '-';
                }
                return U(uint32(waves.size())) + named;
            }
        };
    }

    void RegisterShamanFireNovaScenarios(Runner& r)
    {
        r.Register(new ShamanFireNova());
    }
}
