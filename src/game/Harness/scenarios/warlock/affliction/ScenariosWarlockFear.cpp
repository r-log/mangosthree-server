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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockFear.cpp
 * @brief Fear's scenario: Fear (5782) cast by a warlock at two hostile level 85 human players. Order 1316.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1316 `warlock-fear`: Fear (5782) cast by a level 85 human warlock with no talents, Precision (13843, by call) and
         * Fear learned, at two hostile level 85 human players (his enemies by free-for-all PvP), A eight yards ahead and
         * eight to one side and B eight yards ahead and eight to the other; the Camel stands ten yards ahead and is not
         * cast at. His mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each
         * a wait whose act is named:
         *  1. at 0.3 s: Fear at A, a cast of 1.7 s; the step lasts 2.5 s;
         *  2. at 2.8 s: what the cast left on A is read (the effects of its holder, its whole duration, whether A holds a
         *     root, whether Fear is on cooldown for him), then Fear taken off A by call, Glyph of Fear (56244) put on him by
         *     call and Fear at B; the step lasts 2.5 s, the cast's end and the glyph's cooldown in it;
         *  3. at 5.3 s: what the cast left on B is read as for A, and the cooldown packets of the second step are counted,
         *     then Fear at B again, at once; the step lasts 2.5 s;
         *  4. at 7.8 s: nothing done; the step marks the end.
         *
         * `fear`: `fear=eff=<A's holder's effects>/<B's>,whole=<ms, A's>/<B's>,root=<1 when the target holds a root, A>/<B>,
         * cooldown=<1 when Fear is on cooldown for him, after the first cast>/<after the glyphed one>,told=<cooldown packets
         * of the glyphed cast that name Fear and 5000 ms>,again=<refused as NOT_READY, or cast>`. OK when the unglyphed
         * holder holds effects 0 and 1 only (the retail 4.3.4 sniff, build 15595, 2012-05-28, packet 135944: the aura of
         * Fear has two effects), the glyphed one all three, each lasts 8000 ms on a player (the sniff), A holds no root and
         * B holds one, Fear is on no cooldown after the first cast and on one after the glyphed cast, his client is told
         * Fear's 5000 ms once (the glyph's text: "causes Fear to have a $s1 sec cooldown", its first effect 5) and the
         * second glyphed Fear is refused as NOT_READY. The master keeps the root with or without the glyph (effects
         * 0+1+2 both times), starts no cooldown and casts the second Fear: BUG.
         */
        class WarlockFear : public WarlockControlScenario
        {
        public:
            WarlockFear() : WarlockControlScenario("warlock-fear", 1316, "fear") {}

            void Prepare() override
            {
                m_hostileA = ObjectGuid();
                m_hostileB = ObjectGuid();
                WarlockControlScenario::Prepare();
            }

        protected:
            std::vector<uint32> Spells() const override { return { kFear }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kGlyphedMs), Wait(kAgainMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 5782: 72 fields, fnv 0a17642c
                    { 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 56244: 26 fields, fnv e75946ea
                    { 56244, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
                m_hostileA = StageHostile(p, kSideYards, kSideYards, "first");
                m_hostileB = StageHostile(p, kSideYards, -kSideYards, "second");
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
                if (k == kEnd)
                {
                    return;
                }
                Player* a = sPlayerRegistry.Find(m_hostileA);
                Player* b = sPlayerRegistry.Find(m_hostileB);
                if (!a || !b)
                {
                    m_rec.Note("a hostile player did not spawn");
                    return;
                }
                if (k == kUnglyphed)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kFear, a, uint8(k + 1)));
                    m_rec.Note("his Fear at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kGlyphed)
                {
                    ReadFear(reads, p, a, "A");
                    a->Auras().RemoveAurasDueToSpell(kFear);
                    reads["ended"] = Holds(a, kFear) ? 0 : 1;
                    PutAura(p, kGlyph);
                    reads["glyph"] = Holds(p, kGlyph);
                    m_rec.Note("Fear taken off A by call: " + std::string(reads["ended"] ? "gone" : "still held") + "; Glyph of Fear (" + U(kGlyph) +
                               ") put on him by call: " + (reads["glyph"] ? "held" : "not held"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kFear, b, uint8(k + 1)));
                    m_rec.Note("his Fear at B, glyphed: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadFear(reads, p, b, "B");
                reads["told"] = int64(CooldownsTold(kGlyphed, kFear, kGlyphCooldownMs));
                m_rec.Note("cooldown packets of the glyphed cast naming Fear and " + U(kGlyphCooldownMs) + " ms: " + U(uint32(reads["told"])));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kFear, b, uint8(k + 1)));
                m_rec.Note("his Fear at B again: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kUnglyphed, "cast") == int64(kFear) && Kept(st, kGlyphed, "cast") == int64(kFear) &&
                      Kept(st, kAgain, "cast") == int64(kFear) && Kept(st, kGlyphed, "ended") == 1 && Kept(st, kGlyphed, "glyph") == 1;
                CastPath const again = CastPathOf(kAgain);
                bool const refused = again.failed == kFear && again.result == int32(SPELL_FAILED_NOT_READY) && !again.start;
                bool const cast = again.start == kFear && !again.failed;
                std::string const value = std::string("fear=eff=") + Effects(Kept(st, kGlyphed, "mask")) + "/" + Effects(Kept(st, kAgain, "mask")) +
                                          ",whole=" + std::to_string(Kept(st, kGlyphed, "whole")) + "/" + std::to_string(Kept(st, kAgain, "whole")) +
                                          ",root=" + std::to_string(Kept(st, kGlyphed, "root")) + "/" + std::to_string(Kept(st, kAgain, "root")) +
                                          ",cooldown=" + std::to_string(Kept(st, kGlyphed, "cooldown")) + "/" + std::to_string(Kept(st, kAgain, "cooldown")) +
                                          ",told=" + std::to_string(Kept(st, kAgain, "told")) +
                                          ",again=" + (refused ? "refused NOT_READY" : cast ? "cast" : "neither");
                bool const ok = ran && Kept(st, kGlyphed, "mask") == 3 && Kept(st, kAgain, "mask") == 7 &&
                                Kept(st, kGlyphed, "whole") == kPlayerMs && Kept(st, kAgain, "whole") == kPlayerMs &&
                                Kept(st, kGlyphed, "root") == 0 && Kept(st, kAgain, "root") == 1 &&
                                Kept(st, kGlyphed, "cooldown") == 0 && Kept(st, kAgain, "cooldown") == 1 &&
                                Kept(st, kAgain, "told") == 1 && refused;
                std::string const detail =
                    "Fear (" + U(kFear) + ") holds its fear and its speed increase only (the retail 4.3.4 sniff, packet 135944), 8 s on a player, and keeps "
                    "the root of its third effect with Glyph of Fear (" + U(kGlyph) + "), which gives Fear a 5 s cooldown his client is told, so that a second "
                    "Fear is refused as not ready; the master keeps the root without the glyph, starts no cooldown and casts the second Fear";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kGlyph = 56244;             ///< Glyph of Fear: its first effect holds the 5 s cooldown
            static constexpr uint32 kGlyphCooldownMs = 5000;
            static constexpr int64 kPlayerMs = 8000;            ///< the whole duration of Fear on a player (the retail sniff)
            static constexpr float kSideYards = 8.0f;
            static constexpr uint32 kCastMs = 2500;             ///< Fear's 1.7 s and the time to its read
            static constexpr uint32 kGlyphedMs = 2500;
            static constexpr uint32 kAgainMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kUnglyphed = 0;
            static constexpr uint32 kGlyphed = 1;
            static constexpr uint32 kAgain = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_hostileA;                              ///< the first hostile player
            ObjectGuid m_hostileB;                              ///< the second

            /// What `target` holds of the Fear he cast, kept in `reads`: its holder's effects, its whole duration, whether it
            /// holds a root, and whether Fear is on cooldown for him.
            void ReadFear(std::map<std::string, int64>& reads, Player* p, Player* target, char const* which)
            {
                reads["mask"] = EffectsOf(target, kFear);
                reads["whole"] = HolderDuration(target, kFear);
                reads["root"] = target->Auras().HasAuraType(SPELL_AURA_MOD_ROOT) ? 1 : 0;
                reads["cooldown"] = p->HasSpellCooldown(kFear) ? 1 : 0;
                m_rec.Note(std::string("what his Fear left on ") + which + ": effects [" + Effects(reads["mask"]) + "], whole duration " +
                           std::to_string(reads["whole"]) + " ms, " + (reads["root"] ? "a root held" : "no root held") + "; Fear " +
                           (reads["cooldown"] ? "on" : "not on") + " cooldown for him");
            }

            /// The cooldown packets in step k's windows that name `spell` with `ms` milliseconds.
            uint32 CooldownsTold(uint32 k, uint32 spell, uint32 ms) const
            {
                Trace::Roles const& roles = m_rec.Roles();
                std::string const pair = U(spell) + ":" + U(ms);
                uint32 told = 0;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_SPELL_COOLDOWN);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        std::string text;
                        if (seen[i]->payload.empty() ||
                            !Trace::DecodeSpellCooldown(&seen[i]->payload[0], seen[i]->payload.size(), roles, text))
                        {
                            continue;
                        }
                        size_t const at = text.find(pair);
                        if (at != std::string::npos && at > 0 && (text[at - 1] == '[' || text[at - 1] == ',') &&
                            at + pair.size() < text.size() && (text[at + pair.size()] == ',' || text[at + pair.size()] == ']'))
                        {
                            ++told;
                        }
                    }
                }
                return told;
            }

            /// A level 85 human player `dx` and `dy` yards from the warlock, staged as the other players are, and his
            /// enemy: both in free-for-all PvP. The guid of the player; none when he did not spawn.
            ObjectGuid StageHostile(Player& p, float dx, float dy, char const* which)
            {
                float const x = P0.x + dx;
                float const y = P0.y + dy;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f);
                if (!hostile)
                {
                    m_rec.Note(std::string("the ") + which + " hostile player did not spawn");
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_rec.Note(std::string("the ") + which + " hostile player: level " + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
                return hostile->GetObjectGuid();
            }
        };
    }

    void RegisterWarlockFearScenarios(Runner& r)
    {
        r.Register(new WarlockFear());
    }
}
