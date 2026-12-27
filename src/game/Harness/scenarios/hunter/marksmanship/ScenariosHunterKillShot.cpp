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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <cstdlib>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterKillShot.cpp
 * @brief Kill Shot's damage (2610) and Glyph of Kill Shot (2611).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kKillShot = 53351;
        constexpr uint32 kGlyphAura = 63067;
        constexpr uint32 kGlyphCooldown = 90967;
        constexpr uint32 kGlyphOfKillShot = 692;            ///< GlyphProperties id, a prime glyph
        constexpr uint32 kWeaponDamage = 1000;
        constexpr uint32 kCamelHealth = 1000000;
        constexpr uint32 kCamelLow = kCamelHealth * 15 / 100;

        /**
         * What the two Kill Shot scenarios share: a Camel without armor held low enough for Kill Shot, the ranged
         * weapon held at 1000 damage, and a Kill Shot made as the client's cast, a plain hit forced. The arrow lands
         * within the 1.5 s to the step's read.
         */
        class HunterKillShotScenario : public HunterProofScenario
        {
        public:
            HunterKillShotScenario(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1500;

            std::vector<uint32> KitSpells() const override { return { kKillShot }; }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints(
                {
// 53351: 49 fields, fnv cbac661b
{ 53351, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 116 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1061259575 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63067: 26 fields, fnv 59d16ced
{ 63067, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90967: 26 fields, fnv ba87eed9
{ 90967, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            /// `camel` without armor at `health` of a large maximum, with the state its next update would set.
            static void HoldCamel(Creature& camel, uint32 health)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(health);
                camel.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                NoArmor(camel);
            }

            /// A Kill Shot at `camel` in step k with a plain hit forced; the packet count before it is kept.
            void Shoot(St& st, uint32 k, Player& p, Creature& camel)
            {
                HoldRangedWeapon(p, kWeaponDamage);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                st.seen[k].reads["from"] = int64(m_rec.Packets().size());
                CastAsHandler(&p, kKillShot, &camel, uint8(k + 1));
            }

            /// The damage of the one Kill Shot hit since step k's cast; -1 for none or more than one.
            int64 Damage(St const& st, uint32 k, Player const& p)
            {
                std::vector<int64> const hits =
                    DamagesSince(m_rec, size_t(Kept(st, k, "from")), p, kKillShot);
                return hits.size() == 1 ? hits.front() : -1;
            }

            /// The seconds of Kill Shot's cooldown left: 0 for none, 10 for a whole one (cooldowns run on the wall
            /// clock, so a second may have gone by).
            static int64 CooldownLeft(Player& p)
            {
                if (!p.HasSpellCooldown(kKillShot))
                {
                    return 0;
                }
                int64 const left = int64(p.GetSpellCooldownDelay(kKillShot));
                return left >= 8 ? 10 : left;
            }
        };

        /**
         * S2610 `hunter-kill-shot`: ranged weapon damage held at 1000, two Kill Shots, ranged attack power 10000 and
         * then 20000. The client's text reads "$m2% weapon damage plus ${$RAP*0.45+$m1}", $m2 150 and $m1 543 at level
         * 85; the normalized weapon adds attack power times 2.8 / 14. So the hit is (1000 + 2000 + 543 + 4500) x 1.5 =
         * 12064, and 21814 at 20000. A share of 0.2 in place of 0.45 gives 8314 and 14314; both shares together (the
         * 0.45 of the world's row added to a 0.2 of the server's own) give 15064 and 27814.
         *
         * `hunterKillShot`: `ap10k=<damage>,ap20k=<damage>`, a damage within 2% of one of these numbers written as
         * that number. OK at `ap10k=12064,ap20k=21814`.
         */
        class HunterKillShotDamage : public HunterKillShotScenario
        {
        public:
            HunterKillShotDamage() : HunterKillShotScenario("hunter-kill-shot", 2610, "hunterKillShot") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    st.seen[k].reads["damage"] = Damage(st, k, *p);
                    m_rec.Note("his Kill Shot hit for " + std::to_string(Kept(st, k, "damage")));
                    return;
                }
                HoldCamel(*camel, kCamelLow);
                st.seen[k].reads["power"] = HoldRangedPower(*p, k == 0 ? 10000 : 20000);
                ReadyCast(*p, kKillShot);
                Shoot(st, k, *p, *camel);
                m_rec.Note("his ranged attack power " + std::to_string(Kept(st, k, "power")) + ", Kill Shot cast");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                int64 const low = Kept(st, 0, "damage");
                int64 const high = Kept(st, 1, "damage");
                if (low < 0 || high < 0 || Kept(st, 0, "power") != 10000 || Kept(st, 1, "power") != 20000)
                {
                    return "INVALID(a Kill Shot did not hit once, or his attack power did not hold; the notes name "
                           "both)";
                }
                std::string const value = "ap10k=" + std::to_string(Snap(low, { 8314, 12064, 15064 })) +
                                          ",ap20k=" + std::to_string(Snap(high, { 14314, 21814, 27814 }));
                bool const ok = value == "ap10k=12064,ap20k=21814";
                std::string const detail = "45% of ranged attack power joins the weapon sum before the 150%";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSteps = 2;

            /// `read`, written as the first of `known` it is within 2% of.
            static int64 Snap(int64 read, std::initializer_list<int64> known)
            {
                for (int64 wanted : known)
                {
                    if (std::llabs(read - wanted) * 50 <= wanted)
                    {
                        return wanted;
                    }
                }
                return read;
            }
        };

        /**
         * S2611 `hunter-glyph-of-kill-shot`: a hunter with Glyph of Kill Shot and a second Camel. The client's text
         * reads "If the damage from your Kill Shot fails to kill a target at or below $s1% health, your Kill Shot's
         * cooldown is instantly reset. This effect has a $90967d cooldown", $s1 20 and 90967 6 s. Steps: a Kill Shot; a
         * second at once (global cooldown off, nothing else), inside the 6 s; a third once the 6 s are over, the
         * cooldown taken off by call; one that kills the second Camel; one without the glyph; one with it whose hunter
         * is killed while the arrow flies.
         *
         * `hunterGlyphOfKillShot`: `left=<cooldown left after each of the first three>,held=<90967 on him after the
         * first>,kill=<left>,bare=<left>,dead=<hit or none>:<left>`. OK at
         * `left=0/10/0,held=1,kill=10,bare=10,dead=hit:10`.
         */
        class HunterGlyphOfKillShot : public HunterKillShotScenario
        {
        public:
            HunterGlyphOfKillShot()
                : HunterKillShotScenario("hunter-glyph-of-kill-shot", 2611, "hunterGlyphOfKillShot") {}

        protected:
            std::vector<uint32> Glyphs() const override { return { kGlyphOfKillShot }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 6.0f) };
            }

            bool TakesDamage() const override { return true; }
            bool Dies() const override { return true; }

            std::vector<Step> Steps() const override
            {
                Step kill = WaitRead(kStepMs, kReadMs);
                kill.killing = true;
                return
                {
                    WaitRead(kStepMs, kReadMs),             // k0: the first
                    WaitRead(9000, kReadMs),                // k1: the second at once, then 90967 runs out
                    WaitRead(kStepMs, kReadMs),             // k2: the third
                    kill,                                   // k3: the second Camel dies
                    WaitRead(kStepMs, kReadMs),             // k4: no glyph
                    WaitRead(kStepMs, kReadMs),             // k5: the hunter dies
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (k >= kSteps || !p || !camel || !second)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["left"] = CooldownLeft(*p);
                    reads["held"] = Holds(p, kGlyphCooldown);
                    reads["casts"] = CastsSince(m_rec, size_t(Kept(st, k, "from")), *p, kKillShot);
                    reads["damage"] = Damage(st, k, *p);
                    m_rec.Note("Kill Shot casts " + std::to_string(reads["casts"]) + ", hit for " +
                               std::to_string(reads["damage"]) + ", cooldown left " + std::to_string(reads["left"]) +
                               " s, 90967 on him " + std::to_string(reads["held"]) + ", the second Camel " +
                               (second->IsAlive() ? "alive" : "dead"));
                    reads["died"] = second->IsAlive() ? 0 : 1;
                    if (k == kDeadStep)
                    {
                        reads["dead"] = p->IsAlive() ? 0 : 1;
                        if (!p->IsAlive())
                        {
                            p->ResurrectPlayer(1.0f);
                        }
                    }
                    return;
                }
                Creature& at = k == kKillStep ? *second : *camel;
                HoldCamel(at, k == kKillStep ? 100 : kCamelLow);
                HoldRangedPower(*p, 10000);
                if (k == 1)
                {
                    p->GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellStore.LookupEntry(kKillShot));
                }
                else
                {
                    ReadyCast(*p, kKillShot);
                }
                if (k >= kKillStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyphCooldown);
                }
                if (k == kBareStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyphAura);
                }
                if (k == kDeadStep)
                {
                    p->CastSpell(p, kGlyphAura, true);
                }
                reads["glyph"] = Holds(p, kGlyphAura);
                reads["free"] = Holds(p, kGlyphCooldown) ? 0 : 1;
                Shoot(st, k, *p, at);
                if (k == kDeadStep)
                {
                    camel->Combat().DealDamage(p, p->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL,
                                               false);
                    m_rec.Note(std::string("the Camel strikes him down with the arrow in flight: ") +
                               (p->IsAlive() ? "alive" : "dead"));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                bool staged = Kept(st, kKillStep, "died") == 1 && Kept(st, kDeadStep, "dead") == 1 &&
                              Kept(st, kBareStep, "glyph") == 0 && Kept(st, 2, "free") == 1;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    // the second shot may be refused: without the glyph the first one's cooldown still runs
                    staged = staged && (k == 1 || Kept(st, k, "casts") == 1) &&
                             (k == kBareStep || Kept(st, k, "glyph") == 1);
                }
                if (!staged)
                {
                    return "INVALID(a shot, the glyph, the kill or the death did not stage; the notes name each step)";
                }
                std::string const value =
                    "left=" + Slashed({ Kept(st, 0, "left"), Kept(st, 1, "left"), Kept(st, 2, "left") }) +
                    ",held=" + std::to_string(Kept(st, 0, "held")) +
                    ",kill=" + std::to_string(Kept(st, kKillStep, "left")) +
                    ",bare=" + std::to_string(Kept(st, kBareStep, "left")) +
                    ",dead=" + (Kept(st, kDeadStep, "damage") > 0 ? "hit:" : "none:") +
                    std::to_string(Kept(st, kDeadStep, "left"));
                bool const ok = value == "left=0/10/0,held=1,kill=10,bare=10,dead=hit:10";
                std::string const detail = "the glyph makes Kill Shot ready once in 6 s, when the living target is at "
                                           "20% or less and the hunter lives";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSteps = 6;
            static constexpr uint32 kKillStep = 3;
            static constexpr uint32 kBareStep = 4;
            static constexpr uint32 kDeadStep = 5;
        };
    }

    void RegisterHunterKillShotScenarios(Runner& r)
    {
        r.Register(new HunterKillShotDamage());
        r.Register(new HunterGlyphOfKillShot());
    }
}
