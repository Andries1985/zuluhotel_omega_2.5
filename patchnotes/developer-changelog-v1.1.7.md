# Developer Changelog - v1.1.7
**Range:** `ee51441` (merge of #364, Patch 1.1.6, on Live-Shard) -> this commit
**Branch:** Patch-1.1.7 (branched from Live-Shard at `ee51441`)
**Date:** 2026-12-24 to 2027-01-01
**Commits in range:** `7520001` (the review, merged in #365), `7d78d0c` (the new server core), `ec81a3d` (the core of 2026-12-30 and `.go`), `88eb37d` (the area lookup), `fda5570` (the page box in `.areas`), `e975482` (the deploy steps with `StartHere.bat`), `9b33184` (pets at houses, "fetch" off), `b69e158` (pets on ships, "fetch" of totems and hired warriors), `253427a` (boarding from the edge of a deck, totem message) and this commit (harmful songs in safe areas, other players' pets in protected areas)
**Files changed:** 530 changed, 7 new and 5 deleted, plus this release's 3 `patchnotes/` files. The full list is section 23.

> A review of the whole repository, package by package. The findings were checked by hand, picked by Alryc and fixed on 2026-12-24, then play-tested on throwaway copies of the live world on 2026-12-24 and 2026-12-25.
> Item numbers (`H`, `M`, `L`, `E`) are those of the review. Items left out of this file on purpose are in section 21.
> Built with `ecompile -A -b -f`: 2026-12-30, with the new core's `ecompile`, 1,159 scripts, 0 errors (the `.src` files not built are in the disabled packages).

---

## Table of Contents

1. [Scope Summary](#1-scope-summary)
2. [New and Deleted Files](#2-new-and-deleted-files)
3. [Shared Includes](#3-shared-includes)
4. [Combat and Skill Checks](#4-combat-and-skill-checks)
5. [Monster AI](#5-monster-ai)
6. [Spawnpoints and Champions](#6-spawnpoints-and-champions)
7. [Spells, Scrolls and Books](#7-spells-scrolls-and-books)
8. [Songs and Verses](#8-songs-and-verses)
9. [Protected Areas](#9-protected-areas)
10. [Pets, Mounts and Warriors for Hire](#10-pets-mounts-and-warriors-for-hire)
11. [Omega Cache and Crafting](#11-omega-cache-and-crafting)
12. [Gathering, Farming and Potions](#12-gathering-farming-and-potions)
13. [Houses and Boats](#13-houses-and-boats)
14. [Vendors, Bank and Vanity Shop](#14-vendors-bank-and-vanity-shop)
15. [Guilds and Towns](#15-guilds-and-towns)
16. [Color Wars, King of the Hill, PvP Stone, Bomberman](#16-color-wars-king-of-the-hill-pvp-stone-bomberman)
17. [Loot, Artifacts and Events](#17-loot-artifacts-and-events)
18. [Accounts and Login](#18-accounts-and-login)
19. [Windows, Player Commands and Staff Tools](#19-windows-player-commands-and-staff-tools)
20. [Performance](#20-performance)
21. [Left on Purpose](#21-left-on-purpose)
22. [Testing](#22-testing)
23. [File List](#23-file-list)
24. [New Server Core](#24-new-server-core)
25. [Deploy](#25-deploy)
26. [Risk and Regression Notes](#26-risk-and-regression-notes)

---

## 1. Scope Summary

About 450 faults, no new systems, and a new server core (section 24). The same few patterns account for most of them:

- **Results not checked.** `CreateItemInBackpack`, `MoveItemToContainer`, `SubtractAmount` and `DestroyItem` can fail (full pack, item in use). Scripts now create first and take after, or pay first and create after, and put things back or at the player's feet when a step fails.
- **State read before a window or a pause and used after it.** Rank, ownership, prices, distances and amounts are now read again right before the action, inside `set_critical` where two people can act at once.
- **Members that do not exist.** `mob.hp`, `.mana`, `.dexterity`, `who.weapon.skillid`, `targ.cmdlvl`. In eScript the read gives an error value that compares in surprising ways, so the code ran and did the wrong thing.
- **`CheckSkill` on NPCs always succeeds**, so creatures always resisted. NPC resistance is now rolled (`MagicResistRoll`, section 3).
- **Properties without `#` that outlived a restart**, and properties with `#` that should have.
- **Missing realm arguments**, which put or searched things on `britannia`.
- **A window closed with a right-click.** When a gump has text fields, ticks or radios, the client's close arrives as button 1. No OK button may have id 1.

Fixes from the start of the branch, before the review: Rikktor and Nyx healing to full when their AI restarted (`modsetup.inc`, `#ModHpFilled`), firebreathing pets hitting their master and missing the target (`tamed.src`), the swapped skills in `make_crafter_boosts.src`, nightshade's product number in `plants.cfg`, the startup login block (section 18) and faster fish regrowth in the wild (section 12).

---

## 2. New and Deleted Files

| File | What |
|---|---|
| `pkg/opt/ArtifactSystem/logon.src` | New. Checks the player's backpack for expired artifacts at login |
| `pkg/opt/shilitems/itemdestroyer.src` | New. Named by `skilladvancerequip.src` but missing; removes staff and monster-only gear from players |
| `pkg/opt/townstones/ondelete.src` | New. Cleans town data when a character is deleted |
| `pkg/opt/areas/golocs.cfg` | New. Where `.go` puts you in each area (section 19) |
| `scripts/include/ipban.inc` | New. `IPBan_Matches`, `IPBan_IsListed`; one check for login, logon, reconnect and `.ipban` |
| `scripts/include/testshard.inc` | New. Test shard = `Port 2598` on the first `GameServer` in `config/servers.cfg` |
| `scripts/misc/asktext.src` | New. A text question that always answers and closes after 60 seconds. Vendors and bankers need it compiled |
| `pkg/commands/commands/gm/reducephysical.src`, `reducepoison.src` | Deleted. Nothing read what they set |
| `pkg/systems/combat/herd.src` | Deleted. Copy of `:herding:herd`, which the three enchanted crooks now use |
| `pkg/opt/alryc/textcmd/test/memdump.src` | Deleted. The new core lacks the functions it called |
| `scripts/textcmd/admin/makemoongates.src` | Deleted. Built wrong gates; the real ones are in `pkg/opt/moongates` |

---

## 3. Shared Includes

These are included almost everywhere, so nothing short of a full compile is enough.

| Include | Change |
|---|---|
| `scripts/include/spelldata.inc` | `MagicResistRoll` (real roll for NPCs), `CurseAfterProtection`, `IsSpellPvPBlockedByArea`, `ScrollSpellReachedCast`; `TryToCast` marks when it took a scroll's options; `SmartAoE` never returns the caster; area rules through `PvpOffAt`; `BurnSelf` argument order |
| `scripts/include/damages.inc` | `PvpOffAt(mob)` (No-PK or safe area), `IsItemPvPBlockedByArea(by_who, who)`; guild check on the hit list reads `who.guild` |
| `scripts/include/dotempmods.inc` | `CanModNoConflict`, `EndLicheForm`; `UndoTheMod` gives back separate stat amounts; poison is logged when it lands |
| `scripts/include/resourcemanager.inc` | `PayResource`, `ConsumeTwoResources`, `IsStoreInReach` (section 11) |
| `scripts/include/itemutil.inc` | `IsInOwnPack`, `CreateInPackOrAtFeet`, `IsListedFood`; metal and leather lists complete; `IsFish` without the apples; `DupeItem` drops `EquippedAlready` |
| `scripts/include/npcboosts.inc` | `MayHealItself`, `NpcFleePoint`, `CanTurnOn`, `IsResProtected` (section 5) |
| `scripts/include/starteqp.inc` | Hit script multipliers from the right list, loot rolls, loot level 11 tiers (section 17) |
| `scripts/include/areas.inc` | A city is a region of `Type City` in `regions.cfg`. Protected: all but Buccaneer's Den, Delucia, Papua and Serpent's Hold |
| `scripts/include/random.inc` | `Random()` is `RandomInt()`, plus `RandomFloat()` for a fraction |
| `scripts/include/NameChecker.inc` | A name that passed is not searched again (`NameChecked`); town list no longer saved |
| `pkg/std/housing/utility.inc` | `MayManageHouse`, `StillManagesHouse`, `ClearHouseAccess`, the house offer functions, `DropPetLoad` |
| `pkg/utils/gumps/include/gumps_ex.inc`, `old-gumps.inc` | Text width table built once per script |

---

## 4. Combat and Skill Checks

- `omegaattack.inc`: weapon data from `:*:itemdesc`, so weapons defined outside `:combat:` have their dice, swing and miss roll (M06). A weapon without a `MissSound` can miss (L02). An empty hit script means `:combat:mainhit`, and a built-in NPC weapon takes its dice from the template's `AttackDamage` (L03: town NPC templates have 5d100, gambler 2d100). Ammunition is found by the core (E01).
- `hitscriptinc.inc`: `IsPvPBlockedByArea` stops an owned NPC's hit on another player in a protected area (M07). Thief skill average only for thieves (E02).
- `dualplanaronhit.src` ("Wind's Breath" armor): damage is dealt on every hit. The running hold is `#Windsbreath` = clock + 10; `Windsbreath` only says who froze the NPC, and `modsetup.inc` thaws it on AI start (H46, L01).
- `manadrainonhit.src`, `staminadrainonhit.src`: nothing at 0 or less. `spellstrikescript.src`, `voidscript.src`: bonus added before `RecalcDmg`. Side effect: reactive armor returns a share of the full base damage from these weapons, as from all others (M02).
- `dualplanarscript.src`: attacker and target in the right order (M03). `trielementalonhit.src`: three elements at 33% each (L05).
- `thiefpoisonhit.src`: the wielder is passed as `credit`, not `caster`. As `caster` it would switch to the Thief damage table and double the duration (M08).
- `explosionlauncherscript.src`: explodes also when no potion can be made.
- `shilhook.src`, `skillpoints.inc`: a skill set to go down loses 0.1 per check and then rolls normally (M01). `setglobalmultipliers.src`, `setplayermultipliers.src`: closing the window saves nothing (M09).
- `skilladvancerequip.src`: `DoSkillAdvance` no longer returns early on `EquippedAlready`; it recomputes the total, so it can run twice (M149). `skilladvancerunequip.src`: `UndoProt` as on equip (M150), `UndoImmunity` compares a hireling with its cap of 85 (M153), Blackrock empties mana (L221).
- `itemdata.src` (tooltips): damage and DPS follow `CalcPhysicalDamage` and the core's swing time; hit effects shown for looted weapons (M128, M129). Display only.
- `hitscriptdesc.cfg`: Blinding multiplier 10 -> 3, Planar Fury and Elemental Fury 7 -> 2. `SetHitscript` used to read the armor list, which was normally not loaded, so weapons had x1. New drops only (M154).

| Magic level 11, average | Before | After |
|---|---|---|
| Blinding | 10% | 29% |
| Planar / Elemental Fury | 10% | 19% |
| Poisoned (level) | 4.0 | 2.2 |

- `paracontrol.src`, `energycontrol.src`, `poisoncontrol.src`: NPCs roll their resistance (M152, L217).
- `training/dummy.src`, `archery_butte.src`: skill and ammunition from the weapon's own itemdesc entry (M72).

---

## 5. Monster AI

- **Event mask (M116, M119).** `SYSEVENT_PEACE` in the mask switched the damage events off, so no monster ever got one in a fight. It is out of the mask in `fight.inc`, `chaosfight.inc`, `raiderfight.inc`; scripts send that event directly, so it still arrives.
- **What the damage event does now** (`spellcombatevent.inc`, `healercombatevent.inc`, `slimecombatevent.inc`, `doppelcombatevent.inc`, `dgangercombatevent.inc`): 1 in 6 chance to turn to the attacker (not staff, the dead, the hidden, or someone with resurrection protection), self-heal at most every 10 seconds, 500 ms pace whatever the number of attackers, only the newest hit is answered.
- **Fleeing.** Once per monster (`#HasFled`), never for a template with `LesserBoss`, `Boss`, `SuperBoss` or `Champion`. No heal on return.
- **Nesting.** `chaosfight.inc` picks a new opponent in the same loop; above call depth 60 the AI restarts itself.
- **Potion throwers (M118).** `explosioncombatevent.inc` started a script that does not exist. It now throws a real potion through `:alchemy:exploder`: over 2 tiles, line of sight, 50% at most every 5 seconds, 36-60 damage, halved against players. 27+ templates. The potion cannot be picked up, saved or left behind.
- **Archers (M121, L145, L152).** `archersetup.inc`: one melee weapon, the bow remembered in `StowedWeapons`. `loke.src`, `thor.src`: `HoldWeapon`.
- **Spawn range (M87).** `modsetup.inc` read the spawnpoint array as a struct, so `SetAnchor` never ran. Both forms are read; herd, entice and fright scripts switch it off while they run and hand back the template's script when none was stored.
- **Bosses.** `BaseIntmod` 3000 for Rikktor, Nyx and the four Soul Whisperers, because the core refuses more and gave nothing (L154); hit points and mana filled once per boot. `sum.src`: waves marked on the boss (`SumWave80`, `SumWave40`) and made next to it (H50). `soulwhisperer.src`: L141-L143. `spellsetup.inc`: ammunition given once (H48).
- **Shrine lords** (`air`, `earth`, `fire`, `water`, `holyshrine`, `stygianshrine`, `poison`, `shadow`): `GivePrize` puts what does not fit at the player's feet (M113).
- `instakillguard.src` (M122), `rockthrower.src` (L159), `immobile.src` (E11, L162), `menogguard.src` (L163), `chaosmultikillpcs.src` (M115), `barracoon.inc` (L150), `sleepmode.inc` (L157), `vortexloopkill.inc` (L155), `person.src`, `townperson.src`, `townsfolk.inc`, `speech.inc` (L89, L156, L164), `titlemaster1.src`, `skilltitles.inc` (L158, L229).
- `npccast.inc`, `npccastspells.inc`: necro protection scales, mass Holy Bolt hurts pets, Shifting Earth respects protection.

---

## 6. Spawnpoints and Champions

- `checkpoint.src`: item points stop after 3 tries (H47); NPC points try 50 tiles and switch off after 5 checks in a row without a spot (E05); Time Expire and Num Expire work, the time counting from when it is set in the window (L96); spawn hours past midnight (L97); custom NPCs keep their real objtype, older points corrected from `trueobjtype` (L98).
- `restartspawnpoint.inc` (L104), `gotospawnpoint.src` (L101), trigger tiles (L102), `taming.src` erases `SpawnPoint` and `Anchor` (L99).
- Champion `control.src`: minions found by `sAltarSerial` at any height (L93), announcements once each (L94). `rewards.inc`: piles of at most 60,000, and the body as the fallback (L95).

---

## 7. Spells, Scrolls and Books

- **Scrolls** (`scroll.src` and the four book scroll scripts): the scroll is used up only when `TryToCast` took its options. `can_cast` is asked first, so a scroll your class can't cast is kept (M11, L11).
- **`#Casting`** is cleared on every refusal: books, verses, `earthportal.src`, `spellbind.src`, `cast.src`, `reconnect.src` (H44, M22, M130).
- **Dispel, Mass Dispel** (M10): `MagicResistRoll` per creature, `DMGID_NO_RESIST`. Mass Dispel does not spare the caster's own or party summons; decided.
- **Revive** (H42, M31): bosses exempt; all other undead and players in Liche form take a circle 12 holy roll through `ApplyPlanarDamage`.
- **Liche** (L12, decision 2026-12-25): the class bonus on the duration counts, Dexterity has its own amount, and `chrdeath.src` calls `EndLicheForm`.
- **Healing in Liche form** (H43): not in or from a protected area.
- **Necro protection** (M19): `(100 - protection) / 100` in `kill.src`, `controlundead.src`, `spellbind.src`, `decayingray.src`, `animatedead.src` and the NPC Kill.
- **Lifetime of summons and fields** (M15, M16): NPC-only summons, gates, walls and fields get `saveonexit := 0`; summons that can carry items keep `SpellEndsAt`, and `tamed.src` ends them.
- **Invisibility** (M20, M36): `#InvisPid` says who hides a character, and only that script reveals.
- **Wraith Form** (M12): the form lasts as long as the drain, one at a time (`#WraithformPid`). `wraith_breath_delay.src` (M14) and `astralstorm.src` (L25) always let go; NPCs held through a restart are freed at AI start, players at login.
- **Poison** (L10): the limit was computed before `caster` was set, so it was 4 for everyone. Now up to 6 with magic efficiency, never below 4.
- **Books** (M29): only spells whose bit is set. **Runebook** (M23, L20): the gate branch does not write the old list back. `runeconversion.src` (L21): skips books that have `RuneDefs`, and reads the older `runedefs` format correctly.
- **Wands** (M33), **Polymorph / Shapeshift conflicts** (M13, M38), **Mark** (L08), **Magic Lock** (M18), **Summon Mammals** (M37), **Shifting Earth** (L24), **Holy Bolt** (L19), **Wrath of God** (L18), **Sacrifice** (L13), **Arch Cure** text (L16), `golem.src` statue not saved, `incognito.src` refuses from scrolls and wands too.

---

## 8. Songs and Verses

- `songofsalvation.src` (M30): `LesserBoss`, `Boss` and `SuperBoss` skipped; others lose half their current health through `ApplyTheDamage`, with credit and immunities.
- `versefunctions.inc`: `SmartSongBoost` includes the bard (M28), `HitWithBoulder` asks `SmartSongAoE` first and applies the element's own share (M25, M26).
- `Life_Balance.src` (M27), `Beastal_Bond.src` (viewer returns when the beast dies), `explode_corpse.src` (H45, L22), `songofsirens.src` (M32), `songofcloaking.src` (M36), `ai_spirit_flock.src` (L23), `frightai.src` (L17), `songofbeckon.src`, `songofearth.src`, `angelicfeast.src` (L26).
- `musicianship.src`: playing no longer changes `movable` and `newbie` (H31).

---

## 9. Protected Areas

One rule, `PvpOffAt(mob)`: true in a No-PK or a safe area, tested for both sides and for a pet's master. Used by the spell damage functions, `SmartAoE`, `SmartSongAoE`, weapon hits by owned NPCs, `cannon.src`, `catapult.src`, `vengeance.src`, the Holy Book attacks, `icestrike.src` and the target hook (M07, M34, M97, M126). A refused target is passed on empty, so the waiting script ends (L168). Pets: `RefuseAttackOrder` and `PlayerFightBlocked` in `tamed.src` (H41).

**Other players' pets** (2027-01-01): `IsPetPvPBlockedByArea( by_who, who )` in `damages.inc` is 1 when `who` is another player's pet, summon or hireling and the attacker or the pet is in a No-PK or safe area. Animals never run the area scripts, so they have no `NOPKAREA` or `InSafeArea`; `IsInProtectedArea( mob )` looks up their spot. An attacking pet counts as its owner. Not covered: wild creatures, blade spirits and vortexes (`vortexai`), one's own pets, staff as attackers. Asked in `ApplyElementalDamage`, `ApplyElementalDamageNoResist`, `ApplyPlanarDamage`, `CalcSpellDamage`, `IsSpellPvPBlockedByArea`, `SmartAoE`, `SmartAoEPartyAgnostic`, `NpcSmartAoE`, `SmartSongAoE`, `songoffright.src` and the goats of Spirit Flock (`Fight()` in `ai_spirit_flock.src`). Weapon hits on another player's pet are unchanged.

**Harmful songs** never went through `TryToCast()`, so the no-magic flag of Occlo did not stop them. `SongRefusedHere( player, npc_cast )` in `bard.inc` refuses Sirens, Earth, Air, Fire, Water and Fright in no-magic and in safe areas, before stamina is taken; `songscroll.src` asks it before the scroll is used up. `CanPlay()` in `versefunctions.inc` refuses the harmful verses in safe areas too, not only in no-magic ones. Of the areas with flags only Randorin is safe without being no-magic.

**Area lookup** (`areapolicy.inc`): the map is split into squares of 64 tiles. The first script that asks about a square stores the few areas that touch it in a memory-only property, `#AreaCell_<realm>_<x>_<y>`, and every other script reads that. Before, every running script kept its own copy of all 203 areas. An `.areas` Save and the rebuild at startup raise the mask version, which makes every square new. The functions other scripts call are unchanged. Numbers in section 20.

**Coveteous Entrance** lay in the sea: `1916 1923` is now `916 923` in `areas.cfg` and `regions.cfg`. The area has no flags, so only its name and its enter and leave texts move to the real entrance.

---

## 10. Pets, Mounts and Warriors for Hire

- `animaltrainer.src`: ticket first (H37), loaded animals refused (H38), pack animals without `noloot` (M51), ticket and fine back when the pet can't be made (L48), training in tenths (H18).
- `tamed.src`: `DropPetLoad` before every move-away-and-kill (H39, M120); `stopfight` and `comecalled` flags (M105-M107); Dexterity kept in fights (M108); one piece of food eaten (M104); a refused step waits up to a second (E10); expired summons end (M15).
- `tamed.src`, pets stuck at houses (2026-12-31):
  - `Follow()` refused every step while the pet stood on a house its master has no rights to and the master stood outside, also the step back out and the jump from more than 10 tiles. The core's `.multi` also covers the ground under the roof edge (east side) and beside the front steps, so running past a house was enough.
  - Now only the house of the followed one counts. In a house where the master is no owner, co-owner or friend, the pet follows only when all of them are inside and see each other.
  - A step near a house that brings the pet no closer, while the followed one stands still, counts five times toward `chaseloop`. A pet behind a wall or door jumps after 3 to 6 seconds instead of about 20.
  - Left as it was: while the master stands on that strip beside a stranger's house, the pet waits next to it.
  - "fetch" and "get" are switched off for tamed pets (they were also off from January to April 2026), so a pet can't carry things out of a house. Totems (`humuc.src`) and hired warriors keep theirs, with a check (below).
- `tamed.src`, pets and ships (2026-12-31): a ship is skipped in that check. Ships keep their owner as "owner" on the hold and tillerman, not as "ownerserial", so `IsCowner` called every ship a stranger's house, also the master's own, and a pet on shore never came aboard. A pet now also follows its master onto somebody else's ship. On the edge of a deck `GetStandingHeight` finds no place to stand, so `following.multi` counts too for the faster catch-up; without it boarding took about 22 seconds there.
- `humuc.src`, `warrior.src`, `Fetch()` (2026-12-31): a thing in a house or on a ship is only fetched while the master is in that same one, the rule `PickUpItem.src` has for players. A cancelled cursor ends the order.
- `hunger.src`, `dismount.inc`: a hungry mount throws its rider and stays theirs, as on live (decision 2026-12-25). The feeding time carries over a dismount only when it is longer than the fresh 40 minutes. Players, mounts and pets already ate from the pack before this patch: the core turns the hex numbers in `food.cfg` into decimal text itself.
- Donator stones, `mountstone.src`: the mark comes from the mount, not the rider (H40); a lost mount frees the stone (M57); `donatorbearstone.src` uses graphic `0x3ec5`.
- `humuc.src`: release refused while loaded, "vamp", "give" (M109-M111). `teleporter.src`: a tamed pet uses its master's rights (L37).
- `highpriest.src`, `wfhescrow.inc`, `wfhcommon.inc`, `wfhescrowsave.src`: payout stays paid in escrow (M112), more than one pack (L130), one living warrior (M103), own realm (L148). `warrior.src`: M102, L128, L129, L132, E09.

---

## 11. Omega Cache and Crafting

- **Payment** (H05-H08, M148): counting and paying are one step through `PayResource` / `ConsumeTwoResources`, taken from the store that was counted. Every craft script pays right after the skill check and stops when the payment fails. The product goes through `CreateInPackOrAtFeet` (L56).
- **Cache** (`omegacache.inc`; H10-H13): stock reserved by a craft is not available, withdrawals debit first, deposits reserve and destroy before crediting, access is asked again at every action. `IsStoreInReach` ends the use of a cache when the player leaves it (L35). A lost connection clears the "already open" mark.
- **Half cost hour** (M61, M68, L64): rounded up everywhere, menus included.
- `meltdown.src`, `unstitch.src` (H25, M58), `refiningitem.src` (M59, M60, L226), `scissors.src` (H24, L61), `inscription.src` (M65, M66), `carpentrydeed.src` (L62), `tinkering.src` (M63, L59), `makemap.src` (L57), `grinding.src` (L60), `cooking.src` (L63), `exploder.src` (M64), `bladed.src` (H07, L222).
- Hooks: `PickUpItem.src` (M125), `WearItem.src` and `equipitem_delay.src` (H22), `packethook.src` and `ForceMove.src` (H23).

---

## 12. Gathering, Farming and Potions

- `fish.cfg`: `SecondsPerRegrow` 20 in the wild (was 60), new `Towns` region at 60 made from the `Type City` areas. Renaming or removing a resource region later stops the server at startup until its entry is taken out of `data/resource.txt`.
- `seed.src`, `clean.src`, `seedling.src` read the package's own itemdesc (H51). `botanik.inc`: fruit is worked out from the time that passed (M74). `magicfish.src` (M70, M71), `fishingnet.src` (L67), `mining.src` (L81), `cleanbandages.src` (L80), `gethoney.src` (L65).
- `drinkpotion.inc`: the effect only comes when the potion could be taken (H17). `newpotions.src` (M93, M94, L109), `potionkeg.src` (M95, L110), `alchemyplus.src` (L111).
- `peacemaking.src` (M73), `stealing.src` (L74), `removetrap.src` (L66), `traps.src` (L77), `herd.src`, `herdedai.src` (L70), `taunt.src` (L71), `enticeai.src` (L69), `lockpicking.src` and `unlock.src` (L127: the wait is on the lock, for everyone), `tasteid.src` (L73), `camping.src` (L78), `treasuremap` (M69, M75, L79).

---

## 13. Houses and Boats

- **Transfer** (L31, M40): the new owner answers a window within 60 seconds. The offer is `#TransferOffer` on the house; any sign action withdraws it. Everything is asked again with the change. Friends and bans are cleared.
- **Rights** (H30): asked again right before every action from an open sign window.
- **Demolish** (H29, L41): deed first, `#Demolishing` blocks a second one. In the staff escrow demolish, a secure that can't be emptied goes into escrow whole; when that fails too it stays standing, immovable, without decay and closed to players, and staff are told.
- **`.redeed`** (H27, H28, L181), **secures** (M39), **vendors in houses** (M50, `vendordeed.src`), **tents** (L30), **static houses** (M41, L28, L29), **teleporters for `0xA3EE` and `0xA3F0`** (M43), **farmland and roads** (M44), **re-keying** (L27), **doors** (`set_flow.src`, `door.cfg`, L36), **friends and bans** (L32, L33), house limit asked again after the placement target.
- `boat.src`: items read after the last question (L39); hold cargo that can't be moved is handled at drydock. `pillar.src`: the boat itself is moved with `MoveObjectToLocation` (M98).

---

## 14. Vendors, Bank and Vanity Shop

- `playermerchant.src`: H02, H14, H21, M45, M47, M48, L44; typing windows through `asktext.src` (M56).
- `banker.src`: piles are moved (H15), orders of any size (M46), L46. `merchant.src`: gold at the feet (M49). `gambler.src`: L43.
- `vanityshop.src`: tokens first, with refunds (H16), list cached in `#VanityShopList` (E03). `customitemdye.src`: preview window (M54). `customitemname.src`, `runebookdye.src`: L51. `use_lootbag.src`: M52. `donatorrecall.src`: L53. `hairshop.src`: L180. `hairdye.src`: L121.

---

## 15. Guilds and Towns

- `guilds.src`: rank asked at opening and again before every action (H32); windows run from one queue, the "browsing" flag holds a pid (L177); real waiting times (M86); name and abbreviation apart (M133); gold last (M132, M131).
- `guilds.inc`: H33, M76-M79, L172, L179, L182.
- `antiloot.inc`: guild exemption reads `who.guild` and the corpse owner's guild (M101). This rule never worked before.
- Town stones: no reservation while a window is open, state read again inside `set_critical` (M82, L82); votes follow the candidate (M80); polls end (M83); the watcher reads the stones from the datafile once an hour (E04) and starts after a restart (L87). Town commands use `Type City` (M85, L232).
- `.globalnoloot`, `.chatglobaltimeout`: the property holds the end time (M135). Minutes typed are minutes now.

---

## 16. Color Wars, King of the Hill, PvP Stone, Bomberman

- `cwars.src`: 40 start tiles, one per player (L108). The "full" check counts who has joined (`KothPlayers()`), comes after the staff "Abort" window and is asked again after the fee question. The fee paid is kept in `cwpaid` and is what an abort gives back (H03). One winner per match (H04). Monsters are capped, frozen and hidden until the start, removed at the end (H36, M92). Clean-up waits 90 seconds at most (M90). Prizes by cheque through `PayByCheque` (M89). Fame and karma of 0 are restored too
- `cwprize.src`: cheques, bank box as the fallback, unpaid rest kept and logged (M89). `cleancw.src`, `start.src`: state left by a restart (L107).
- `pvp2vs2.src`: match type and bet fixed at the start, everybody's gold counted before any is taken, a leaver is out, time-out refunds (H01, H34, H35, L219). `start.src`, `logon.src`: arena and fighters freed after a restart (M151). A referee left hidden is found again.
- `yesnoMiniGump.src`: the time limit works (M124).
- `startBm.src`: L118.

---

## 17. Loot, Artifacts and Events

- `nlootgroup.cfg`: five misnamed references and two `Items` keys corrected, groups `Circle1Scrolls` to `Circle4Scrolls` added; `void` uses loot group 59 (M155).
- `starteqp.inc`: several picks from one group are different items (L228); level 11 tiers 20/40/40 as the comments say, was 20/10/70 (L230).
- Artifacts: the date is saved (`ArtifactExpireAt`), one sweep without double walks, checked at login and on use (L112). Older artifacts have no date and never expire. `artifactbox.src` (M96), `worldgem.src` (L113), `randomTome.src` (L133).
- `Christmasgifts.src` (M88), `giftopen.src` (L92), `lootgump.src` (L134), `trashControl.src` (L216), `lootlottery.inc`, `cfglotto.src` (L49, L50), `powerhour` (L135), `saferecall.src` (L114), `infernotrap.src` (L120), `warfork_usescript.src` (L116), `grarkshep.src` (L115), light timers (M100).

---

## 18. Accounts and Login

- **Startup block.** `onLogin.src` refuses players while the global `blockLogin` is set, 3 minutes after the start, so the equip templates can be validated. It returned 0 before, which let the login go on. Staff pass (`ACCT_IsStaff`). `scripts/blockLogin.src` is in `.gitignore`: it has to be on the server.
- **Wrong passwords** (L45): the lock is tested before the password, per account and IP. `FailureInterval` 180 seconds.
- **IP bans** (M53): refused in the login hook. A kick from `logon.ecl` holds up every login for about 150 seconds.
- `NameChecker.inc` (E17), `email.inc` (M55, M127), `acctWatcher.src` (L55), `report.inc` (L167), `playermanager.src` (L218, L221).

---

## 19. Windows, Player Commands and Staff Tools

- **OK is never button 1** in windows with fields: `setph`, `hairdye`, `phadmin`, `mobedit`, `newmobedit`, `cfglotto`, `setwfhdamage`, `privs`, `rperstone`, `testclassbooststone`, `notes`, `info`, `admin`.
- **Player commands:** `.skills`, `.showclasse`, `.disarm`, `.undressme`, `.hungry`, `.password`, `.clearmsglog`, `.trashlb`, `.recalltotem`, `.hairshop`, `.classinfo`, `.msg`, `.rc`.
- **Rank rules:** command levels are only given with `.makestaff`. `.setprop`, `.silence`, `.changename`, `.changesex`, `.setname`, `.resetpw`, `.mobedit` and `.newmobedit` refuse staff of the same or a higher level. Below level 4, `.info` moves and freezes NPCs only.
- **Behavior changes staff should know:** `.akill` spares players, pets, hirelings and vendors. `.wipebank` empties the target's bank, not yours. `.destroyradius` keeps spawnpoints. `.maxcaps` really raises the caps. `.goxyz` stays on your map. `.makegate` can link two maps. `.restartall` covers every map. `.resetpoll` refuses during an election. `.page` shows every page. `.reducephysical`, `.reducepoison`, `.makemoongates` and `.memdump` are gone.
- **Esc cancels** in `.info`, `.iteminfo`, `.setobjproperty` and `.setglobal`; it used to write 0 or ask forever.
- **Staff log:** positions every 30 seconds (was 2), entries older than 183 days removed at logon, no lost lines (E07, L137).
- **`.go`** works as on ZH3.0: a first window with the kinds of places (cities, farmlands, dungeons, places, graveyards, shrines, Green Acres) and the Jail, then a list by name with **Go** and **Send**. The windows for the unused maps are gone. You arrive at a real spot instead of the middle of the area: in front of the bank, just outside a dungeon, or where the way in puts you on a dungeon level.
  - The spots are in `pkg/opt/areas/golocs.cfg`, by area id. After a change run `pythonscripts/generate_golocs_by_id.py`; it writes `config/golocs_by_id.cfg`, which `.go` and `.restartspawnpointarea` read. The script now understands `id=` and `cat=` in `areas.cfg` and names areas without a spot.
  - The regenerated list also corrects the range of Wrong Level 3.
- **`.areas`:** the "Go to" page box works. Its text box id was above 65,535, which the client can't send back, so it always went to page 1.
- **Test stones:** players on the test shard, staff elsewhere (`testshard.inc`).
- `config/command_synopses.cfg` regenerated.

---

## 20. Performance

| Item | Change |
|---|---|
| E01, E02 | No backpack listing per shot, no class count per hit |
| E05 | Spawnpoints without a spot: 50 tries instead of 10,000 |
| E04, E17 | Elections and name checks no longer search the world or all accounts |
| E06, E16 | `alchemyplus.cfg` and `nlootgroup.cfg` stay cached; use `.unloadcfg` after an edit |
| E07, E08 | Staff positions and poison log write far less |
| E09, E10 | Hireling scans and refused pet steps no longer spin |
| E12, E13, E14, E15, E18 | Tooltips, gump text widths, `.trashlb`, the drop hook and `Random()` |
| `areapolicy.inc` | Area lookup by map square (section 9). Memory 7 minutes after a start with the live world: 7.6 GB instead of 12.0 GB. First question of a new script about 0.02 ms instead of 1.7 ms, later ones 0.007 ms instead of up to 0.24 ms. 27,500 spots on all maps compared with the old lookup, no difference (times measured with the trial version) |
| `herdedai.src`, `frightai.src` | A creature without a stored script restarted about 25,000 times a second. The 2026-11-25 save has one |

---

## 21. Left on Purpose

- `H09`, `H49` (Vortex Beast waves), `M04` (spell damage ignores Evaluate Intelligence and Magic Resistance), `M117`, `L38`, `L76`, `L103`.
- Mass Dispel removes own and party summons. Mages get magic efficiency from Intelligence only. Skill cap 150.
- `uosteamfix` and `onlineCount` are switched off (`Enabled 0`). The core answers `0xF0` itself.
- No `itemreturner`: escrow containers and static house signs share the property and destroy script it would act on.
- Fees and bets of a match cut off by a restart are not refunded by script.
- Fourteen `Junk` loot entries name items that do not exist.

---

## 22. Testing

On copies of the 2026-11-25 live save, with real level 6 characters, the new code next to the old.

- **World:** starts clean, logins open after exactly 3 minutes, 1,146 spawn places visited, 187 deaths, no script errors, full save 0.7 s, server load as before.
- **Combat:** weapon damage, PvP, armor, crits, spells and heals match the old code within spread. Deaths in a staff-buffed group of 9 in 90 seconds: Rikktor 64 (old 79), Nyx 51 (old 46), Barracoon 0 and 0. The Summoner dies in 8 to 13 seconds on both.
- **Crafting, cache, spells, books, pets, houses, hirelings, guilds, towns, elections, character deletion, no-loot over a restart:** passed.
- **Area lookup:** flags switched with `.areas` while other scripts read them (Britain, Occlo, Whole World), a save and restart with a changed flag, and 15 scripts reading while the mask cache was thrown away over and over: every answer right, changes work at once.
- **Pets at houses:** horse, pack horse and dragon at a small house, old script next to the new one. Old: stuck on every edge and in 5 of 5 laps around the house. New: never stuck; stays out of a stranger's house, goes in and out of its owner's and a friend's. Not tried: castles, keeps, tents.
- **Pets on ships:** old: the pet stayed on shore. New: aboard after about 5 seconds, ashore again after 5 to 8, on a small and a large ship, from the middle and the edge of the deck. Also with "guard me", on somebody else's ship, while sailing in all directions and turning, and when the ship leaves without it. "Stay" holds. Dry dock refuses while a pet is aboard ("The deck is not empty"), nothing is lost.
- **"Fetch" of a totem and a hired warrior:** refused from outside a house (both) and from shore (warrior). Works in the same house, on the same ship, on open ground, and from inside a house for a thing outside.
- **Songs and verses in protected areas:** all 16 songs and 10 verses in the open, in Occlo, in Randorin and in Empath Abbey, each with a stranger, the stranger's pet and mount, the bard's own pet and a monster in range. Old: pets and mounts lost 388 per song in Occlo, players nothing. New: refused in Occlo and Randorin; in Empath Abbey only the monster is hit; in the open everything as before. Also from outside into Occlo, across the edge of Empath Abbey both ways, from scrolls, with the pet's owner offline and in a party. 22 attack spells at a stranger's pet: no damage in Empath Abbey, as before in the open. Scourge Outlands only in part, its monsters joined in.
- **`.go`:** every list, Go, Send, Back and Jail; all 200 spots checked on the server for standing room and a way to walk off.
- **Found by playing and fixed:** about 45 more faults, among them ban kicks that would have held up all logins, right-click closes that counted as OK, King of the Hill places above 12, and a chest that a demolish could not empty.
- **Color Wars and King of the Hill:** every one of the 40 places used in turn, 11 players per match; every cage closed before the start and open afterwards; refusal when full; a player who dies, logs out, joins late or sees the match aborted gets gear and gold back; 2-team and 3-team matches from start to prize. Not played: 40 clients at once, Gank Ball, the cannons.
- **Not played:** the friends window of an ordinary house sign with a deleted character (the static house window has the same change and was played); Warrior Polymorph with a negative roll (L09, can't be reached).

---

## 23. File List

"Section" is where the file's change is described; files that only call a changed include or pass a realm are listed under the section of their package.

| File | Section | |
|---|---|---|
| `breaking-changes.txt` | 24 | Changed |
| `config/command_synopses.cfg` | 19, 24 | Changed |
| `config/golocs_by_id.cfg` | 19 | Changed |
| `config/nlootgroup.cfg` | 17 | Changed |
| `config/npcdesc.cfg` | 5 | Changed |
| `core-changes.txt` | 24 | Changed |
| `pkg/commands/commands/gm/clearparty.src` | 19 | Changed |
| `pkg/commands/commands/gm/mobedit.src` | 19 | Changed |
| `pkg/commands/commands/gm/reducephysical.src` | 2 | Deleted |
| `pkg/commands/commands/gm/reducepoison.src` | 2 | Deleted |
| `pkg/opt/admin/include/adminpanel.inc` | 19 | Changed |
| `pkg/opt/alchemyplus/alchemyplus.src` | 12 | Changed |
| `pkg/opt/alchemyplus/newpotions.src` | 12 | Changed |
| `pkg/opt/alchemyplus/potionkeg.src` | 12 | Changed |
| `pkg/opt/alryc/textcmd/player/classinfo.src` | 19 | Changed |
| `pkg/opt/alryc/textcmd/test/memdump.src` | 24 | Deleted |
| `pkg/opt/areas/areas.cfg` | 9 | Changed |
| `pkg/opt/areas/golocs.cfg` | 19 | New |
| `pkg/opt/areas/include/areapolicy.inc` | 9, 20 | Changed |
| `pkg/opt/areas/textcmd/admin/areas.src` | 19 | Changed |
| `pkg/opt/ArtifactSystem/artifact.inc` | 17 | Changed |
| `pkg/opt/ArtifactSystem/artifact_daily_sweeper.src` | 17 | Changed |
| `pkg/opt/ArtifactSystem/artifactbox.src` | 17 | Changed |
| `pkg/opt/ArtifactSystem/championrelic.src` | 17 | Changed |
| `pkg/opt/ArtifactSystem/eonprism.src` | 17 | Changed |
| `pkg/opt/ArtifactSystem/logon.src` | 17 | New |
| `pkg/opt/ArtifactSystem/worldgem.src` | 17 | Changed |
| `pkg/opt/bomberman/textcmd/coun/startBm.src` | 16 | Changed |
| `pkg/opt/bomberman/textcmd/test/startBm.src` | 16 | Changed |
| `pkg/opt/botanik/botanik.inc` | 12 | Changed |
| `pkg/opt/botanik/harvest.src` | 12 | Changed |
| `pkg/opt/champspawns/config/itemdesc.cfg` | 6 | Changed |
| `pkg/opt/champspawns/include/rewards.inc` | 6 | Changed |
| `pkg/opt/champspawns/scripts/control.src` | 6 | Changed |
| `pkg/opt/chests/lockpicking.src` | 12 | Changed |
| `pkg/opt/christmas/Christmasgifts.src` | 17 | Changed |
| `pkg/opt/christmas/giftopen.src` | 17 | Changed |
| `pkg/opt/colorwars/commands/gm/cleancw.src` | 16 | Changed |
| `pkg/opt/colorwars/cwars.src` | 16 | Changed |
| `pkg/opt/colorwars/cwprize.src` | 16 | Changed |
| `pkg/opt/crafterboost/make_crafter_boosts.src` | 11 | Changed |
| `pkg/opt/crafterboost/refiningitem.src` | 11 | Changed |
| `pkg/opt/Donator/donatorbearstone.src` | 10 | Changed |
| `pkg/opt/Donator/donatorhorsestone.src` | 10 | Changed |
| `pkg/opt/Donator/donatorllamastone.src` | 10 | Changed |
| `pkg/opt/Donator/donatorostardstone.src` | 10 | Changed |
| `pkg/opt/Donator/donatorrecall.src` | 14 | Changed |
| `pkg/opt/earth/antidote.src` | 7 | Changed |
| `pkg/opt/earth/bookofearth.src` | 7 | Changed |
| `pkg/opt/earth/druidscroll.src` | 7 | Changed |
| `pkg/opt/earth/earthportal.src` | 7 | Changed |
| `pkg/opt/earth/icestrike.src` | 7 | Changed |
| `pkg/opt/earth/naturestouch.src` | 7 | Changed |
| `pkg/opt/earth/shapeshift.src` | 7 | Changed |
| `pkg/opt/earth/shiftingearth.src` | 7 | Changed |
| `pkg/opt/earth/summonmammals.src` | 7 | Changed |
| `pkg/opt/Events/textcmd/seer/createEventBag.src` | 17 | Changed |
| `pkg/opt/farming/clean.src` | 12 | Changed |
| `pkg/opt/farming/gethoney.src` | 12 | Changed |
| `pkg/opt/farming/plants.cfg` | 12 | Changed |
| `pkg/opt/farming/seed.src` | 12 | Changed |
| `pkg/opt/farming/seedling.src` | 12 | Changed |
| `pkg/opt/GMItems/grarkshep.src` | 17 | Changed |
| `pkg/opt/GMItems/warfork_usescript.src` | 17 | Changed |
| `pkg/opt/guilds/commands/test/changeguildownership.src` | 15 | Changed |
| `pkg/opt/guilds/guild_uniform.src` | 15 | Changed |
| `pkg/opt/guilds/include/guilds.inc` | 15 | Changed |
| `pkg/opt/guilds/ondelete.src` | 15 | Changed |
| `pkg/opt/holybook/angelicfeast.src` | 7 | Changed |
| `pkg/opt/holybook/angelicgate.src` | 7 | Changed |
| `pkg/opt/holybook/apocalypse.src` | 7 | Changed |
| `pkg/opt/holybook/astralstorm.src` | 7 | Changed |
| `pkg/opt/holybook/divinefury.src` | 7 | Changed |
| `pkg/opt/holybook/holybolt.src` | 7 | Changed |
| `pkg/opt/holybook/holybook.src` | 7 | Changed |
| `pkg/opt/holybook/holyscroll.src` | 7 | Changed |
| `pkg/opt/holybook/revive.src` | 7 | Changed |
| `pkg/opt/holybook/wrathofgod.src` | 7 | Changed |
| `pkg/opt/ipban/textcmd/admin/ipban.src` | 18 | Changed |
| `pkg/opt/karmafame/textcmd/admin/setkf.src` | 7 | Changed |
| `pkg/opt/lighting/duration.src` | 17 | Changed |
| `pkg/opt/loot/antiloot.inc` | 15 | Changed |
| `pkg/opt/loot/lootgump.src` | 17 | Changed |
| `pkg/opt/lootlottery/commands/GM/cfglotto.src` | 17 | Changed |
| `pkg/opt/lootlottery/include/lootlottery.inc` | 17 | Changed |
| `pkg/opt/lootlottery/use_lootbag.src` | 14 | Changed |
| `pkg/opt/MagicWands/golem.src` | 7 | Changed |
| `pkg/opt/MagicWands/magicwands.src` | 7 | Changed |
| `pkg/opt/msg/commands/player/msg.src` | 19 | Changed |
| `pkg/opt/msg/include/message.inc` | 19 | Changed |
| `pkg/opt/necro/animatedead.src` | 7 | Changed |
| `pkg/opt/necro/codexdamnorum.src` | 7 | Changed |
| `pkg/opt/necro/controlundead.src` | 7 | Changed |
| `pkg/opt/necro/decayingray.src` | 7 | Changed |
| `pkg/opt/necro/kill.src` | 7 | Changed |
| `pkg/opt/necro/liche.src` | 7 | Changed |
| `pkg/opt/necro/necroscroll.src` | 7 | Changed |
| `pkg/opt/necro/sacrifice.src` | 7 | Changed |
| `pkg/opt/necro/sorcerersbane.src` | 7 | Changed |
| `pkg/opt/necro/spellbind.src` | 7 | Changed |
| `pkg/opt/necro/wraith_breath_delay.src` | 7 | Changed |
| `pkg/opt/necro/wraithform.src` | 7 | Changed |
| `pkg/opt/omegacache/omegacache.inc` | 11 | Changed |
| `pkg/opt/omegacache/placecache.src` | 11 | Changed |
| `pkg/opt/pillar/pillar.src` | 13 | Changed |
| `pkg/opt/powerhour/include/powerhour.inc` | 17 | Changed |
| `pkg/opt/powerhour/powerhour.src` | 17 | Changed |
| `pkg/opt/powerhour/textcmd/admin/phadmin.src` | 17 | Changed |
| `pkg/opt/powerhour/textcmd/player/setph.src` | 17 | Changed |
| `pkg/opt/powerscrolls/randomTome.src` | 7 | Changed |
| `pkg/opt/roleplaying/rper.inc` | 19 | Changed |
| `pkg/opt/roleplaying/rperstone.src` | 19 | Changed |
| `pkg/opt/roleplaying/textcmd/admin/fixstartgear.src` | 19 | Changed |
| `pkg/opt/roleplaying/textcmd/coun/macrotest.src` | 19 | Changed |
| `pkg/opt/roleplaying/textcmd/player/rc.src` | 19 | Changed |
| `pkg/opt/roleplaying/textcmd/seer/makerpergate.src` | 19 | Changed |
| `pkg/opt/roleplaying/walk_on_rpergate.src` | 19 | Changed |
| `pkg/opt/shilhook/omegaattack.inc` | 4 | Changed |
| `pkg/opt/shilhook/shilhook.src` | 4 | Changed |
| `pkg/opt/shilhook/textcmd/admin/setglobalmultipliers.src` | 4 | Changed |
| `pkg/opt/shilhook/textcmd/admin/setplayermultipliers.src` | 4 | Changed |
| `pkg/opt/shilitems/itemdestroyer.src` | 2 | New |
| `pkg/opt/shilitems/saferecall.src` | 17 | Changed |
| `pkg/opt/shilitems/vengeance.src` | 9 | Changed |
| `pkg/opt/shrink/textcmd/test/shrink.src` | 10 | Changed |
| `pkg/opt/songbook/frightai.src` | 8 | Changed |
| `pkg/opt/songbook/songbook.src` | 8 | Changed |
| `pkg/opt/songbook/songofbeckon.src` | 8 | Changed |
| `pkg/opt/songbook/songofcloaking.src` | 8 | Changed |
| `pkg/opt/songbook/songofdismissal.src` | 8 | Changed |
| `pkg/opt/songbook/songofearth.src` | 8 | Changed |
| `pkg/opt/songbook/songofsalvation.src` | 8 | Changed |
| `pkg/opt/songbook/songofsirens.src` | 8 | Changed |
| `pkg/opt/songbook/songscroll.src` | 8 | Changed |
| `pkg/opt/spawnpoint/checkpoint.src` | 6 | Changed |
| `pkg/opt/spawnpoint/include/customnpc.inc` | 6 | Changed |
| `pkg/opt/spawnpoint/include/restartspawnpoint.inc` | 6 | Changed |
| `pkg/opt/spawnpoint/spawnpoint.src` | 6 | Changed |
| `pkg/opt/spawnpoint/spawntriggerwalkon.src` | 6 | Changed |
| `pkg/opt/spawnpoint/textcmd/admin/createspawntrigger.src` | 6 | Changed |
| `pkg/opt/spawnpoint/textcmd/admin/forcespawnarea.src` | 6 | Changed |
| `pkg/opt/spawnpoint/textcmd/admin/gotospawnpoint.src` | 6 | Changed |
| `pkg/opt/spawnpoint/textcmd/gm/newmobedit.src` | 6 | Changed |
| `pkg/opt/Staff/include/staff.inc` | 19 | Changed |
| `pkg/opt/Staff/logoff.src` | 19 | Changed |
| `pkg/opt/Staff/logon.src` | 19 | Changed |
| `pkg/opt/Staff/RecordXYZ.src` | 19 | Changed |
| `pkg/opt/statichousing/ssign.src` | 13 | Changed |
| `pkg/opt/statichousing/textcmd/test/addhouse.src` | 13 | Changed |
| `pkg/opt/statichousing/walkonhousedoortile.src` | 13 | Changed |
| `pkg/opt/summoning/npcsummoning.src` | 7 | Changed |
| `pkg/opt/summoning/processpoisonmod.src` | 7 | Changed |
| `pkg/opt/summoning/processtempmod.src` | 7 | Changed |
| `pkg/opt/summoning/summoning.src` | 7 | Changed |
| `pkg/opt/townstones/citizens.inc` | 15 | Changed |
| `pkg/opt/townstones/electionwatch.src` | 15 | Changed |
| `pkg/opt/townstones/ondelete.src` | 15 | New |
| `pkg/opt/townstones/start.src` | 15 | Changed |
| `pkg/opt/townstones/textcmd/admin/cleartownmembers.src` | 15 | Changed |
| `pkg/opt/townstones/textcmd/admin/createtownstone.src` | 15 | Changed |
| `pkg/opt/townstones/textcmd/admin/fixstone.src` | 15 | Changed |
| `pkg/opt/townstones/textcmd/admin/removetownmember.src` | 15 | Changed |
| `pkg/opt/townstones/textcmd/admin/resetpoll.src` | 15 | Changed |
| `pkg/opt/townstones/textcmd/admin/townbankstatus.src` | 15 | Changed |
| `pkg/opt/townstones/textcmd/player/playerruntowns.src` | 15 | Changed |
| `pkg/opt/townstones/tstone.inc` | 15 | Changed |
| `pkg/opt/townstones/tstone.src` | 15 | Changed |
| `pkg/opt/vanityshop/customitemdye.src` | 14 | Changed |
| `pkg/opt/vanityshop/customitemname.src` | 14 | Changed |
| `pkg/opt/vanityshop/mountstone.src` | 10 | Changed |
| `pkg/opt/vanityshop/runebookdye.src` | 14 | Changed |
| `pkg/opt/vanityshop/vanityshop.src` | 14 | Changed |
| `pkg/opt/versebook/ai_spirit_flock.src` | 8 | Changed |
| `pkg/opt/versebook/Bardic_Boulders.src` | 8 | Changed |
| `pkg/opt/versebook/Beastal_Bond.src` | 8 | Changed |
| `pkg/opt/versebook/Corpse_Distention.src` | 8 | Changed |
| `pkg/opt/versebook/explode_corpse.src` | 8 | Changed |
| `pkg/opt/versebook/include/versefunctions.inc` | 8 | Changed |
| `pkg/opt/versebook/Lesser_Healing.src` | 8 | Changed |
| `pkg/opt/versebook/Life_Balance.src` | 8 | Changed |
| `pkg/opt/versebook/Not_Implemented.src` | 8 | Changed |
| `pkg/opt/versebook/Shadows.src` | 8 | Changed |
| `pkg/opt/versebook/Sonic_Disturbance.src` | 8 | Changed |
| `pkg/opt/versebook/Spirit_Flock.src` | 8 | Changed |
| `pkg/opt/versebook/versebook.src` | 8 | Changed |
| `pkg/opt/warriorforhire/include/wfhcommon.inc` | 10 | Changed |
| `pkg/opt/warriorforhire/include/wfhescrow.inc` | 10 | Changed |
| `pkg/opt/warriorforhire/resetwfhdeaths.src` | 10 | Changed |
| `pkg/opt/warriorforhire/textcmd/test/setwfhdamage.src` | 10 | Changed |
| `pkg/opt/warriorforhire/warrior.src` | 10 | Changed |
| `pkg/opt/warriorforhire/warriorforhire.src` | 10 | Changed |
| `pkg/opt/warriorforhire/wfhescrowsave.src` | 10 | Changed |
| `pkg/opt/zuluitems/cannon.src` | 9 | Changed |
| `pkg/opt/zuluitems/catapult.src` | 9 | Changed |
| `pkg/opt/zuluitems/dragoneggs.src` | 10 | Changed |
| `pkg/opt/zuluitems/hairdye.src` | 14 | Changed |
| `pkg/opt/zuluitems/infernotrap.src` | 17 | Changed |
| `pkg/opt/zuluitems/ostardeggs.src` | 10 | Changed |
| `pkg/opt/zuluitems/TestBoostStone.src` | 19 | Changed |
| `pkg/opt/zuluitems/testclassbooststone.src` | 19 | Changed |
| `pkg/opt/zuluitems/walkon_racegate.src` | 19 | Changed |
| `pkg/packethooks/doubleclick/DoubleClick.src` | 19 | Changed |
| `pkg/packethooks/megacliloc/commands/player/updatetp.src` | 19 | Changed |
| `pkg/packethooks/megacliloc/itemdata.src` | 4 | Changed |
| `pkg/packethooks/megacliloc/mobiledata.src` | 19 | Changed |
| `pkg/packethooks/packethook/ForceMove.src` | 11 | Changed |
| `pkg/packethooks/packethook/packethook.src` | 11 | Changed |
| `pkg/packethooks/pickupitem/PickUpItem.src` | 11 | Changed |
| `pkg/packethooks/speech/receivespeechhook.src` | 19 | Changed |
| `pkg/packethooks/uosteamfix/pkg.cfg` | 21 | Changed |
| `pkg/packethooks/wearitem/equipitem_delay.src` | 11 | Changed |
| `pkg/packethooks/wearitem/WearItem.src` | 11 | Changed |
| `pkg/std/alchemy/alchemy.src` | 12 | Changed |
| `pkg/std/alchemy/blackpotion.src` | 12 | Changed |
| `pkg/std/alchemy/bluepotion.src` | 12 | Changed |
| `pkg/std/alchemy/exploder.src` | 11 | Changed |
| `pkg/std/alchemy/greenpotion.src` | 12 | Changed |
| `pkg/std/alchemy/orangepotion.src` | 12 | Changed |
| `pkg/std/alchemy/redpotion.src` | 12 | Changed |
| `pkg/std/alchemy/whitepotion.src` | 12 | Changed |
| `pkg/std/alchemy/yellowpotion.src` | 12 | Changed |
| `pkg/std/blacksmithy/blacksmithy.src` | 11 | Changed |
| `pkg/std/blacksmithy/make_blacksmith_items.src` | 11 | Changed |
| `pkg/std/blacksmithy/meltdown.src` | 11 | Changed |
| `pkg/std/boat/boat.src` | 13 | Changed |
| `pkg/std/boat/plank.src` | 13 | Changed |
| `pkg/std/boat/plankcontrol.src` | 13 | Changed |
| `pkg/std/camping/camping.src` | 12 | Changed |
| `pkg/std/carpentry/carpentry.src` | 11 | Changed |
| `pkg/std/carpentry/carpentrydeed.src` | 11 | Changed |
| `pkg/std/cartography/cartography.src` | 11 | Changed |
| `pkg/std/cartography/makemap.src` | 11 | Changed |
| `pkg/std/cooking/cooking.src` | 11 | Changed |
| `pkg/std/cooking/grinding.src` | 11 | Changed |
| `pkg/std/cooking/hunger.src` | 10 | Changed |
| `pkg/std/doors/door.cfg` | 13 | Changed |
| `pkg/std/doors/set_flow.src` | 13 | Changed |
| `pkg/std/dundee/globeofsosaria.src` | 12 | Changed |
| `pkg/std/fishing/fishingnet.src` | 12 | Changed |
| `pkg/std/fishing/magicfish.src` | 12 | Changed |
| `pkg/std/healing/cleanbandages.src` | 12 | Changed |
| `pkg/std/help/help.src` | 16 | Changed |
| `pkg/std/herding/herd.src` | 12 | Changed |
| `pkg/std/herding/herdedai.src` | 12 | Changed |
| `pkg/std/hiding/hiding.src` | 12 | Changed |
| `pkg/std/housing/changeowner.src` | 13 | Changed |
| `pkg/std/housing/housedeed.src` | 13 | Changed |
| `pkg/std/housing/houseescrow.inc` | 13 | Changed |
| `pkg/std/housing/itemdesc.cfg` | 13 | Changed |
| `pkg/std/housing/sign.src` | 13 | Changed |
| `pkg/std/housing/signcontrol.src` | 13 | Changed |
| `pkg/std/housing/teleporter.src` | 10 | Changed |
| `pkg/std/housing/utility.inc` | 13 | Changed |
| `pkg/std/inscription/inscription.src` | 11 | Changed |
| `pkg/std/mining/mining.src` | 12 | Changed |
| `pkg/std/musicianship/musicianship.src` | 8 | Changed |
| `pkg/std/peacemaking/peacemaking.src` | 12 | Changed |
| `pkg/std/removetrap/removetrap.src` | 12 | Changed |
| `pkg/std/runebook/customspells.inc` | 7 | Changed |
| `pkg/std/runebook/runebook.src` | 7 | Changed |
| `pkg/std/runebook/runeconversion.src` | 7 | Changed |
| `pkg/std/snooping/stealing.src` | 12 | Changed |
| `pkg/std/spells/archcure.src` | 7 | Changed |
| `pkg/std/spells/blade_spirit.src` | 7 | Changed |
| `pkg/std/spells/clumsy.src` | 7 | Changed |
| `pkg/std/spells/cure.src` | 7 | Changed |
| `pkg/std/spells/curse.src` | 7 | Changed |
| `pkg/std/spells/dispel.src` | 7 | Changed |
| `pkg/std/spells/energy_field.src` | 7 | Changed |
| `pkg/std/spells/feeblemind.src` | 7 | Changed |
| `pkg/std/spells/gate.src` | 7 | Changed |
| `pkg/std/spells/gheal.src` | 7 | Changed |
| `pkg/std/spells/heal.src` | 7 | Changed |
| `pkg/std/spells/incognito.src` | 7 | Changed |
| `pkg/std/spells/invisibility.src` | 7 | Changed |
| `pkg/std/spells/magiclock.src` | 7 | Changed |
| `pkg/std/spells/mark.src` | 7 | Changed |
| `pkg/std/spells/masscurse.src` | 7 | Changed |
| `pkg/std/spells/massdispel.src` | 7 | Changed |
| `pkg/std/spells/poison.src` | 7 | Changed |
| `pkg/std/spells/polymorph.src` | 7 | Changed |
| `pkg/std/spells/resurrect.src` | 7 | Changed |
| `pkg/std/spells/scroll.src` | 7 | Changed |
| `pkg/std/spells/SpellBook_Can_Insert.src` | 7 | Changed |
| `pkg/std/spells/summon_air.src` | 7 | Changed |
| `pkg/std/spells/summon_creature.src` | 7 | Changed |
| `pkg/std/spells/summon_daemon.src` | 7 | Changed |
| `pkg/std/spells/summon_earth.src` | 7 | Changed |
| `pkg/std/spells/summon_fire.src` | 7 | Changed |
| `pkg/std/spells/summon_water.src` | 7 | Changed |
| `pkg/std/spells/unlock.src` | 7 | Changed |
| `pkg/std/spells/vortex.src` | 7 | Changed |
| `pkg/std/spells/weaken.src` | 7 | Changed |
| `pkg/std/stealing/stealing.src` | 12 | Changed |
| `pkg/std/tailoring/make_cloth_items.src` | 11 | Changed |
| `pkg/std/tailoring/scissors.src` | 11 | Changed |
| `pkg/std/tailoring/unstitch.src` | 11 | Changed |
| `pkg/std/taming/taming.src` | 6 | Changed |
| `pkg/std/tasteid/tasteid.src` | 12 | Changed |
| `pkg/std/taunt/enticeai.src` | 12 | Changed |
| `pkg/std/taunt/taunt.src` | 12 | Changed |
| `pkg/std/tinkering/tinkering.src` | 11 | Changed |
| `pkg/std/training/archery_butte.src` | 4 | Changed |
| `pkg/std/training/dummy.src` | 4 | Changed |
| `pkg/std/traps/traps.src` | 12 | Changed |
| `pkg/std/treasuremap/decodemap.src` | 12 | Changed |
| `pkg/std/treasuremap/digtreasure.src` | 12 | Changed |
| `pkg/std/veterinary/vet.src` | 10 | Changed |
| `pkg/systems/accounts/acctWatcher/acctWatcher.src` | 18 | Changed |
| `pkg/systems/accounts/config/settings.cfg` | 18 | Changed |
| `pkg/systems/accounts/hook/onLogin.src` | 18 | Changed |
| `pkg/systems/accounts/include/accounts.inc` | 18 | Changed |
| `pkg/systems/combat/avengingonhit.src` | 24 | Changed |
| `pkg/systems/combat/blindingscript.src` | 4 | Changed |
| `pkg/systems/combat/config/hitscriptdesc.cfg` | 4 | Changed |
| `pkg/systems/combat/config/itemdesc.cfg` | 4 | Changed |
| `pkg/systems/combat/dualplanaronhit.src` | 4 | Changed |
| `pkg/systems/combat/dualplanarscript.src` | 4 | Changed |
| `pkg/systems/combat/explosionlauncherscript.src` | 4 | Changed |
| `pkg/systems/combat/herd.src` | 2 | Deleted |
| `pkg/systems/combat/include/hitscriptinc.inc` | 4 | Changed |
| `pkg/systems/combat/manadrainonhit.src` | 4 | Changed |
| `pkg/systems/combat/spellstrikescript.src` | 4 | Changed |
| `pkg/systems/combat/staminadrainonhit.src` | 4 | Changed |
| `pkg/systems/combat/thiefpoisonhit.src` | 4 | Changed |
| `pkg/systems/combat/trielementalonhit.src` | 4 | Changed |
| `pkg/systems/combat/voidscript.src` | 4 | Changed |
| `pkg/systems/email/include/email.inc` | 18 | Changed |
| `pkg/systems/onlineCount/commands/dev/restartCheatCount.src` | 21 | Changed |
| `pkg/systems/onlineCount/pkg.cfg` | 21 | Changed |
| `pkg/systems/playervendor/playermerchant.src` | 14 | Changed |
| `pkg/systems/playervendor/vendordeed.src` | 13 | Changed |
| `pkg/utils/gumps/include/gumps_ex.inc` | 3 | Changed |
| `pkg/utils/gumps/include/old-gumps.inc` | 3 | Changed |
| `pkg/utils/gumps/include/playerselectiongump.inc` | 18 | Changed |
| `pkg/utils/gumps/scripts/yesno/yesnoMiniGump.src` | 16 | Changed |
| `pkg/utils/security/include/report.inc` | 18 | Changed |
| `pol.cfg.example` | 24 | Changed |
| `pol.exe` | 24 | Changed |
| `poltool.exe` | 24 | Changed |
| `pythonscripts/generate_golocs_by_id.py` | 19 | Changed |
| `regions/fish.cfg` | 12 | Changed |
| `regions/regions.cfg` | 9, 15 | Changed |
| `scripts/ai/air.src` | 5 | Changed |
| `scripts/ai/animaltrainer.src` | 10 | Changed |
| `scripts/ai/archerkillpcs.src` | 5 | Changed |
| `scripts/ai/banker.src` | 14 | Changed |
| `scripts/ai/chaosexplosionkillpcs.src` | 5 | Changed |
| `scripts/ai/chaosmultikillpcs.src` | 5 | Changed |
| `scripts/ai/combat/chaosfight.inc` | 5 | Changed |
| `scripts/ai/combat/dgangercombatevent.inc` | 5 | Changed |
| `scripts/ai/combat/doppelcombatevent.inc` | 5 | Changed |
| `scripts/ai/combat/explosioncombatevent.inc` | 5 | Changed |
| `scripts/ai/combat/fight.inc` | 5 | Changed |
| `scripts/ai/combat/healercombatevent.inc` | 5 | Changed |
| `scripts/ai/combat/raiderfight.inc` | 5 | Changed |
| `scripts/ai/combat/slimecombatevent.inc` | 5 | Changed |
| `scripts/ai/combat/spellcombatevent.inc` | 5 | Changed |
| `scripts/ai/daves_healer.src` | 5 | Changed |
| `scripts/ai/doppel.src` | 5 | Changed |
| `scripts/ai/earth.src` | 5 | Changed |
| `scripts/ai/explosionkillpcs.src` | 5 | Changed |
| `scripts/ai/fire.src` | 5 | Changed |
| `scripts/ai/gambler.src` | 14 | Changed |
| `scripts/ai/highpriest.src` | 10 | Changed |
| `scripts/ai/holyshrine.src` | 5 | Changed |
| `scripts/ai/humuc.src` | 10 | Changed |
| `scripts/ai/immobile.src` | 5 | Changed |
| `scripts/ai/instakillguard.src` | 5 | Changed |
| `scripts/ai/loke.src` | 5 | Changed |
| `scripts/ai/main/barracoon.inc` | 5 | Changed |
| `scripts/ai/main/chaoskillpcsloop.inc` | 5 | Changed |
| `scripts/ai/main/dumbkillpcsloop.inc` | 5 | Changed |
| `scripts/ai/main/killpcsloop.inc` | 5 | Changed |
| `scripts/ai/main/mainloopkillany.inc` | 5 | Changed |
| `scripts/ai/main/sleepmode.inc` | 5 | Changed |
| `scripts/ai/main/vortexloopkill.inc` | 5 | Changed |
| `scripts/ai/menogguard.src` | 5 | Changed |
| `scripts/ai/merchant.src` | 14 | Changed |
| `scripts/ai/minstrel.src` | 5 | Changed |
| `scripts/ai/person.src` | 5 | Changed |
| `scripts/ai/poison.src` | 5 | Changed |
| `scripts/ai/rockthrower.src` | 5 | Changed |
| `scripts/ai/setup/animalsetup.inc` | 5 | Changed |
| `scripts/ai/setup/archersetup.inc` | 5 | Changed |
| `scripts/ai/setup/killpcssetup.inc` | 5 | Changed |
| `scripts/ai/setup/modsetup.inc` | 5 | Changed |
| `scripts/ai/setup/setup.inc` | 5 | Changed |
| `scripts/ai/setup/sheepsetup.inc` | 5 | Changed |
| `scripts/ai/setup/spellsetup.inc` | 5 | Changed |
| `scripts/ai/shadow.src` | 5 | Changed |
| `scripts/ai/soulwhisperer.src` | 5 | Changed |
| `scripts/ai/stygianshrine.src` | 5 | Changed |
| `scripts/ai/sum.src` | 5 | Changed |
| `scripts/ai/tamed.src` | 10 | Changed |
| `scripts/ai/thor.src` | 5 | Changed |
| `scripts/ai/titlemaster1.src` | 5 | Changed |
| `scripts/ai/townperson.src` | 5 | Changed |
| `scripts/ai/water.src` | 5 | Changed |
| `scripts/control/can_remove_container.src` | 15 | Changed |
| `scripts/control/energycontrol.src` | 7 | Changed |
| `scripts/control/paracontrol.src` | 7 | Changed |
| `scripts/control/skilladvancerequip.src` | 4, 24 | Changed |
| `scripts/control/skilladvancerunequip.src` | 4 | Changed |
| `scripts/control/trashControl.src` | 17 | Changed |
| `scripts/ecompile.cfg.example` | 24 | Changed |
| `scripts/ecompile.exe` | 24 | Changed |
| `scripts/include/areas.inc` | 3 | Changed |
| `scripts/include/canstack.inc` | 11 | Changed |
| `scripts/include/change.inc` | 17 | Changed |
| `scripts/include/damages.inc` | 3 | Changed |
| `scripts/include/dismount.inc` | 10 | Changed |
| `scripts/include/dotempmods.inc` | 3 | Changed |
| `scripts/include/drinkpotion.inc` | 12 | Changed |
| `scripts/include/fields.inc` | 7 | Changed |
| `scripts/include/ipban.inc` | 2 | New |
| `scripts/include/itemutil.inc` | 3 | Changed |
| `scripts/include/NameChecker.inc` | 3 | Changed |
| `scripts/include/namingbyenchant.inc` | 4 | Changed |
| `scripts/include/npcbackpacks.inc` | 10 | Changed |
| `scripts/include/npcboosts.inc` | 3 | Changed |
| `scripts/include/npccast.inc` | 7 | Changed |
| `scripts/include/npccastspells.inc` | 7 | Changed |
| `scripts/include/random.inc` | 3 | Changed |
| `scripts/include/resourcemanager.inc` | 3 | Changed |
| `scripts/include/skillpoints.inc` | 4 | Changed |
| `scripts/include/skilltitles.inc` | 5 | Changed |
| `scripts/include/speech.inc` | 5 | Changed |
| `scripts/include/spelldata.inc` | 3 | Changed |
| `scripts/include/starteqp.inc` | 3 | Changed |
| `scripts/include/teleporters.inc` | 5 | Changed |
| `scripts/include/testshard.inc` | 2 | New |
| `scripts/include/townsfolk.inc` | 5 | Changed |
| `scripts/items/bladed.src` | 11 | Changed |
| `scripts/items/fletch.src` | 11 | Changed |
| `scripts/items/moongate.src` | 7 | Changed |
| `scripts/items/pvp.src` | 16 | Changed |
| `scripts/items/pvp2vs2.src` | 16 | Changed |
| `scripts/misc/asktext.src` | 2 | New |
| `scripts/misc/chrdeath.src` | 5 | Changed |
| `scripts/misc/death.src` | 5 | Changed |
| `scripts/misc/logoff.src` | 24 | Changed |
| `scripts/misc/logon.src` | 18 | Changed |
| `scripts/misc/reconnect.src` | 18 | Changed |
| `scripts/modules/basic.em` | 24 | Changed |
| `scripts/modules/cliloc.em` | 24 | Changed |
| `scripts/modules/npc.em` | 24 | Changed |
| `scripts/modules/os.em` | 24 | Changed |
| `scripts/modules/party.em` | 24 | Changed |
| `scripts/modules/polsys.em` | 24 | Changed |
| `scripts/modules/unicode.em` | 24 | Changed |
| `scripts/modules/uo.em` | 24 | Changed |
| `scripts/modules/util.em` | 24 | Changed |
| `scripts/modules/vitals.em` | 24 | Changed |
| `scripts/playermanager.src` | 18 | Changed |
| `scripts/runecl.exe` | 24 | Changed |
| `scripts/start.src` | 16 | Changed |
| `scripts/textcmd/admin/admin.src` | 19 | Changed |
| `scripts/textcmd/admin/akill.src` | 19 | Changed |
| `scripts/textcmd/admin/class.src` | 19 | Changed |
| `scripts/textcmd/admin/createspawnpoint.src` | 19 | Changed |
| `scripts/textcmd/admin/deathgate.src` | 19 | Changed |
| `scripts/textcmd/admin/destroyradius.src` | 19 | Changed |
| `scripts/textcmd/admin/dress.src` | 19 | Changed |
| `scripts/textcmd/admin/equip.src` | 19 | Changed |
| `scripts/textcmd/admin/gcmds.src` | 19 | Changed |
| `scripts/textcmd/admin/getglobal.src` | 19 | Changed |
| `scripts/textcmd/admin/globalnoloot.src` | 15 | Changed |
| `scripts/textcmd/admin/iteminfo.src` | 19 | Changed |
| `scripts/textcmd/admin/makemoongates.src` | 2 | Deleted |
| `scripts/textcmd/admin/maxcaps.src` | 19 | Changed |
| `scripts/textcmd/admin/removechristmas.src` | 17 | Changed |
| `scripts/textcmd/admin/resetpw.src` | 19 | Changed |
| `scripts/textcmd/admin/setname.src` | 19 | Changed |
| `scripts/textcmd/admin/setupchristmas.src` | 17 | Changed |
| `scripts/textcmd/admin/setupsanta.src` | 17 | Changed |
| `scripts/textcmd/admin/untile.src` | 19 | Changed |
| `scripts/textcmd/coun/go.src` | 19 | Changed |
| `scripts/textcmd/coun/gorealm.src` | 19 | Changed |
| `scripts/textcmd/coun/goxyz.src` | 19 | Changed |
| `scripts/textcmd/coun/jail.src` | 19 | Changed |
| `scripts/textcmd/coun/makegate.src` | 19 | Changed |
| `scripts/textcmd/coun/notes.src` | 19 | Changed |
| `scripts/textcmd/coun/page.src` | 19 | Changed |
| `scripts/textcmd/coun/privs.src` | 19 | Changed |
| `scripts/textcmd/coun/releaseinfo.src` | 19 | Changed |
| `scripts/textcmd/coun/thaw.src` | 19 | Changed |
| `scripts/textcmd/coun/unparalyze.src` | 19 | Changed |
| `scripts/textcmd/gm/changename.src` | 19 | Changed |
| `scripts/textcmd/gm/changesex.src` | 19 | Changed |
| `scripts/textcmd/gm/chatglobaltimeout.src` | 15 | Changed |
| `scripts/textcmd/gm/cleartrashlb.src` | 19 | Changed |
| `scripts/textcmd/gm/createtourneybag.src` | 19 | Changed |
| `scripts/textcmd/gm/goxyz.src` | 19 | Changed |
| `scripts/textcmd/gm/newiteminfo.src` | 19 | Changed |
| `scripts/textcmd/gm/poo.src` | 19 | Changed |
| `scripts/textcmd/gm/px.src` | 19 | Changed |
| `scripts/textcmd/gm/py.src` | 19 | Changed |
| `scripts/textcmd/gm/pz.src` | 19 | Changed |
| `scripts/textcmd/gm/setobjproperty.src` | 19 | Changed |
| `scripts/textcmd/gm/setprop.src` | 19 | Changed |
| `scripts/textcmd/gm/silence.src` | 19 | Changed |
| `scripts/textcmd/gm/unconcealhim.src` | 19 | Changed |
| `scripts/textcmd/player/cast.src` | 7 | Changed |
| `scripts/textcmd/player/chat.src` | 19 | Changed |
| `scripts/textcmd/player/clearmsglog.src` | 19 | Changed |
| `scripts/textcmd/player/disarm.src` | 19 | Changed |
| `scripts/textcmd/player/guilds.src` | 15 | Changed |
| `scripts/textcmd/player/hairshop.src` | 14 | Changed |
| `scripts/textcmd/player/hungry.src` | 19 | Changed |
| `scripts/textcmd/player/password.src` | 19 | Changed |
| `scripts/textcmd/player/recalltotem.src` | 19 | Changed |
| `scripts/textcmd/player/redeed.src` | 13 | Changed |
| `scripts/textcmd/player/showclasse.src` | 19 | Changed |
| `scripts/textcmd/player/skills.src` | 19 | Changed |
| `scripts/textcmd/player/trashlb.src` | 19 | Changed |
| `scripts/textcmd/player/undressme.src` | 19 | Changed |
| `scripts/textcmd/seer/bow.src` | 19 | Changed |
| `scripts/textcmd/seer/goxyz.src` | 19 | Changed |
| `scripts/textcmd/seer/info.src` | 19 | Changed |
| `scripts/textcmd/seer/makegate.src` | 19 | Changed |
| `scripts/textcmd/seer/mark.src` | 19 | Changed |
| `scripts/textcmd/seer/tame.src` | 19 | Changed |
| `scripts/textcmd/seer/teleto.src` | 19 | Changed |
| `scripts/textcmd/test/editcharacter.src` | 19 | Changed |
| `scripts/textcmd/test/findspnm.src` | 19 | Changed |
| `scripts/textcmd/test/makestaff.src` | 19 | Changed |
| `scripts/textcmd/test/resetgiftcooldown.src` | 19 | Changed |
| `scripts/textcmd/test/restartall.src` | 19 | Changed |
| `scripts/textcmd/test/setglobal.src` | 19 | Changed |
| `scripts/textcmd/test/unloadcfg.src` | 19 | Changed |
| `scripts/textcmd/test/wipebank.src` | 19 | Changed |
| `scripts/textcmd/test/wipemods.src` | 19 | Changed |
| `scripts/util/bank.inc` | 14 | Changed |
| `uoconvert.exe` | 24 | Changed |
| `uoconvert.txt` | 24 | Changed |
| `uotool.exe` | 24 | Changed |
| `patchnotes/developer-changelog-v1.1.7.md` | - | New - this file |
| `patchnotes/patch-v1.1.7.md` | - | New - player patch notes |
| `patchnotes/launchernotes.md` | - | Refreshed with the 1.1.7 player notes |
| `pkg/opt/songbook/songofair.src` | 9 | Changed |
| `pkg/opt/songbook/songoffire.src` | 9 | Changed |
| `pkg/opt/songbook/songoffright.src` | 9 | Changed |
| `pkg/opt/songbook/songofwater.src` | 9 | Changed |
| `scripts/include/bard.inc` | 9 | Changed |

---

## 24. New Server Core

The server moves from POL 100.2.0 (Rev. d03e1c8, April 2025) to **POL 100.3.0, Rev. 56f42e6**, the official nightly of 2026-12-30. Two of its fixes matter to us:

- The windows of a player who loses the connection close at once ([polserver issue 1036](https://github.com/polserver/polserver/issues/1036)). The first version of this patch (`7d78d0c`) had a core of our own for that; it is no longer needed.
- When a boat moves or turns, creatures on it no longer get "someone came near" events for others on the same boat. On 2.5 that is untamed animals with the `barker`, `cat` and `wolf` scripts, which make their noise on that event; `tamed.src` does not listen to it ([polserver issue 1033](https://github.com/polserver/polserver/issues/1033)).

| | Old core | New core |
|---|---|---|
| Loading the world | 21.8 s | 10.5 s |
| World stopped for a save | 0.55 s | 0.17 s |
| Memory, before the new area lookup (section 20) | 11.0 GB | 11.5 GB |

Same machine, same copy of the live world.

**Files:** `pol.exe`, `poltool.exe`, `uoconvert.exe`, `uotool.exe`, `scripts/ecompile.exe`, `scripts/runecl.exe`, the `.em` files in `scripts/modules`, the example configs and POL's own change lists. `config/animxlate.cfg` and `uoconvert.cfg` keep our versions. The `.pdb` files in git still belong to the old core; the new one is too large for GitHub.

**What the new core asks for**

- **Maps have to be built again.** It refuses the old `realm` files. `realm/` is not in git, so every server does this itself, with its own `mul` folder.
- **All scripts have to be compiled again** with the new `ecompile`.
- `StartHere.bat` has menus for both. The steps are in section 25.

**Script changes**

- `scripts/misc/logoff.src`, `pkg/systems/combat/avengingonhit.src`: arithmetic with a missing value now gives an error instead of the other number. A missing logon time counts as a session of 0, a missing `Powerlevel` as 1.
- `skilladvancerequip.src`: `.layer` is not set yet when an equip script runs, so `FixWeapon` asks `tile_layer`.
- `.memdump` is gone: the core functions it called no longer exist.

**Good to know**

- The first time a script calculates with a missing value, the log gets a line "Operator ... not supported". The ones seen in the tests are harmless.
- System messages without a color of their own use 946 instead of 1000, a slightly different grey.
- The default script priority is 10 instead of 1.

**Tests:** 56 play tests on both cores with the same copy of the world, without a crash, and a rehearsal with the live save of 2026-12-29. These ran on the nightlies of 2026-12-27 and 2026-12-28. The one of 2026-12-30 compiles all 1,159 scripts, builds the same maps and got a short test: windows of lost connections (30 drops), vendor and trade windows, potions, death and logout, a boat with untamed animals over 98 tiles (no noise), a save and a restart from it. No crash. A save made by the new core was compared with the live one: no account, character, item, house or guild was missing.

---

## 25. Deploy

The live `data` folder stays where it is. Nothing is copied to or from another server, and `data/`, `mul/` and `realm/` are not in git.

**Before**

1. Look through the `.ipban` list: bans on a single address start to work with this patch.
2. Announce the downtime, let a world save finish, then **shut the server down**. Pulling while it runs fails, because Windows locks `pol.exe`.
3. **Copy the whole server folder.** This also keeps the older staff logs: entries in `data/ds/staff` over 6 months go at each staff member's first logon.

**Update**

4. Pull, in the same server folder.
5. Check the files that are not in git: `scripts/blockLogin.src` must be there, `config/servers.cfg` must say port 2593 on live, and `scripts/ecompile.cfg` must hold the paths of this folder. `uoclient.cfg` is not part of this patch.
6. Start `StartHere.bat` in the server folder and go through these menus, in this order:
   - **Maps:** `a` (RealmGen), then `j` (all realms). It asks which Britannia to build: **answer `b`** (Mondain's Legacy, 7168 wide). Any other answer builds a map that is too narrow and cuts off the eastern part of the world. The old maps are overwritten. Leave `a` to `d` and `o` in this menu alone: the config files and the `mul` folder stay as they are. `x` goes back.
   - **Old compiled scripts:** `c` (Cleanup), then `a` (remove `*.ecl`). `x` goes back.
   - **Compile:** `b` (Ecompiler), then `d` (all scripts, output to `ecompile.log`). Not `e` or `f`, which only compile what looks changed.
7. Open `ecompile.log` and look at the "Compilation Summary" at the end. It must say `Compiled 1159 scripts` and `0 errors`. The menu says "Compilation complete" even when scripts failed. With errors, don't start the server.

**Start**

8. Start the server. `pol.log` must say POL 100.3.0. "Thread ... stuck" notices in about the first 90 seconds are harmless.
9. Logins open after 3 minutes. Log in once before telling the players.
10. Clean up by hand what earlier restarts left behind: summons, gates, stone walls, cage bars, trigger tiles, frozen NPCs, campfires, treasure guardians, golem statues.

**Moving to a new folder or machine at the same time:** after the shutdown, take `data` and `mul` along, and `config/servers.cfg`, `config/vendorinventory.cfg`, `scripts/ecompile.cfg` (correct its paths), `scripts/blockLogin.src` and `pkg/systems/accounts/config/uoclient.cfg`.

**Going back:** shut down, check out the commit from before, put the `realm` folder from the copy of step 3 back, delete the compiled files and compile everything with the old `ecompile` (step 6, menus `c` and `b`). The data can stay: the old core loads a save made by the new one.

---

## 26. Risk and Regression Notes

- **Monster fights are harder.** Potion throwers, healing casters and monsters that switch targets are all new to players. Bosses were compared with the old code (section 22); groups of ordinary archers and throwers were not measured.
- **Town NPCs that fight back** hit for 5d100. Lower `AttackDamage` in `npcdesc.cfg` if that is too much.
- **Magic level 11 loot** gets the top tier 40% of the time instead of 70%.
- **Partial necro protection** no longer blocks a monster's Kill.
- **Guild looting without a crime** is new in practice.
- **Tents over their limit** and houses with friends or bans from a former owner change the first time the sign is used or the house is sold.
- **The guild windows** are the largest rewrite of a player window.
- **Old test habits:** `.wipebank` and `.maxcaps` now do what they say.
- **Living Rikktor, Nyx and Soul Whisperers** keep their old Intelligence until they are spawned again.
- **Time Expire** on existing spawnpoints does nothing until the value is set again in the window.
- **The core itself is new.** Both cores played the same in the tests, but 40 real clients at once were not tried on it.
