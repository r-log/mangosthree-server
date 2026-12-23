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
#include "entities/creature/Pet.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockManaFeed.cpp
 * @brief Mana Feed's scenario: its second rank (85175) giving the warlock mana for a crit of his demon's Basic
 * Attack. Order 1348.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1348 `warlock-mana-feed`: Mana Feed's second rank (85175, put on him by call as a passive aura: 4% of his mana
         * for a crit of his demon's Basic Attack), his Felguard (Summon Felguard 30146, the Mastery passive 86478 taught as
         * in 1340), a Camel stunned for the strike (Self Stun, 76216, cast by the Camel at itself: a stunned unit has no
         * dodge, parry or block) and the Felguard given Precision (13843) and a sure crit (Denounce, 85509, aura 290
         * MOD_ALL_CRIT_CHANCE, put on it by call at +100: a creature's crit is its auras' sum,
         * UnitCombat::GetUnitCriticalChance, which the melee-class branch of UnitCombat::IsSpellCrit reads for Legion Strike). Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: the Felguard summoned (Summon Felguard's own effect); the step lasts 2.5 s, which settles its
         *     attack power at his spell power;
         *  2. at 2.8 s: the Felguard made ready as above and set down two yards west of the Camel, his mana set to half of
         *     his maximum by call and read in thousandths of it, Legion Strike cast at the Camel through the pet cast
         *     handler; the step lasts 0.6 s;
         *  3. at 3.4 s: his mana read again in thousandths of his maximum, the Felguard ended (EndSummonedDemon).
         *
         * `mana-feed`: `mana-feed=crit=<1 when the one damage log of 30213 is a crit>,before=<his mana before the strike, in
         * thousandths of his maximum>,after=<0.6 s after it>,gain=<the difference>`. OK when the Felguard stood and knew the
         * strike, the pet cast handler answered 255, exactly one damage log of 30213 came, about the Camel, and was a crit,
         * and the warlock gained 160 thousandths of his maximum (4%, his rank's effect 2, four times for a Felguard: the
         * patch notes of 4.1.0), within a thousandth below for the reads' rounding and 5 above as slack (no regeneration
         * lands between the reads: a player regenerates once every 2 s, two seconds' worth at once, about 18 thousandths,
         * and on the stepped clock his pulses fall near 0.1 s + 2k s). The master (at the wave's world,
         * whose proc row makes the demon's crit proc the generic trigger of the gift at its 1 point) gains 10: BUG. The
         * Imp's one-fold is unit-tested.
         */
        class WarlockManaFeed : public WarlockProcScenario
        {
        public:
            WarlockManaFeed() : WarlockProcScenario("warlock-mana-feed", 1348, "mana-feed") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonFelguard, kMasteryPassive }; }

            void AfterStage(Player& p) override
            {
                WarlockProcScenario::AfterStage(p);
                PutAura(&p, kManaFeedRank2);
                m_rec.Note("his Mana Feed rank 2 (" + U(kManaFeedRank2) + ") put on him by call: " + (p.Auras().HasAura(kManaFeedRank2) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStrikeMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                std::vector<SpellPrint> const first = {
                    // 86478: 26 fields, fnv d7de8265
                    { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), first.begin(), first.end());
                AppendDemonPrints(prints, DEMON_FELGUARD);
                std::vector<SpellPrint> const more = {
                    // 85175: 72 fields, fnv 458204fc
                    { 85175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 18 }, { "eff1.EffectSpellClassMask.Flags2", 268435456 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 3 }, { "eff2.EffectSpellClassMask.Flags2", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 30213: 49 fields, fnv 1161f578
                    { 30213, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 58 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 29 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85509: 26 fields, fnv bc976202
                    { 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 76216: 26 fields, fnv f74ac1fc
                    { 76216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            /// The damage logs of `spell` in step k's windows, in order, each as the damage log carries it.
            struct DamageLine
            {
                uint64 target;
                bool crit;
            };

            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.target, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }

            /// The warlock's mana in thousandths of his maximum.
            static int64 Permille(Player* p)
            {
                uint32 const maximum = p->GetMaxPower(POWER_MANA);
                return maximum ? int64(uint64(p->GetPower(POWER_MANA)) * 1000 / maximum) : -1;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    Pet* felguard = SummonDemon(*p, DEMON_FELGUARD);
                    reads["stands"] = felguard && felguard->GetEntry() == kFelguardEntry ? 1 : 0;
                    reads["talent"] = Holds(p, kManaFeedRank2);
                    m_rec.Note(OwnerText(ReadOwner(*p)));
                    m_rec.Note(std::string("he summons the Felguard: ") + (reads["stands"] ? "it stands" : "it is not his demon"));
                    return;
                }
                if (k == kEndStep)
                {
                    reads["after"] = Permille(p);
                    m_rec.Note("0.6 s after the strike his mana is " + std::to_string(reads["after"]) + " thousandths of his maximum");
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }

                // The strike: the Felguard ready, his mana at half, Legion Strike through the pet cast handler.
                Pet* pet = p->GetPet();
                reads["stands"] = pet && pet->GetEntry() == kFelguardEntry ? 1 : 0;
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Felguard, or no Camel to strike; nothing is cast");
                    return;
                }
                reads["knows"] = pet->HasSpell(kLegionStrike) ? 1 : 0;
                PutAura(pet, kPrecision);
                PutAuraAt(pet, kDenounce, kSureCrit, kTenMinutesMs, pet);
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                SelfCast(camel, kSelfStun);
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
                reads["precision"] = Holds(pet, kPrecision);
                reads["crit"] = int64(pet->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE));
                reads["stunned"] = Holds(camel, kSelfStun);
                reads["camel"] = int64(camel->GetObjectGuid().GetRawValue());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                reads["before"] = Permille(p);
                m_rec.Note(DemonText(ReadDemon(pet)));
                m_rec.Note("the Felguard holds Precision " + std::string(reads["precision"] ? "yes" : "no") + ", its all-crit auras sum " + std::to_string(reads["crit"]) +
                           "; the Camel is " + (reads["stunned"] ? "stunned" : "not stunned") + "; his mana is set to half: " + std::to_string(reads["before"]) +
                           " thousandths of his maximum");
                reads["cast"] = int64(PetCastAsHandler(p, pet, kLegionStrike, camel, uint8(k + 1)));
                m_rec.Note("the Felguard strikes: the pet cast handler answers " + std::to_string(reads["cast"]));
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
                ran = ran && Kept(st, kSummonStep, "stands") == 1 && Kept(st, kSummonStep, "talent") == 1 && Kept(st, kStrikeStep, "stands") == 1 &&
                      Kept(st, kStrikeStep, "knows") == 1 && Kept(st, kStrikeStep, "stunned") == 1 && Kept(st, kStrikeStep, "precision") == 1 &&
                      Kept(st, kStrikeStep, "crit") >= kSureCrit && Kept(st, kStrikeStep, "cast") == int64(SPELL_CAST_OK);

                std::vector<DamageLine> const lines = DamageLogs(kStrikeStep, kLegionStrike);
                bool const one = lines.size() == 1 && Kept(st, kStrikeStep, "camel") != -2 && lines[0].target == uint64(Kept(st, kStrikeStep, "camel"));
                bool const crit = one && lines[0].crit;
                int64 const before = Kept(st, kStrikeStep, "before");
                int64 const after = Kept(st, kEndStep, "after");
                int64 const gain = after - before;
                bool const gained = before > 0 && after > 0 && gain >= kWantedGain - kRounding && gain <= kWantedGain + kRegenSlack;

                std::string const value = std::string("mana-feed=crit=") + (crit ? "1" : "0") + ",before=" + std::to_string(before) + ",after=" +
                                          std::to_string(after) + ",gain=" + std::to_string(gain);
                bool const ok = ran && one && crit && gained;
                std::string const detail =
                    "a crit of the Felguard's Legion Strike (" + U(kLegionStrike) + ") gives the warlock who holds Mana Feed rank 2 (" + U(kManaFeedRank2) +
                    ") 4% of his maximum mana (the rank's third effect) four times over for a Felguard (the patch notes of 4.1.0), " + U(uint32(kWantedGain)) +
                    " thousandths; the master's proc casts the gift (" + U(kGift) + ") at its 1 point: 10";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonFelguard = 30146;
            static constexpr uint32 kMasteryPassive = 86478;      ///< the warlock's Mastery: aura 318 MASTERY, bp 8; learned from the trainer (87498), which the stage does not reach
            static constexpr uint32 kManaFeedRank2 = 85175;       ///< 4% (the third effect) of his maximum mana for a crit of his demon's Basic Attack
            static constexpr uint32 kGift = 91706;                ///< the energize the demon's passive (91702) casts: 1% by the data
            static constexpr uint32 kLegionStrike = 30213;
            static constexpr uint32 kDenounce = 85509;            ///< aura 290 at -100 by the data: put on the Felguard at +100 for a sure crit
            static constexpr uint32 kSelfStun = 76216;            ///< Self Stun - 6 seconds: MOD_STUN at the caster, physical, no mechanic
            static constexpr int32 kSureCrit = 100;
            static constexpr float kBiteYards = 2.0f;             ///< the Felguard stands this many yards west of the Camel it strikes
            static constexpr int64 kWantedGain = 4 * 4 * 10;      ///< 4% x the four-fold of 4.1.0, in thousandths of his maximum mana
            static constexpr int64 kRegenSlack = 5;               ///< slack above the wanted gain, in thousandths; no regeneration pulse (every 2 s) falls between the reads
            static constexpr int64 kRounding = 1;                 ///< each read of his mana in thousandths drops a fraction
            static constexpr uint32 kSummonMs = 2500;             ///< the summon, and the pet updates that settle its attack power
            static constexpr uint32 kStrikeMs = 600;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kStrikeStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockManaFeedScenarios(Runner& r)
    {
        r.Register(new WarlockManaFeed());
    }
}
