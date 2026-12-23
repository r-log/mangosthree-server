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
#include "social/groups/Group.h"
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"
#include "entities/creature/Pet.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonicPact.cpp
 * @brief Demonic Pact's scenario: the talent (47236) and the aura (53646) it gives every demon of the warlock, for a
 * friend in his group. Orders 1352 and 1433 (the Pact beside Totemic Wrath and Flametongue).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1352 `warlock-demonic-pact`: Demonic Pact (47236, put on him by call as a passive aura: a dummy aura whose pet
         * aura, 53646, the world's `spell_pet_auras` row of 22.16.027 gives every demon of his) with a level 85 human mage,
         * the friend, 4 yards to his side and in his group (linked to an in-memory Group by Player::SetGroup), the Camel six
         * yards ahead and Precision (13843, by call). The Voidwalker is made by its summon spell (the fixture's SummonDemon)
         * and given the pet aura as a demon is given it; 53646 is an area aura of its owner's raid (MOD_SPELL_POWER_PCT, 10, 100
         * yards). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Voidwalker summoned; the step lasts 3.0 s;
         *  2. at 3.3 s: who holds 53646 is read, and the friend's aura (its type and amount); the Voidwalker is ended as a
         *     dismissed demon is (EndSummonedDemon); the step lasts 1.5 s;
         *  3. at 4.8 s: who holds 53646 is read; he and the friend leave the group; the step lasts 1.0 s.
         *
         * `pact`: `pact=held=<1 when the Voidwalker held 53646>/<he>/<the friend>,friend=<the aura type of the friend's
         * 53646>/<its amount>,after=<1 when the Voidwalker still held it>/<he>/<the friend>,own=<his damage done percent of
         * the talent's own effect>` (the demon read after it is gone: 0). OK at `held=1/1/1,friend=317/10,after=0/0/0,own=2`
         * (own: the amount of 47236's own third effect on him, MOD_DAMAGE_PERCENT_DONE of misc 36, +2 percent; read at step 2.
         * Not the sum of the type: Demonic Knowledge (84740, +15 on Fire and Shadow) is in that sum and made it 17) (the text: "your summoned demon grants the Demonic Pact
         * effect to all nearby friendly party and raid members. The Demonic Pact effect increases spell power by $53646s1%",
         * 10; the area aura of a pet reads its owner's group, and the holders of the owner and the friend end with the
         * demon). The master at the same world agrees: a proof line of the world's row.
         */
        class WarlockDemonicPact : public WarlockKeeperScenario
        {
        public:
            WarlockDemonicPact() : WarlockKeeperScenario("warlock-demonic-pact", 1352, "pact") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kDismissMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kDemonicPact, kDemonicPactAura });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                WarlockKeeperScenario::AfterStage(p);
                PutAura(&p, kDemonicPact);
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                float const y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                    friendPlayer->SetGroup(m_group.get(), 0);
                }
                m_rec.Note("Demonic Pact (" + U(kDemonicPact) + ") put on him by call: " + (p.Auras().HasAura(kDemonicPact) ? "held" : "not held") +
                           "; the friend, a level " + U(kFriendLevel) + " mage, " + (m_friend ? "spawned" : "was not spawned") + " in his group");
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
                Player* friendPlayer = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (k == kSummon)
                {
                    reads["friend"] = friendPlayer ? 1 : 0;
                    reads["talent"] = Holds(p, kDemonicPact);
                    Pet* demon = SummonDemon(*p, DEMON_VOIDWALKER);
                    reads["made"] = demon && demon->GetEntry() == kVoidwalkerEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Voidwalker" : "no such demon"));
                    return;
                }
                Pet* demon = p->GetPet();
                reads["onDemon"] = Holds(demon, kDemonicPactAura);
                reads["onHim"] = Holds(p, kDemonicPactAura);
                reads["onFriend"] = Holds(friendPlayer, kDemonicPactAura);
                Aura const* aura = friendPlayer ? friendPlayer->Auras().GetAura(kDemonicPactAura, EFFECT_INDEX_0) : NULL;
                reads["friendType"] = aura ? int64(aura->GetModifier()->m_auraname) : 0;
                reads["friendAmount"] = aura ? int64(aura->GetModifier()->m_amount) : 0;
                m_rec.Note("53646 held by the Voidwalker " + std::to_string(reads["onDemon"]) + ", by him " + std::to_string(reads["onHim"]) +
                           ", by the friend " + std::to_string(reads["onFriend"]) + "; the friend's aura type " + std::to_string(reads["friendType"]) +
                           ", amount " + std::to_string(reads["friendAmount"]));
                // The talent's own third effect alone: the sum over every MOD_DAMAGE_PERCENT_DONE of misc 36 also holds Demonic
                // Knowledge's (84740, +15 on Fire and Shadow, the Demonology passive), which read 17 in the box run.
                Aura const* ownAura = p->Auras().GetAura(kDemonicPact, EFFECT_INDEX_2);
                reads["own"] = ownAura && ownAura->GetModifier()->m_auraname == SPELL_AURA_MOD_DAMAGE_PERCENT_DONE && ownAura->GetModifier()->m_miscvalue == int32(kOwnMask)
                                   ? int64(ownAura->GetModifier()->m_amount) : -1;
                m_rec.Note("his own damage done percent from the talent (47236's third effect, aura 79, misc 36): " + std::to_string(reads["own"]));
                if (k == kDismiss)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Voidwalker ended as a dismissed demon is");
                }
                else if (k == kEnd)
                {
                    LeaveTheGroup(p, friendPlayer);
                }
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
                ran = ran && Kept(st, kSummon, "friend") == 1 && Kept(st, kSummon, "talent") == 1 && Kept(st, kSummon, "made") == 1;
                std::string const value = "pact=held=" + std::to_string(Kept(st, kDismiss, "onDemon")) + "/" + std::to_string(Kept(st, kDismiss, "onHim")) + "/" +
                                          std::to_string(Kept(st, kDismiss, "onFriend")) + ",friend=" + std::to_string(Kept(st, kDismiss, "friendType")) + "/" +
                                          std::to_string(Kept(st, kDismiss, "friendAmount")) + ",after=" + std::to_string(Kept(st, kEnd, "onDemon")) + "/" +
                                          std::to_string(Kept(st, kEnd, "onHim")) + "/" + std::to_string(Kept(st, kEnd, "onFriend")) + ",own=" +
                                          std::to_string(Kept(st, kDismiss, "own"));
                bool const ok = ran && Kept(st, kDismiss, "own") == kOwnPercent && Kept(st, kDismiss, "onDemon") == 1 && Kept(st, kDismiss, "onHim") == 1 && Kept(st, kDismiss, "onFriend") == 1 &&
                                Kept(st, kDismiss, "friendType") == kAuraType && Kept(st, kDismiss, "friendAmount") == kPercent &&
                                Kept(st, kEnd, "onDemon") == 0 && Kept(st, kEnd, "onHim") == 0 && Kept(st, kEnd, "onFriend") == 0;
                std::string const detail =
                    "Demonic Pact (" + U(kDemonicPact) + ") gives the Voidwalker " + U(kDemonicPactAura) + " (the world's pet aura row), which the demon spreads "
                    "to his group as +10 percent spell power (aura type 317, the text \"your summoned demon grants the Demonic Pact effect to all nearby "
                    "friendly party and raid members\"), and which leaves all three with the demon; the talent's own effect gives him 2 percent damage done";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonicPact = 47236;
            static constexpr uint32 kDemonicPactAura = 53646;
            static constexpr int64 kAuraType = 317;             ///< SPELL_AURA_MOD_SPELL_POWER_PCT: the aura of 53646's first effect
            static constexpr int64 kPercent = 10;               ///< its amount: the spell power the Demonic Pact effect gives (the text "increases spell power by $53646s1%")
            static constexpr int64 kOwnPercent = 2;             ///< the talent's own effect (47236, MOD_DAMAGE_PERCENT_DONE, 2 points, misc 36): the damage done percent it gives him
            static constexpr uint32 kOwnMask = 36;              ///< that effect's misc value (Fire and Shadow)
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr uint32 kSummonMs = 3000;
            static constexpr uint32 kDismissMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kDismiss = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;

            /// He and the friend leave the group, which is deleted.
            void LeaveTheGroup(Player* p, Player* friendPlayer)
            {
                if (!m_group)
                {
                    return;
                }
                if (p->GetGroup() == m_group.get())
                {
                    p->SetGroup(NULL);
                }
                if (friendPlayer && friendPlayer->GetGroup() == m_group.get())
                {
                    friendPlayer->SetGroup(NULL);
                }
                m_group.reset();
                m_rec.Note("he and the friend left the group");
            }

            ObjectGuid m_friend;
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored
        };
        /**
         * S1433 `warlock-demonic-pact-exclusive`: Demonic Pact's aura (53646: APPLY_AREA_AURA_RAID, MOD_SPELL_POWER_PCT of 10), the
         * shaman's Totemic Wrath (77747: the same aura type, 10) and Flametongue Totem's (52109: 6, misc 126), put on one level 85
         * human warlock by call (each as the GM aura command puts it, the warlock as caster; `spell_info.py 53646 77747 52109`)
         * in turn and together, the total of SPELL_AURA_MOD_SPELL_POWER_PCT he holds read after each (an area aura of its
         * caster lands on him at the aura's own update, so each read comes at the next step's act). Steps, each a wait of
         * 1.5 s whose act is named:
         *  1. the base read; Demonic Pact put on him;
         *  2. Demonic Pact read; Totemic Wrath put on him;
         *  3. both read; both taken off, Flametongue Totem put on him;
         *  4. Flametongue read; Demonic Pact put on him;
         *  5. Demonic Pact and Flametongue read; both taken off; the step marks the end.
         *
         * `pactexclusive`: `pactexclusive=base=<total>,pact=<total>,pact+wrath=<total>/<holders of 53646 and 77747>,flame=<total>,
         * pact+flame=<total>/<holders of 53646 and 52109>,power=<his shadow spell power at the five reads>` (percent; the power
         * in points). A PIN of the engine's values, not a claim: the three auras stand together (SpellMgr.cpp:1823-1827: 52109
         * is passive and 53646 is not; SpellMgr.cpp:2745-2748: 77747 has no class options, so it stands beside 53646) and each
         * aura 317 multiplies spell power (UnitCombatBonus.cpp). Retail's rule is unknown (#932 Left: "whether the
         * engine keeps them exclusive is read on the live round first"). OK at `base=0,pact=10,pact+wrath=20/11,flame=6,
         * pact+flame=16/11,power=<about 3000/3300/3630/3180/3498>`: each alone gives its own amount and together the amounts
         * add (20, 16), both holders held; the power read is what the engine uses (each aura multiplies; the sum of
         * amounts is not the effect). The master reads the same aura rules: the line is the same on both trees.
         */
        class WarlockDemonicPactExclusive : public WarlockSpecProofScenario
        {
        public:
            WarlockDemonicPactExclusive() : WarlockSpecProofScenario("warlock-demonic-pact-exclusive", 1433, "pactexclusive") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 53646: 49 fields, fnv fbce7724
                    { 53646, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77747: 26 fields, fnv 5a5a083f
                    { 77747, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 52109: 26 fields, fnv 76cd4814
                    { 52109, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                reads["total"] = int64(p->Auras().GetTotalAuraModifier(AuraType(kSpellPowerPct)));
                reads["power"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
                reads["pact"] = Holds(p, kPact);
                reads["wrath"] = Holds(p, kWrath);
                reads["flame"] = Holds(p, kFlame);
                m_rec.Note("his spell power percent total " + std::to_string(reads["total"]) + "; holds Demonic Pact " + std::to_string(reads["pact"]) + ", Totemic Wrath " +
                           std::to_string(reads["wrath"]) + ", Flametongue " + std::to_string(reads["flame"]));
                if (k == 0 || k == 3)
                {
                    PutAura(p, kPact, p);
                }
                else if (k == 1)
                {
                    PutAura(p, kWrath, p);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kPact);
                    p->Auras().RemoveAurasDueToSpell(kWrath);
                    PutAura(p, kFlame, p);
                }
                else
                {
                    p->Auras().RemoveAurasDueToSpell(kPact);
                    p->Auras().RemoveAurasDueToSpell(kFlame);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                // The step after a put reads it: base at step 1's act (before the first put lands the read is step 0's own), so
                // the reads are: base = step 0, pact = step 1, pact+wrath = step 2, flame = step 3, pact+flame = step 4.
                int64 const base = Kept(st, 0, "total"), pact = Kept(st, 1, "total"), both = Kept(st, 2, "total"), flame = Kept(st, 3, "total"), flames = Kept(st, 4, "total");
                std::string const bothHeld = std::to_string(Kept(st, 2, "pact")) + std::to_string(Kept(st, 2, "wrath"));
                std::string const flamesHeld = std::to_string(Kept(st, 4, "pact")) + std::to_string(Kept(st, 4, "flame"));
                bool const ok = base == 0 && pact == 10 && both == 20 && flame == 6 && flames == 16 && bothHeld == "11" && flamesHeld == "11";
                std::string const value = "pactexclusive=base=" + std::to_string(base) + ",pact=" + std::to_string(pact) + ",pact+wrath=" + std::to_string(both) + "/" + bothHeld +
                                          ",flame=" + std::to_string(flame) + ",pact+flame=" + std::to_string(flames) + "/" + flamesHeld +
                                          ",power=" + std::to_string(Kept(st, 0, "power")) + "/" + std::to_string(Kept(st, 1, "power")) + "/" + std::to_string(Kept(st, 2, "power")) + "/" +
                                          std::to_string(Kept(st, 3, "power")) + "/" + std::to_string(Kept(st, 4, "power"));
                std::string const detail =
                    "Demonic Pact (" + U(kPact) + ") gives 10 percent spell power and, beside Totemic Wrath (" + U(kWrath) + ") or Flametongue Totem (" + U(kFlame) +
                    "), the amounts add (a pin of the engine: the three stand together, SpellMgr.cpp:1823 and :2745, and each multiplies spell power, UnitCombatBonus.cpp; retail's rule is unknown, #932 Left: read on the live round)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPact = 53646;
            static constexpr uint32 kWrath = 77747;
            static constexpr uint32 kSpellPowerPct = 317;       ///< SPELL_AURA_MOD_SPELL_POWER_PCT, the aura type of the three auras' first effect
            static constexpr uint32 kFlame = 52109;
            static constexpr uint32 kWaitMs = 1500;
            static constexpr size_t kSteps = 5;
        };
    }

    void RegisterWarlockDemonicPactScenarios(Runner& r)
    {
        r.Register(new WarlockDemonicPact());
        r.Register(new WarlockDemonicPactExclusive());
    }
}
