# Patch Notes - v1.1.7
**Zuluhotel Omega 2.5 | Live Shard**  
**Date: December 30, 2026**

---

Welcome to **Patch 1.1.7**. This is a repair patch. We went through every script on the shard, one package at a time, and fixed about 450 faults, many of them years old. There is almost no new content. What you will notice most is that things which quietly never worked now do.

**The biggest changes:** monsters react to being hit, archers and potion throwers use their weapons, Dispel works, undead bosses no longer lose half their health to a single song, a full backpack no longer eats your items, houses can only be handed over when the new owner agrees, King of the Hill has room for 40 players, and world saves freeze the game for a much shorter time.

---

## What Changed

## Monsters

### Player Impact

- **Monsters react to being hit.** Most monsters ignored hits once a fight had started. They now sometimes turn to whoever hits them, spellcasters heal or cure themselves (at most every 10 seconds), slimes split and doppelgangers change shape.
- **Badly hurt monsters run away once**, then come back to the fight. They do not come back healed. Bosses stand their ground.
- **Potion throwers throw potions.** Archers and other monsters that carry explosion potions could never use them. They now throw one at most every 5 seconds, for 18 to 30 fire damage to a player before protections. These fights are harder than before.
- **Archers put their bow away when you stand next to them** and take it out again when you step back. They no longer pile up spare bows and weapons.
- **Monsters stay near their spawn.** The limit on how far a spawned monster may wander never worked. A monster that was led away walks back over time.
- **Rock-throwing ogres come after you**, and their rocks no longer pass through walls.
- **Every weapon can miss.** Ghosts, bats and a few others always hit.
- **Town guards** reach you when you stand two tiles away.
- **Townspeople who fight back now do real damage.** The few that defend themselves hit very hard, so be careful who you pick a fight with.
- Monsters no longer attack you while you still have protection from a resurrection.
- Rooted monsters turn to face you and act about once a second, no longer several times.
- Townsfolk greet their friends by name, always say a line when you talk to them, and no longer change clothes all the time.

---

## Bosses and Champions

### Player Impact

- **Rikktor and Nyx no longer heal to full when they are almost dead.**
- **Rikktor, Nyx and the Soul Whisperers get the Intelligence they were meant to have**, so they have more mana for their spells. This goes for newly spawned ones.
- **The Summoner calls each wave of helpers once**, and they appear next to the boss.
- **Soul Whisperers** move at their proper speed, find hidden players within 3 tiles and keep one name.
- **The Kappa** drops its normal amount of gold.
- **Shrine lords:** with a full backpack your prize lands at your feet. Before, it was lost together with the nine pieces. The Water Lord no longer talks about "Shell piece 0".
- **Champion gold always arrives.** When there is no good spot for the gold to rain on, it goes into the champion's body.
- **Champion altars** no longer make extra minions after a restart, and the 2 hour and 1 hour warnings always come, once each.
- Barracoon's ratman spell lasts 60 seconds.

---

## Weapons, Armor and Skills

### Player Impact

- **Skill bonuses from worn items keep working after a restart.** You no longer have to take your gear off and put it on again.
- **Two protection items:** when you take one off, the other one takes over at once.
- **"Wind's Breath" armor no longer blocks most of the damage.** Hits on that piece did nothing at all unless its effect went off.
- **Mana and stamina draining armor works the right way round.** Against critical hits, spellstrike and void weapons it used to feed the attacker.
- **New Blinding and Fury weapons trigger more often:** at the highest magic level about 29% of hits for Blinding and 19% for Planar and Elemental Fury, up from about 10%. New Poisoned weapons are weaker. Weapons you already own don't change.
- **Planar Fury weapons hit for the person who holds them.** A cursed one now hurts its owner.
- **"Elemental Fury" armor** casts its water spell too.
- **Shepherd's Crooks and the black staves** do their real damage. They always did 1.
- **A thief's kill with a poisoned weapon counts** as your kill.
- **A skill set to go down still works while it drops**, and it drops 0.1 at a time.
- **Weapon tooltips show the right damage and DPS.** Only the numbers you see have changed, not your damage. Found magic weapons also show their hit effect.
- **Stealing needs empty hands**, as the message always said.
- **Peacemaking** depends on the creature again: hard ones are hard to calm, easy ones easy.
- **Training dummies and archery buttes work.** The dummy trains the skill of the weapon you hold, and the butte takes every bow and crossbow.
- **Lockpicking:** after a failed try that lock can't be tried again for 10 seconds (30 for the Unlock spell). Other locks can.
- **Remove Trap** needs you to be within 2 tiles.
- **Herding and enticing** treat all shepherd's crooks the same. Taking any step stops an entice.

---

## Spells, Scrolls and Books

### Player Impact

- **Dispel and Mass Dispel work.** Summoned creatures always resisted them. Now they resist by their Magic Resistance. Mass Dispel removes your own and your party's summons as well, so aim it with care.
- **Paralyze Field holds monsters**, and energy and poison fields hurt them more. Monsters resist fields by their skill and no longer always.
- **Poison from Mages and Mystic Archers can go above level 4**, up to level 6. Other classes are unchanged.
- **Area spells no longer hurt you**, the caster, when you play alone.
- **A scroll that could not be cast is kept.** This goes for scrolls refused because of the place, the target or your class. A fizzle still uses the scroll.
- **Magic wands work.** Being hit interrupts them, and a refused spell gives the charge back.
- **Friendly spells reach friends who have Magic Reflection up.** Cure, Invisibility, Nature's Touch and Antidote no longer bounce back.
- **Blade Spirits and Energy Vortex** can't be cast into houses or boats.
- **Gates, stone walls and summoned creatures no longer stay for good after a restart.** What a summon was carrying is left on the ground.
- **You stay hidden.** An old Invisibility timer no longer reveals you after you have hidden again.
- **Magic Lock** works on every kind of door.
- **Mark** no longer loses the rune when there is no room.
- **Runebooks:** runes added while a gate is open are kept, and an interrupted recall by charge no longer changes your next one.
- **A refused spell or a lost connection no longer leaves you "already casting".** This often blocked books and items until you logged out.
- **Books cast only what is written in them.**
- **Paladins** can't cast forbidden spells from scrolls either.
- **Mystic Archers** get their own version of Summon Mammals.
- **Polymorph, Liche, Wraith Form and Shapeshift** tell you when another effect is in the way, before they use anything up.

---

## Holy and Necromancy

### Player Impact

- **Revive is now an attack spell against the undead.** It used to kill most undead outright and did nothing to big ones. It now does normal holy damage, reduced by holy protection and Magic Resistance. Lesser bosses, bosses and super bosses are immune to it.
- **Song of Salvation no longer halves bosses.** Other undead still lose half their health, and those kills now count for you.
- **Players in Liche form** are no longer killed by a single Revive.
- **Liche lasts longer for Mages and ends when you die.** The Mage bonus on its time now counts: about 31 minutes for a level 6 Mage, up from 12.5. It takes half your Dexterity and gives the same amount back.
- **Wraith Form** lasts as long as its drain, and casting it again no longer adds a second drain.
- **Necro protection works by its number.** Any protection at all used to count as full immunity against Kill, Control Undead, Spell Bind and Decaying Ray. With 25% protection they now work at 75%. This goes for you as well: a monster's Kill can hurt you when you are only partly protected.
- **Failing a powerful necromancy spell burns you**, as it was always meant to.
- **Wrath of God from evil monsters hits players** and no longer the monster itself.
- **A monster's Holy Bolt hurts your pets.** It used to heal them.
- **Animate Dead and Corpse Distention** no longer destroy the items on the corpse.
- **Wraith Breath and Astral Storm** no longer leave anyone frozen for good.
- **Earth protection** now helps against Shifting Earth.

---

## Songs and Verses

### Player Impact

- **A bard without a party gets their own Lesser Healing, Shadows and Dragon Skin.**
- **Bardic Boulders** respects party members, protected areas and physical protection.
- **Life Balance** evens out health without dropping healthy members to 1 health.
- **A failed verse no longer blocks your books.**
- **Song of Cloaking** only reveals people it is still hiding.
- **An exploding corpse** no longer hurts the bard who played the verse.
- **Beastal Bond:** a bard whose beast dies comes back safely.
- **Locked down instruments stay locked down** when you play them.

---

## Safe Areas and No-PK Areas

### Player Impact

- **The same rules now hold everywhere.** Spells, songs, pets, hired warriors, cannons, catapults and similar items can't hurt a player when either side stands in a safe or No-PK area.
- **Pets stop fighting a player where a protected area begins.** Ordering a pet to attack a player inside a safe area still gets the pet confiscated.
- **Holy Book attack spells and Ice Strike** can't be cast from inside a safe area.
- **Other players' pets, mounts and hired warriors are protected like their owners.** Spells, songs and verses can't damage them when you or they stand in a safe or No-PK area. Area spells and songs pass over them. Monsters can still be hit, and monsters can still hit pets.
- **Harmful songs can't be sung in safe or no-magic areas such as Occlo:** Song of Sirens, Earth, Air, Fire, Water and Fright. A refused song costs no stamina and no scroll. Helpful songs work as before.
- **Harmful verses** (Sonic Disturbance, Corpse Distention, Spirit Flock and Bardic Boulders) are now refused in every safe area. Before, this was only so in no-magic areas.
- **Healing a player in Liche form** in a protected area is refused and does no harm.

---

## Pets and Mounts

### Player Impact

- **Stabling with a full backpack no longer costs you the pet.** The Animal Trainer tells you what is wrong and takes no gold. A pet that carries something has to be emptied first.
- **What a pet carries is not lost.** It is put on the ground when the pet is mounted, released, confiscated or put back in its stone, and pack animals from the stable leave their load in their corpse.
- **"All stop", "all stay" and "all come" work**, also in the middle of a fight.
- **Fire-breathing pets wait until the target is close** and no longer breathe on their owner.
- **Pets keep their Dexterity in a fight**, so many are faster than before.
- **A pet that eats from a stack takes one piece** and gives you the rest back. A pack animal eats only when it is hungry; otherwise it carries the food.
- **Donator mount stones** can be used again by themselves when the mount is gone.
- **Totem pets:** "vamp" works (once every 10 minutes), "give" keeps the color, name and properties of an item, and a totem that carries something can't be released by accident. `.recalltotem` only uses up its day when the totem really came.
- **Tamed pets can use house teleporters** where their owner may go.
- **Pets no longer get stuck at the edge of somebody's house.** A pet that brushed a house you have no rights to while you ran past stood there until you walked in yourself. Now it comes along. A pet behind a wall or door of a house catches up after a few seconds. Pets still don't follow you into a stranger's house.
- **Pets follow you onto ships.** They stayed on the shore, even when the ship was yours. Now they come aboard a few seconds after you and leave the ship with you.
- **Tamed pets no longer answer to "fetch" and "get".** "Drop" still works.
- **Totems and hired warriors** only fetch something out of a house or off a ship while you are in the same one, the same as when you pick it up yourself.
- **Animal Trainers teach skills again.** They teach up to a third of their own skill, for 1 gold per 0.1.

---

## Warriors for Hire and the High Priest

### Player Impact

- **"Recover belongings" with a full backpack** no longer costs 20,000 gold for nothing. Your things stay with the priest, already paid for.
- **Gear that doesn't fit in one pack** after your warrior dies goes into a second one. Nothing is left out.
- **Revived warriors appear next to you** in every land.
- A warrior no longer runs to a dead master, and puts a weapon back on when there is no room for it.
- Another player's warrior can only be attacked by yours when it is already fighting you.
- **Small donations to the High Priest** are accepted again after you have used another service.
- Warrior deeds must be in your backpack.

---

## Crafting and the Omega Cache

### Player Impact

- **Materials are paid just before the item is made.** When the material runs out, the craft stops.
- **With a full backpack a crafted item lands at your feet.**
- **Crafting from the Omega Cache** only works while you stand at the cache and may take from it. Friends who may only look can't deposit.
- **An item in use** by a running craft can't be taken from the cache. Try again a moment later.
- **Smelting and unstitching** several items no longer gets harder with each one, and only works on items in your backpack that you are not wearing.
- **Refining** works on dragon armor, footwear and hide masks, never leaves an item at 0 hit points, and refuses GM items.
- **Crafting Power Hour:** odd costs are rounded up, and the menus show what you can make at half cost. Alchemists without a class get the half cost too.
- **Crafting boosts:** the ones made from logs use Carpentry and the ones made from hides use Tailoring. They were swapped.
- **Runebooks** need 8 blank scrolls in one stack.
- **Cooking** can use the last batch in the cache. Poisoning and Taste Identification work on every kind of food.
- **Scissors** only cut things in your own backpack. Pick cloth up first.
- **Furniture** can only be placed in a house you own or co-own.

---

## Gathering and Farming

### Player Impact

- **Fish grow back three times faster outside towns.** Towns stay as they were.
- **Seeds and raw reagents are no longer used up for nothing.** Seeds grow, and raw reagents give their product. Nightshade plants give nightshade.
- **Fruit trees grow their fruit back.** Before, a tree gave one harvest and that was it. Large trees grow a fruit about every 4 minutes, up to 12.
- **Magic fish** that can't help you right now are kept, and the last teleport fish of a pile works.
- **Fishing nets** can bring up their rare prize (1 in 10,000 at 150 Fishing).
- **Gems mined in guarded or safe areas** come one at a time, half of what you find outside.
- **Cleaning bandages** needs at least two, and a full backpack costs you nothing.

---

## Potions

### Player Impact

- **A potion that can't help you is kept** when you are already under the same influence.
- **The Rebirth Potion** is kept when the ghost or pet can't be brought back.
- **Potion kegs** lose nothing when your backpack is full. A keg locked down in a house only serves the people of that house.
- **Brewing** uses the potion level you choose.
- **A failed totem** for lack of room keeps both ingredients.

---

## Houses and Boats

### Player Impact

- **The new owner has to accept a house.** When you transfer a house, the other player gets a window with your name and the place of the house, and 60 seconds to answer. You keep the house until they say yes.
- **A new owner starts clean:** co-owners, friends and bans are cleared.
- **Demolishing needs room for the deed.** With a full backpack nothing is demolished.
- **`.redeed` loses nothing.** With a full backpack it stops and tells you. It only works on furniture in a house you own or co-own, so after a sale the furniture you left belongs to the house.
- **Secure containers must be empty** before you can delete them.
- **Vendors can only be placed in a house you own, co-own or are a friend of.** Vendors that already stand somewhere stay.
- **Three-Story Oriental Houses and Square Plaster Houses** get their two pairs of teleporters. Open the house sign once.
- **Tents have their real lockdown and secure limit.** A tent that is over it keeps everything, but can't add more.
- **Static houses:** bans hold from every side, and lockdown slots of items that are gone come back when you open the sign.
- **Bans, ejecting, changing the locks and the friends list** work properly. Friends whose character was deleted show as "(deleted character)" and can be removed.
- **A locked front door of the classic houses** can be opened from the inside.
- **New houses can't be centered on farmland or roads.** Existing ones stay.
- **Pillar travel moves your whole boat**, with everything and everyone on it.
- **Untamed animals on a boat are quieter.** Horses, ostards, cats and others no longer make a noise just because the boat moves or turns.

---

## Vendors, Banks and Shops

### Player Impact

- **Bankers cash every cheque.** Cheques under 5,000 and over 5,000,000 used to be refused.
- **"Deposit" with a nearly full bank** moves what fits and leaves the rest in your backpack.
- **Selling with a full backpack:** the gold lands at your feet. Before, it was lost.
- **Player vendors:** stock with the same look and properties joins one stack. "Strip" keeps what you can't carry, with its price. A vendor also handles sales while it follows you, and it is back 5 seconds after an attack. Prices must be at least 1 gold.
- **The typing window of vendors and bankers looks different.** It has a Cancel button and closes by itself after 60 seconds, so a shop is no longer stuck.
- **Vanity shop:** the Omega Dye shows you the color first and asks. You are only charged when you say yes. The Soul Pen no longer names items that stack.
- **Loot bags** stay when their contents don't fit.
- **The hair shop** gives your gold back when something goes wrong.
- **Donator recall stones** keep their destination when you press Cancel.

---

## Guilds and Towns

### Player Impact

- **Guildmates, allies and guilds at war can loot each other without a crime.** This rule existed but never worked. Fighting between them doesn't count against anyone either.
- **The guild windows were rebuilt** and no longer stop working after many clicks.
- **You can change only the name or only the abbreviation of your guild.** The wait between changes is now really 7 days for the name and 24 hours for the color.
- **Forming a guild** takes the gold last, when everything else is in order. A house beyond your fifth can be the guild house too.
- **A disbanded guild** leaves nothing behind: its house, applicants and open requests are freed.
- **Guild uniforms** can only be entwined with clothing you wear or carry.
- **Town stones can be used by several people at once.**
- **Votes stay with their candidate** when another candidate leaves. A poll that ends in a tie or without votes really ends.
- **Deleted characters** no longer stay on as citizens, candidates or mayors.
- **All towns count as cities**, Vesper and Trinsic included. Mount stones work there, and looting innocents and placing beehives are refused.

---

## Color Wars, King of the Hill and Duels

### Player Impact

- **King of the Hill has 40 starting places** (it had 12, and everybody after that got an error). When it is full you are told before you pay.
- **King of the Hill has one winner and one prize**, and standing on the hill really heals you.
- **Monsters in a Color Wars match** appear when the match starts, stand still until then, and are gone afterwards.
- **Prizes and refunds are paid by cheque**, into your bank box when your backpack is full. A cancelled match gives back the fee you paid.
- **About 90 seconds after a match** everybody is paid and moved out.
- **PvP stone, matches for gold:** both players see the bet before they accept, and an unanswered challenge ends after a minute. Leaving the ring or logging out counts as losing, and the winner is paid. After 10 minutes without a winner everybody gets their bet back.
- **The champion score** is now wins minus losses.
- **Bomberman:** the arena keeps shrinking until one player is left.

---

## Loot, Treasure and Events

### Player Impact

- **Some monsters and chests had parts of their loot missing.** Level 2 treasure chests and about a dozen loot lists give everything on their list now, scrolls of circle 1 to 4 included.
- **Groups that roll several items** no longer waste a roll on the same item twice.
- **The very best loot (magic level 11, from Rikktor and Nyx)** gets the top tier 40% of the time, as intended. It was 70%.
- **Treasure maps** must be in your backpack to dig, and decoding one with a full backpack loses nothing.
- **Artifacts pulled from now on expire** on the date in their tooltip. Before, a restart removed the date. Artifacts you already own don't expire.
- **Artifact boxes, Ancient Tomes and Christmas presents** are not lost when your backpack is full.
- **Santa** remembers after a restart who already got a present. If your backpack is full, make room and ask again.
- **"Loot your corpse"** tells you when something stayed behind, and the window comes back until you have it all.
- **A bag in the trash** keeps its contents until its 60 seconds are over.
- **A weekly power hour** missed because of a restart comes later.

---

## Logging In and Commands

### Player Impact

- **After a restart, nobody can log in for the first 3 minutes.** The server checks all equipment in that time. Just try again.
- **Five wrong passwords in a row** lock that account for your connection for 10 minutes. This does not lock out the owner from somewhere else.
- **Email:** the address book opens at once and shows who is online, your text is kept, and the block list works.
- **`.msg`** shows your oldest message, and `.clearmsglog` keeps all of them.
- **`.skills`** buttons work.
- **`.classinfo`** gives Powerplayers a readable line.
- **`.disarm` and `.undressme`** check each hand's own item for a curse. A cursed item in your second hand stays on, an uncursed one comes off.
- **`.hungry`, `.showclasse`, `.trashlb` and `.password`** show the right thing.
- **Hair dye, paralyzed tooltips, light sources, death music and titles from the title master** were repaired as well.

---

## The Server

### Player Impact

- **The server runs on a new version of its engine.** The short freeze during a world save is about a third of what it was, and restarts are faster.
- System messages are a slightly different shade of grey.

---

## Summary

- About 450 repairs in every part of the shard. Almost no new content.
- Monsters react to hits, run once when badly hurt, throw their potions, use their bows properly and stay near their spawn.
- Rikktor and Nyx no longer heal to full near death. Boss prizes and champion gold are never lost.
- Skill bonuses survive a restart. "Wind's Breath" armor no longer blocks most damage. New Blinding and Fury weapons trigger more often.
- Dispel, Paralyze Field and magic wands work. Refused scrolls are kept. You no longer get stuck "already casting".
- Revive does holy damage to the undead and Song of Salvation spares bosses. Liche lasts longer for Mages and ends at death. Partial necro protection is no longer immunity.
- Protected areas follow one rule for spells, songs, pets and siege weapons. Harmful songs are refused in Occlo, and other players' pets and mounts are safe from magic there.
- Pets listen to stop, stay and come, no longer get stuck at the edge of a house, follow you onto ships, keep their Dexterity in fights and never take their load with them.
- Crafting pays just before the item is made. A full backpack no longer eats what you make, sell, win or open.
- Fish grow back three times faster outside towns. Fruit trees, seeds and raw reagents work.
- A house changes hands only when the new owner accepts. Demolishing and `.redeed` lose nothing.
- Bankers cash every cheque.
- Guildmates, allies and warring guilds can loot each other without a crime. Several people can use a town stone at once.
- King of the Hill has 40 places. Color Wars and duels pay everybody what they are owed.
- Artifacts pulled from now on expire on their date.
- Logins open 3 minutes after a restart.
- A new server engine: shorter freezes during world saves and faster restarts.

Thanks for playing Zuluhotel Omega 2.5.
