use cfgfile;

include "include/client";
include "include/random";
include "util/bank";	// FindBankBox - the reward bag of an offline player or a full backpack

// The gold rain: a champion's gold is dropped in GOLD_RAIN_PILES piles on random tiles within
// GOLD_RAIN_RANGE of its body, only where a player can walk to the pile and pick it up. A pile's
// size is worked out from GOLD_RAIN_TOTAL, so the average total stays the same whatever the pile
// count, and if fewer good tiles exist the piles are simply bigger.
//
// Patch 1.1.4: it used to try every tile of the 21 x 21 square, but tested each with
// GetMapInfo( i, j ) - the offsets, not map coordinates - so only the 121 tiles south-east of the
// body got gold, and a pile could land inside a wall, under a static, on a roof or across water.
const GOLD_RAIN_TOTAL := 250000;	// average gold per champion (the old rain paid about 180,000)
const GOLD_RAIN_PILES := 20;
const GOLD_RAIN_RANGE := 10;
const GOLD_MAX_PILE := 60000;		// 2026-12-24: the most the core puts in one pile
const GOLD_RAIN_MAX_RISE := 10;		// a pile's floor may be at most this far above or below the body's
const CHAMP_ALTAR_HUE := 1157;		// the altar pieces (champspawns scripts/oncreate.src); no gold on them

function RainDownMoney(corpse)

	var spots := FindGoldRainSpots(corpse);
	// 2026-12-24: no tile a player can reach: the gold goes into the champion's body, with its other loot
	if (!spots.size())
		CreateChampionGold(corpse, 0, GOLD_RAIN_TOTAL);
		return;
	endif
	var pile := CInt(GOLD_RAIN_TOTAL / spots.size());
	foreach spot in spots
		// pile/2 to 3*pile/2, so the average stays at pile
		var amount := RandomInt(pile) + CInt(pile / 2) + 1;
		CreateChampionGold(corpse, spot, amount);
		PlayStationaryEffect(spot[1], spot[2], spot[3], 0x36b0, 7, 0, 1);
		sleepms(100);
	endforeach

endfunction

// 2026-12-24: amount gold on spot ({x, y, z}), or in the champion's body without a spot. The core
// refuses a pile over GOLD_MAX_PILE, so a bigger amount becomes several piles.
function CreateChampionGold(corpse, spot, amount)

	while (amount > 0)
		var part := amount;
		if (part > GOLD_MAX_PILE)
			part := GOLD_MAX_PILE;
		endif
		if (spot)
			CreateItemAtLocation(spot[1], spot[2], spot[3], "goldcoin", part, corpse.realm);
		elseif (!CreateItemInContainer(corpse, "goldcoin", part))
			SysLog("Champion gold rain: " + part + " gold did not fit in the body at " + corpse.x + " " + corpse.y + " " + corpse.z + " " + corpse.realm);
		endif
		amount := amount - part;
	endwhile

endfunction

// Up to GOLD_RAIN_PILES {x, y, z} spots, tried in random order. A tile counts only if a player can
// stand on it near the body's floor level, outside any house or boat, with no altar piece on it,
// in line of sight of the body, and on a walkable path from it. Empty when no tile qualifies.
function FindGoldRainSpots(corpse)

	var offsets := array{};
	var i, j;
	for (i := -GOLD_RAIN_RANGE; i <= GOLD_RAIN_RANGE; i := i + 1)
		for (j := -GOLD_RAIN_RANGE; j <= GOLD_RAIN_RANGE; j := j + 1)
			offsets.append({i, j});
		endfor
	endfor

	// Fisher-Yates shuffle, so the piles scatter instead of filling the square row by row.
	var n := offsets.size();
	while (n > 1)
		var k := RandomInt(n) + 1;
		var tmp := offsets[n];
		offsets[n] := offsets[k];
		offsets[k] := tmp;
		n := n - 1;
	endwhile

	var spots := array{};
	foreach offset in offsets
		var z := GoldRainSpotZ(corpse, corpse.x + offset[1], corpse.y + offset[2]);
		if (z != error)
			spots.append({corpse.x + offset[1], corpse.y + offset[2], z});
			if (spots.size() >= GOLD_RAIN_PILES)
				break;
			endif
		endif
	endforeach

	return spots;

endfunction

// The z a pile can be dropped at on x, y, or error if a player could not reach it there.
function GoldRainSpotZ(corpse, x, y)

	if (!GetMapInfo(x, y, corpse.realm))
		return error;
	endif

	foreach item in ListItemsAtLocation(x, y, LIST_IGNORE_Z, corpse.realm)
		if (item.color == CHAMP_ALTAR_HUE)
			return error;
		endif
	endforeach

	// Standable floor at the body's level, or the ground just below it on a slope.
	var stand := GetStandingHeight(x, y, corpse.z, corpse.realm);
	if (!stand or stand.errortext)
		stand := GetStandingHeight(x, y, corpse.z - GOLD_RAIN_MAX_RISE, corpse.realm);
	endif
	if (!stand or stand.errortext or stand.multi)
		return error;
	endif
	var z := CInt(stand.z);
	if (z > corpse.z + GOLD_RAIN_MAX_RISE or z < corpse.z - GOLD_RAIN_MAX_RISE)
		return error;
	endif

	if (x == corpse.x and y == corpse.y)
		return z;
	endif
	if (!CheckLosBetween(x, y, z + 1, corpse.x, corpse.y, corpse.z + 5, corpse.realm))
		return error;
	endif
	// Players, monsters and doors don't count as obstacles: they move or open.
	var path := FindPath(corpse.x, corpse.y, corpse.z, x, y, z, corpse.realm, FP_IGNORE_MOBILES + FP_IGNORE_DOORS, 2);
	if (!path or path.errortext)
		return error;
	endif
	return z;

endfunction

// Champion reward bags - Patch 1.1.5. When an altar's champion dies, every character with at least
// CHAMP_BAG_MIN_KILLS kills inside the altar's credit window gets a bag. A kill counts for the
// window (CHAMP_CREDIT_WINDOW minutes, or the spawn's CreditWindow in spawns.cfg) and then drops
// off. The window stops moving when the champion appears (the altar's ChampionAt), so a long
// champion fight costs nobody their kills, and leftover minions slain during it still add to the
// count. Holding a spawn below its next skull, or letting it decay and starting over, banks no
// kills. The tally is wiped when the altar goes quiet (control.src), and paid and erased when the
// champion dies (death.inc).
// The tiers add up, so a 1000-kill bag holds everything below it. Part of the tomes, scrolls and
// stat potions, and all the presents and vanity tokens, moved here from the champion's corpse
// (nlootgroup.cfg lootgroups 150 and 151).
const CHAMP_BAG_MIN_KILLS := 150;
const CHAMP_CREDIT_WINDOW := 60;	// minutes; a spawn's CreditWindow in spawns.cfg overrides it
const CHAMP_BAG_GRAPHIC := 0x0E76;
const CHAMP_REWARD_COLOR := 53;

// The kill counts at which the bag grows (GiveChampionBag), for the milestone messages and .champkills.
function ChampionBagTiers()
	return array{CHAMP_BAG_MIN_KILLS, 300, 500, 750, 1000};
endfunction

// The credit window of the altar's spawn, in minutes.
function ChampionCreditWindow(altar)

	var cfg := ReadConfigFile(":champspawns:spawns");
	var window := CInt(GetConfigInt(cfg[GetObjProperty(altar, "spawn")], "CreditWindow"));
	if(window <= 0)
		window := CHAMP_CREDIT_WINDOW;
	endif
	return window;

endfunction

// The first minute (systime / 60) whose kills still count on the altar's tally. The window ends now,
// or when the champion appeared once it has.
function ChampionCreditStart(altar)

	var ending := CInt(GetObjProperty(altar, "ChampionAt"));
	if(!ending)
		ending := POLCore().systime;
	endif
	return CInt(ending / 60) - ChampionCreditWindow(altar) + 1;

endfunction

// A character's tally entry as {minute, kills} buckets, oldest first (death.inc). An entry from an
// earlier Patch 1.1.5 build, {kills, systime of the last kill}, becomes one bucket at that kill. A
// bare count from before Patch 1.1.5 has no time and becomes one bucket at now_minute, so an altar
// that was mid-run at the deploy still pays for it.
function ChampionTallyBuckets(entry, now_minute)

	if(TypeOf(entry) == "Integer")
		if(entry > 0)
			return array{array{now_minute, entry}};
		endif
		return array{};
	elseif(TypeOf(entry) != "Array")
		return array{};
	elseif(entry.size() and TypeOf(entry[1]) == "Integer")
		return array{array{CInt(CInt(entry[2]) / 60), CInt(entry[1])}};
	endif
	return entry;

endfunction

// The kills in buckets from start_minute on.
function ChampionKillsSince(buckets, start_minute)

	var kills := 0;
	foreach bucket in buckets
		if(CInt(bucket[1]) >= start_minute)
			kills := kills + CInt(bucket[2]);
		endif
	endforeach
	return kills;

endfunction

// The altar has gone quiet (control.src): every kill on its tally is lost. Online characters who
// had kills inside the window are told.
function WipeChampionTally(altar)

	var players := GetObjProperty(altar, "players");
	SetObjProperty(altar, "players", dictionary);
	if(TypeOf(players) != "Dictionary")
		return;
	endif

	var start := ChampionCreditStart(altar);
	var now_minute := CInt(POLCore().systime / 60);
	foreach serial in (players.keys())
		if(ChampionKillsSince(ChampionTallyBuckets(players[serial], now_minute), start))
			var who := SystemFindObjectBySerial(CInt(serial));
			if(who and who.connected)
				SendSysMessage(who, "The champion altar has gone quiet: your kills toward a Champion Reward Bag are lost.", FONT_NORMAL, 33);
			endif
		endif
	endforeach

endfunction

function GiveRewardsToPlayers(altar)

	var players := GetObjProperty(altar, "players");
	if(TypeOf(players) != "Dictionary")
		return;
	endif

	// An offline player's bag goes to their bank box.
	set_script_option(SCRIPTOPT_CAN_ACCESS_OFFLINE_MOBILES, 1);

	var start := ChampionCreditStart(altar);
	var now_minute := CInt(POLCore().systime / 60);
	foreach serial in (players.keys())
		var kills := ChampionKillsSince(ChampionTallyBuckets(players[serial], now_minute), start);
		if(kills)
			var who := SystemFindObjectBySerial(CInt(serial), SYSFIND_SEARCH_OFFLINE_MOBILES);
			if(who)
				if(kills >= CHAMP_BAG_MIN_KILLS)
					GiveChampionBag(who, kills);
				elseif(who.connected)
					SendSysMessage(who, "You slew " + kills + " of the champion's minions. It takes " + CHAMP_BAG_MIN_KILLS + " to earn a Champion Reward Bag.", FONT_NORMAL, CHAMP_REWARD_COLOR);
				endif
			endif
		endif
	endforeach

endfunction

// Builds the bag for this many kills, in the backpack of an online player or else in the bank box.
function GiveChampionBag(who, kills)

	var tomes := 0, scrolls := 0, stats := 0, tokens := 0, presents := 0;
	if(kills >= 150)
		scrolls := scrolls + 1;
		tokens := tokens + 1;
		presents := presents + 1;
	endif
	if(kills >= 300)
		scrolls := scrolls + 1;
		tokens := tokens + 1;
	endif
	if(kills >= 500)
		stats := stats + 1;
	endif
	if(kills >= 750)
		tomes := tomes + 1;
	endif
	if(kills >= 1000)
		tomes := tomes + 1;
		stats := stats + 1;
		tokens := tokens + 2;
		presents := presents + 1;
	endif

	var bag := 0;
	var in_bank := 0;
	if(who.connected)
		bag := CreateItemInContainer(who.backpack, CHAMP_BAG_GRAPHIC, 1);
	endif
	if(!bag)
		var bankbox := FindBankBox(who);
		if(bankbox)
			bag := CreateItemInContainer(bankbox, CHAMP_BAG_GRAPHIC, 1);
			in_bank := 1;
		endif
	endif
	if(!bag)
		SysLog("Champion reward bag for " + who.name + " (" + Hex(who.serial) + ", " + kills + " kills) could not be created: " + bag.errortext);
		return 0;
	endif
	bag.name := "A Champion Reward Bag";
	bag.color := RandomInt(3000);

	var rewards := array{};
	AddChampionReward(rewards, "PowerTome", tomes);
	AddChampionReward(rewards, "TranscendScroll", scrolls);
	AddChampionReward(rewards, "StatPotion", stats);
	AddChampionReward(rewards, "vanitytoken", tokens);
	var i;
	for(i := 1; i <= presents; i := i + 1)
		// The champions' old ChampionPresents group: gift1-3, equally likely.
		rewards.append("gift" + (RandomInt(3) + 1));
	endfor

	// A backpack can take the empty bag but not all of its contents (weight or item limit). The
	// bag then moves to the bank box and the rest is created there.
	var missing := FillChampionBag(bag, rewards);
	if(missing.size() and !in_bank)
		var bank := FindBankBox(who);
		if(bank and MoveItemToContainer(bag, bank))
			in_bank := 1;
			missing := FillChampionBag(bag, missing);
		endif
	endif
	if(missing.size())
		SysLog("Champion reward bag for " + who.name + " (" + Hex(who.serial) + ", " + kills + " kills) is missing: " + missing);
	endif

	if(who.connected)
		if(in_bank)
			SendSysMessage(who, "Your backpack is full, so your Champion Reward Bag was placed in your bank box.", FONT_NORMAL, CHAMP_REWARD_COLOR);
		else
			PlayRewardFX(who);
		endif
		SendSysMessage(who, "You slew " + kills + " of the champion's minions.", FONT_NORMAL, CHAMP_REWARD_COLOR);
	endif
	return bag;

endfunction

// One entry per item, as the loot code does: these items don't stack.
function AddChampionReward(byref rewards, objname, amount)

	var i;
	for(i := 1; i <= amount; i := i + 1)
		rewards.append(objname);
	endfor

endfunction

// Creates each reward in the bag and returns the ones that could not be created.
function FillChampionBag(bag, rewards)

	var missing := array{};
	foreach objname in rewards
		if(!CreateItemInContainer(bag, objname, 1))
			missing.append(objname);
		endif
	endforeach
	return missing;

endfunction

function PlayRewardFX(who)
  SendSysMessage(who, "As the champion lets out its final breath, a curious bag begins to materialize in your backpack.", FONT_NORMAL, 53);
  PlayObjectCenteredEffect(who, 0x3735, 0x1, 20);
  PlaySoundEffect(who, 0x5D0);
endfunction
