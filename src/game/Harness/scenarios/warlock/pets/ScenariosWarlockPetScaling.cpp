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
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockPetScaling.cpp
 * @brief The demons' scaling scenarios: the numbers a Felhunter follows of its warlock, and the five families' demons
 * built for him in turn. Orders 1302 and 1303.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock (StagedWarlockScenario) with kSpellPower spell power and
         * kHasteRating haste rating by StagePlayer and a spell penetration aura put on him by call (kPenetration), so
         * that each number a demon follows of him differs from the demon's own base: his spell crit is his natural one
         * (no Increased Critical Spell). Each read keeps the warlock's numbers (ReadOwner) and his demon's (ReadDemon)
         * and notes both; every expected number is reckoned from the warlock's read values of the same moment.
         */
        class WarlockDemonScenario : public StagedWarlockScenario
        {
        public:
            WarlockDemonScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            /// The warlock's numbers and his demon's at one read.
            struct Moment
            {
                bool read = false;
                OwnerRead owner;
                DemonRead demon;
            };

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            int32 SpellPower() const override { return kSpellPower; }
            int32 HasteRating() const override { return kHasteRating; }

            /// The spell penetration he holds, put on him before his demon is built.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPenetration);
                m_rec.Note("his spell penetration aura " + U(kPenetration) + " put on him by call: " +
                           std::to_string(p.GetInt32Value(PLAYER_FIELD_MOD_TARGET_RESISTANCE)));
            }

            /// `moment` kept and noted for the warlock `p` and his demon at this read.
            void Keep(Moment& moment, Player* p)
            {
                moment.read = true;
                moment.owner = ReadOwner(*p);
                moment.demon = ReadDemon(p->GetPet());
                m_rec.Note(OwnerText(moment.owner));
                m_rec.Note(DemonText(moment.demon));
            }

            /// The signed `value` as text.
            static std::string S(int64 value)
            {
                return std::to_string(value);
            }

            /// The demon's maximum health less the base plus the share of the owner's maximum health its creature takes,
            /// cut to a whole number (Warlock::DemonHealthShare), with the percent a Glyph of Voidwalker adds to the total
            /// when `glyph` is not 0.
            static int64 HealthDifference(OwnerRead const& owner, DemonRead const& demon, uint32 entry, int32 glyph)
            {
                double const total = double(demon.createHealth) + HealthShare(entry) * double(owner.maxHealth);
                uint32 const want = glyph ? uint32(total * double(100 + glyph) / 100.0) : uint32(total);
                return int64(demon.maxHealth) - int64(want);
            }

            /// The demon's maximum mana less the base plus the share of the owner's maximum mana its creature takes, cut to
            /// a whole number (Warlock::DemonManaShare).
            static int64 ManaDifference(OwnerRead const& owner, DemonRead const& demon, uint32 entry)
            {
                uint32 const want = demon.createMana + uint32(ManaShare(entry) * double(owner.maxMana));
                return int64(demon.maxMana) - int64(want);
            }

            /// The share of his maximum health a demon of creature `entry` takes on top of its base, as the head's
            /// Warlock::DemonHealthShare holds it (the retail 4.3.4 sniff's fit: the Imp 0.6450, the Felhunter 0.6916, the
            /// Voidwalker, Succubus and Felguard the Felhunter's); typed here so the file also builds on master.
            static double HealthShare(uint32 entry) { return entry == kImpEntry ? 0.6450 : 0.6916; }

            /// The share of his maximum mana, as Warlock::DemonManaShare holds it: the Imp 0.6584, the Felhunter and the
            /// Succubus 0.5316455 (13 pairs of the retail 4.3.4 sniff), the Voidwalker and the Felguard 0.5655.
            static double ManaShare(uint32 entry)
            {
                if (entry == kImpEntry)
                {
                    return 0.6584;
                }
                return entry == kFelhunterEntry || entry == kSuccubusEntry ? 0.5316455 : 0.5655;
            }

            /// `templateMs` x `castHaste` rounded to the millisecond, as Pet::DemonSwingTime reckons a demon's swing.
            static uint32 SwingTime(uint32 templateMs, float castHaste)
            {
                return uint32(float(templateMs) * castHaste + 0.5f);
            }

            /// The value of effect 0 of `spell` in the client's data; 0 when the store lacks the spell.
            static int32 DataValue(uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? info->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
            }

            static constexpr int32 kSpellPower = 3000;
            static constexpr int32 kHasteRating = 1000;
            static constexpr uint32 kPenetration = 26283;       ///< "Increased Spell Penetration 20": aura 123 of -20 on every magic school
            static constexpr uint32 kStepMs = 1500;
        };

        /**
         * S1302 `warlock-demon-scaling`: a level 85 human warlock with 3000 spell power, 1000 haste rating and a spell
         * penetration aura (26283, -20), no talents and his natural spell crit, and a Felhunter built for him (417, by
         * PetEntry). Steps, each read 300 ms after it (the cast step at 800 ms):
         *  1. a wait: the warlock's numbers (his maximum health H and mana M, spell power S, cast haste h, spell crit c,
         *     spell penetration p) and the Felhunter's;
         *  2. Fel Armor (28176) at himself, triggered, which raises his spell power: the same reads, one update later;
         *  3. a wait whose act puts Spell Haste (44605, 10% casting speed) on him by call: the same reads again.
         * The Felhunter is ended at the last read.
         *
         * `scaling`: `scaling=<health>/<mana>/<attack power>/<spell damage>/<haste>/<swing>/<crit>/<penetration>,
         * holders=<n>/6,refresh=<attack power>/<spell damage>/<haste>/<swing>`, the first eight the differences at the first read
         * between the Felhunter and its formulas (its base health plus Warlock::DemonHealthShare of H and base mana plus
         * Warlock::DemonManaShare of M, each cut to a whole number; 2 x its strength - 20 plus S; S / 2; h in millionths;
         * its template's swing time x h rounded; c; p), n the scaling passives it holds, and the last four the
         * differences from the formulas' attack power and spell damage after Fel Armor and one update (S read then) and of
         * its haste, in millionths, and its swing time after the haste aura and one update. OK at every difference 0 and
         * 6/6, with Fel Armor
         * having raised S and the aura having lowered h, and the swing time after the haste aura its template's x its new
         * haste; the master gives the Felhunter its base health and mana as built and the 0.57 / 0.15 shares of S, no cast
         * haste and no swing time of its owner's, no crit, no penetration and none of the six passives, and does not
         * follow him (BUG).
         */
        class WarlockDemonScaling : public WarlockDemonScenario
        {
        public:
            WarlockDemonScaling() : WarlockDemonScenario("warlock-demon-scaling", 1302, "scaling") {}

        protected:
            uint32 PetEntry() const override { return kFelhunterEntry; }
            uint32 CastReadMs() const override { return kFelArmorReadMs; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 28176: 72 fields, fnv 19479195
                    { 28176, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4295491592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.push_back({ 2825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } });
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), SelfAura(kFelArmor, kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                if (m_moments.size() != kSteps)
                {
                    m_moments.assign(kSteps, Moment());
                }
                if (!atRead)
                {
                    if (k == kHasted)
                    {
                        PutAura(p, kSpellHaste);
                        m_rec.Note("his cast haste raised by call: " + U(kSpellHaste) + " put on him, his cast haste " +
                                   std::to_string(Millionths(p->GetFloatValue(UNIT_MOD_CAST_HASTE))) + " millionths");
                    }
                    if (k == kLusted)
                    {
                        PutAura(p, kBloodlust);
                        if (Pet* demon = p->GetPet())
                        {
                            PutAura(demon, kBloodlust);
                        }
                        m_rec.Note("Bloodlust (" + U(kBloodlust) + ") put on him and his demon by call");
                    }
                    return;
                }
                Keep(m_moments[k], p);
                if (k + 1 == kSteps)
                {
                    EndDemon(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || m_moments.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                for (Moment const& moment : m_moments)
                {
                    if (!moment.read || !moment.demon.present)
                    {
                        return "BUG(a read or its demon was missing)";
                    }
                }
                Moment const& first = m_moments[kBefore];
                Moment const& armored = m_moments[kArmored];
                Moment const& hasted = m_moments[kHasted];
                OwnerRead const& owner = first.owner;
                DemonRead const& demon = first.demon;

                CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(kFelhunterEntry);
                uint32 const templateSwing = info ? info->MeleeBaseAttackTime : 0;

                int64 const health = HealthDifference(owner, demon, kFelhunterEntry, 0);
                int64 const mana = ManaDifference(owner, demon, kFelhunterEntry);
                int64 const attackPower = int64(demon.attackPower) - (2 * int64(demon.strength) - 20 + owner.spellPower);
                int64 const spellDamage = int64(demon.spellDamage) - owner.spellPower / 2;
                int64 const haste = Millionths(demon.castHaste) - Millionths(owner.castHaste);
                int64 const swing = int64(demon.swing) - int64(SwingTime(templateSwing, owner.castHaste));
                int64 const crit = int64(demon.crit) - owner.crit;
                int64 const penetration = int64(demon.penetration) - owner.penetration;

                int64 const armorAttack = int64(armored.demon.attackPower) -
                                          (2 * int64(armored.demon.strength) - 20 + armored.owner.spellPower);
                int64 const armorDamage = int64(armored.demon.spellDamage) - armored.owner.spellPower / 2;
                int64 const hasteAfter = Millionths(hasted.demon.castHaste) - Millionths(hasted.owner.castHaste);
                int64 const swingAfter = int64(hasted.demon.swing) -
                                         int64(SwingTime(templateSwing, hasted.owner.castHaste));

                // Bloodlust on both: the demon's swing takes it once, as its owner's cast haste holds it
                Moment const& lusted = m_moments[kLusted];
                int64 const swingLusted = int64(lusted.demon.swingNow) -
                                          int64(SwingTime(templateSwing, lusted.owner.castHaste));

                // what the differences are worth: the warlock's numbers moved where the scenario moved them
                bool const setup = owner.spellPower > 0 && owner.castHaste < 1.0f && owner.penetration < 0 &&
                                   armored.owner.spellPower > owner.spellPower &&
                                   hasted.owner.castHaste < armored.owner.castHaste && templateSwing > 0;
                bool const ok = setup && health == 0 && mana == 0 && attackPower == 0 && spellDamage == 0 && haste == 0 &&
                                swing == 0 && crit == 0 && penetration == 0 && demon.holders == 6 && armorAttack == 0 &&
                                armorDamage == 0 && hasteAfter == 0 && swingAfter == 0 &&
                                swingLusted >= -1 && swingLusted <= 1;
                std::string const value = "scaling=" + S(health) + "/" + S(mana) + "/" + S(attackPower) + "/" + S(spellDamage) +
                                          "/" + S(haste) + "/" + S(swing) + "/" + S(crit) + "/" + S(penetration) +
                                          ",holders=" + U(demon.holders) + "/6,refresh=" + S(armorAttack) + "/" +
                                          S(armorDamage) + "/" + S(hasteAfter) + "/" + S(swingAfter) +
                                          ",lust=" + S(swingLusted);
                char shares[160];
                snprintf(shares, sizeof(shares), "base health plus %.4f of his maximum health and base mana plus %.4f of his maximum mana",
                         HealthShare(kFelhunterEntry), ManaShare(kFelhunterEntry));
                std::string const detail = std::string("the Felhunter's maximum health and mana its ") + shares +
                                           " (each cut to a whole number), its attack power 2 x its strength - 20 plus his spell power, its "
                                           "spell damage half of it, its cast haste his and its swing time its template's x it, its crit "
                                           "and spell penetration his, the six scaling passives held; after Fel Armor (" + U(kFelArmor) +
                                           ") and one update its attack power and spell damage follow his raised spell power, after a haste "
                                           "aura (" + U(kSpellHaste) + ") and one update its cast haste and swing time follow his" +
                                           (setup ? std::string() : std::string("; the setup did not move his numbers"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFelArmor = 28176;
            static constexpr uint32 kSpellHaste = 44605;        ///< "Spell Haste": aura 65, casting speed +10% for 30 s
            static constexpr uint32 kFelArmorReadMs = 800;
            static constexpr uint32 kBloodlust = 2825;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kBefore = 0;
            static constexpr uint32 kArmored = 1;
            static constexpr uint32 kHasted = 2;
            static constexpr uint32 kLusted = 3;

            std::vector<Moment> m_moments;
        };

        /**
         * S1303 `warlock-demon-families`: the warlock of 1302 with five demons built for him in turn, each read 300 ms
         * after it is built, the one before it ended: an Imp (416, by PetEntry), a Voidwalker (1860) without and then with
         * Glyph of Voidwalker (56247, put on him by call, removed again), a Succubus (1863) and a Felguard (17252). The
         * last demon is ended at its read.
         *
         * `families`: `families=<imp>,<voidwalker>,<voidwalker with the glyph>,<succubus>,<felguard>,glyph=<per mille>`,
         * each demon's two differences `<health>/<mana>` between its maximum health and mana and the formulas (its base
         * plus the share of the warlock's maximum health and mana that its creature takes, Warlock::DemonHealthShare and
         * DemonManaShare, each cut to a whole number; the glyphed Voidwalker's health that total raised by the glyph's
         * percent, cut), and the glyphed Voidwalker's maximum health over the plain one's in thousandths, rounded. OK at
         * every difference 0 and 1200 (the glyph's 20%); the master gives each demon its base health and mana as built
         * and the glyph does nothing (BUG).
         */
        class WarlockDemonFamilies : public WarlockDemonScenario
        {
        public:
            WarlockDemonFamilies() : WarlockDemonScenario("warlock-demon-families", 1303, "families") {}

        protected:
            uint32 PetEntry() const override { return kImpEntry; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 56247: 26 fields, fnv b578834f
                    { 56247, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1099511627776 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                for (Demon demon : { DEMON_IMP, DEMON_VOIDWALKER, DEMON_SUCCUBUS, DEMON_FELGUARD })
                {
                    AppendDemonPrints(prints, demon);
                }
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                if (m_moments.size() != kSteps)
                {
                    m_moments.assign(kSteps, Moment());
                }
                if (!atRead)
                {
                    BuildDemon(k, p);
                    return;
                }
                Keep(m_moments[k], p);
                if (k + 1 == kSteps)
                {
                    EndDemon(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || m_moments.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                for (Moment const& moment : m_moments)
                {
                    if (!moment.read || !moment.demon.present)
                    {
                        return "BUG(a read or its demon was missing)";
                    }
                }
                int32 const glyph = DataValue(kGlyphOfVoidwalker);
                bool ok = glyph > 0;
                std::string value = "families=";
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    Moment const& moment = m_moments[k];
                    int64 const health = HealthDifference(moment.owner, moment.demon, kEntries[k], k == kGlyphed ? glyph : 0);
                    int64 const mana = ManaDifference(moment.owner, moment.demon, kEntries[k]);
                    value += (k ? "," : "") + S(health) + "/" + S(mana);
                    ok = ok && health == 0 && mana == 0 && moment.owner.maxHealth > 0 && moment.owner.maxMana > 0;
                }
                // the glyphed Voidwalker's maximum health over the plain one's, in thousandths, rounded
                uint64 const plain = m_moments[kPlain].demon.maxHealth;
                uint64 const raised = m_moments[kGlyphed].demon.maxHealth;
                int64 const perMille = plain ? int64((raised * 1000 + plain / 2) / plain) : 0;
                value += ",glyph=" + S(perMille);
                ok = ok && perMille == int64(1000 + glyph * 10);
                std::string const detail = "each demon's maximum health and mana its base plus its family's share of his maximum health and "
                                           "mana, each cut to a whole number, and the Voidwalker with Glyph of Voidwalker (" +
                                           U(kGlyphOfVoidwalker) + ", +" + S(glyph) + "% of its total health) at " + S(1000 + glyph * 10) +
                                           " thousandths of the one without";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Ends the demon he has and builds the one of step `k` for him: the Voidwalker of the glyphed step with the
            /// glyph put on him by call first, and any later demon with it taken off again.
            void BuildDemon(uint32 k, Player* p)
            {
                if (k == 0)
                {
                    return;                         // the Imp was built at the stage
                }
                EndDemon(p);
                if (k == kGlyphed)
                {
                    PutAura(p, kGlyphOfVoidwalker);
                    m_rec.Note("his Glyph of Voidwalker (" + U(kGlyphOfVoidwalker) + ") put on him by call: its effect 0 " +
                               S(DataValue(kGlyphOfVoidwalker)));
                }
                else if (k == kGlyphed + 1)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyphOfVoidwalker);
                    m_rec.Note("his Glyph of Voidwalker (" + U(kGlyphOfVoidwalker) + ") taken off by call");
                }
                if (!BuildOwnedPet(p, kEntries[k], P0.x, P0.y + kPetOffset, 0.0f, PetRunsAI()))
                {
                    m_rec.Note("his demon of creature " + U(kEntries[k]) + " was not built");
                }
            }

            static constexpr size_t kSteps = 5;
            static constexpr uint32 kPlain = 1;
            static constexpr uint32 kGlyphed = 2;
            static constexpr uint32 kEntries[kSteps] = { kImpEntry, kVoidwalkerEntry, kVoidwalkerEntry, kSuccubusEntry, kFelguardEntry };

            std::vector<Moment> m_moments;
        };
    }

    void RegisterWarlockPetScalingScenarios(Runner& r)
    {
        r.Register(new WarlockDemonScaling());
        r.Register(new WarlockDemonFamilies());
    }
}
