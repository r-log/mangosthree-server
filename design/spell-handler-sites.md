# The spell handler sites

The registry in `src/game/spells/handlers/SpellHandlerRegistry.h` keys every handler by (site, spell id).
A site is one named top-level spell-id switch; its number is the value of an enumerator in
`src/game/spells/handlers/SpellHandlerSite.h`, which only the files that register or dispatch at a site
include. The enum is where a site is added.

## Retiring a site

A site is retired when the last case of its switch has moved into a class script. Its enumerator is
removed from the enum and a row is added to the table below, in the same change. The number is never
given to another site: the registry stores keys as plain numbers, so a reused number would route a
handler to the wrong switch. Retiring a site edits this note and the enum's own file only, so no header
that merely reads a site's key is rebuilt.

## Retired numbers

| Number | Site | Why retired |
| ---: | --- | --- |
| 1 | Aura::HandleAuraDummy's AT APPLY SPELLFAMILY_WARRIOR site | Retired with the warrior's last case there. |
| 3 | Aura::HandleAuraDummy's AT APPLY & REMOVE SPELLFAMILY_DRUID site | Retired with the druid's last case there. |
| 28 | Spell::EffectDummy's SPELLFAMILY_MAGE site | Retired with the mage's last case there. |
| 29 | Spell::EffectDummy's SPELLFAMILY_WARRIOR site | Retired with the warrior's last case there. |
| 31 | Spell::EffectDummy's SPELLFAMILY_HUNTER site | Retired with the hunter's last case there. |
| 32 | Spell::EffectDummy's SPELLFAMILY_PALADIN site | Retired with the paladin's last case there. |
| 35 | Aura::HandleAuraDummy's AT APPLY & REMOVE SPELLFAMILY_ROGUE site | Retired with the rogue's last case there. |
| 36 | Aura::HandleAuraDummy's AT APPLY & REMOVE SPELLFAMILY_HUNTER site | Retired with the hunter's last case there. |
| 38 | Aura::TriggerSpell's SPELLFAMILY_MAGE site | Retired with the mage's last case there. |
| 39 | Aura::TriggerSpell's SPELLFAMILY_HUNTER site | Retired with the hunter's last case there. |
| 40 | Aura::TriggerSpell's SPELLFAMILY_DRUID site | Retired with the druid's last case there. |
| 41 | Aura::TriggerSpell's SPELLFAMILY_SHAMAN site | Retired with the shaman's last case there. |
| 46 | Aura::PeriodicDummyTick's SPELLFAMILY_MAGE site | Retired with the mage's last case there. |
| 47 | Aura::PeriodicDummyTick's SPELLFAMILY_DRUID site | Retired with the druid's last case there. |
| 48 | Aura::PeriodicDummyTick's SPELLFAMILY_HUNTER site | Retired with the hunter's last case there. |
| 50 | SpellAuraHolder::HandleSpellSpecificBoosts's SPELLFAMILY_MAGE site | Retired with the mage's last case there. |
| 51 | SpellAuraHolder::HandleSpellSpecificBoosts's SPELLFAMILY_PRIEST site | Retired with the priest's last case there. |
| 52 | SpellAuraHolder::HandleSpellSpecificBoosts's SPELLFAMILY_HUNTER site | Retired with the hunter's last case there. |
| 54 | Spell::EffectScriptEffect's SPELLFAMILY_WARLOCK site | Retired with the warlock's last switch case. |
| 55 | Spell::EffectScriptEffect's SPELLFAMILY_PRIEST site | Retired with the priest's last switch case. |
| 58 | Spell::EffectScriptEffect's SPELLFAMILY_DEATHKNIGHT site | Retired with the death knight's last switch case. |
| 62 | UnitCombat::SpellHealingBonusDone's Lifebloom dummy-aura site | Retired with its two idol rows, which no item carries. |
| 65 | UnitAuras::HandleDummyAuraProc's SPELLFAMILY_MAGE site | Retired with the mage's last case there. |
| 66 | UnitAuras::HandleDummyAuraProc's SPELLFAMILY_WARLOCK site | Retired with the warlock's last switch case. |
| 67 | UnitAuras::HandleDummyAuraProc's SPELLFAMILY_PRIEST site | Retired with the priest's last switch case. |
| 68 | UnitAuras::HandleDummyAuraProc's SPELLFAMILY_DRUID site | Retired with the druid's last case there. |
| 69 | UnitAuras::HandleDummyAuraProc's SPELLFAMILY_ROGUE site | Retired with the rogue's last case there. |
| 70 | UnitAuras::HandleDummyAuraProc's SPELLFAMILY_PALADIN site | Retired with the paladin's last case there. |
| 71 | UnitAuras::HandleDummyAuraProc's SPELLFAMILY_SHAMAN site | Retired with the shaman's last case there. |
| 73 | UnitAuras::HandleSpellCritChanceAuraProc's SPELLFAMILY_MAGE site | Retired with the mage's last case there. |
| 76 | Aura::HandleAuraDummy's AT APPLY SPELLFAMILY_HUNTER site | Retired with the hunter's last case there. |
| 77 | Aura::HandleAuraDummy's AT APPLY shaman-family site | Retired with the shaman's last case there. |
| 78 | Aura::HandleAuraDummy's AT APPLY & REMOVE SPELLFAMILY_PALADIN site | Retired with the paladin's last case there. |
| 79 | Aura::PeriodicDummyTick's SPELLFAMILY_ROGUE site | Retired with the rogue's last case there. |
| 84 | Spell::EffectDummy's SPELLFAMILY_PRIEST site | Retired with the priest's last case there. |
| 85 | Spell::EffectDummy's SPELLFAMILY_DRUID site | Retired with the druid's last case there. |

Live numbers are the enumerators of `SpellHandlerSite`.
