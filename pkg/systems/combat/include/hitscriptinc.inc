use uo;
use os;
use util;
use polsys;
use cfgfile;
use unicode;
use attributes;

include "include/client";
include "include/dotempmods";
include "include/classes";
include "include/damages";
//include "include/bitwise";
include "include/attributes";
//include ":lootlottery:storedamage";
include "include/skillpoints";

var combat_settingscfg := ReadConfigFile(":combat:settings");

// The weapon's elemental damage for this hit, { {element_ID, amount}, ... }. RecalcPhysicalDmg()
// works it out, DealDamage() applies it next to the physical damage, after the PvP / No-PK checks.
// Applying it inside RecalcPhysicalDmg() let it kill the defender before those checks: a dead NPC is
// destroyed, its isa() reads an error, and DealDamage() took it for a player and dropped the
// attacker out of war mode in a No-PK area (Bow of the Air Element, War Fork of the Water Element).
var g_pending_elemental := array{};

function GetSlayMultiplier(weapon, defender)

	var slaytype := GetObjProperty(weapon, "SlayType");
	if(!slaytype)
		return 1;
	endif

	if(slaytype == "WhoKnows")
		case(RandomInt(16))
			0:	slaytype := "Slime";
			1:	slaytype := "Ratkin";
			2:	slaytype := "Plant";
			3:	slaytype := "Animal";
			4:	slaytype := "Beholder";
			5:	slaytype := "Orc";
			6:	slaytype := "Terathan";
			7:	slaytype := "Ophidian";
			8:	slaytype := "Animated";
			9:	slaytype := "Gargoyle";
			10:	slaytype := "Troll";
			11:	slaytype := "Giantkin";
			12:	slaytype := "Elemental";
			13:	slaytype := "Undead";
			14:	slaytype := "Daemon";
			15:	slaytype := "Dragonkin";
		endcase
	endif

	var def_type := GetObjProperty(defender, "Type");
	foreach creature in SplitWords(slaytype)
		if(def_type == creature)
			return 2;
		elseif((creature == "Human") and !defender.npctemplate)
			return 1.5;
		endif
	endforeach

	return 1;

endfunction

// 2026-12-24: 1 when a No-PK or safe area keeps this attacker from hurting this defender: both are
// players, or the attacker is a player's pet, summon or hireling (sparring with its own master is
// fine). For the hit scripts' own effects too. Reads only, never touches war mode.
function IsPvPBlockedByArea( attacker, defender )

	if( defender.isa(POLCLASS_NPC) || defender == attacker || attacker.cmdlevel )
		return 0;
	endif

	if( attacker.isa(POLCLASS_NPC) )
		var owner := FindMaster( attacker );
		// .serial, because an offline master's reference reads as false
		if( !owner.serial )
			return 0;
		endif
		if( owner.isa(POLCLASS_NPC) || owner.cmdlevel || owner.serial == defender.serial )
			return 0;
		endif
	endif

	if( PvpOffAt( attacker ) || PvpOffAt( defender ) )
		return 1;
	endif
	return 0;

endfunction

function RecalcDmg( attacker, defender, weapon, armor, byref basedamage, piercing := 0 )

	//Print("In RecalcDmg with basedamage: " + basedamage);

	// 2026-12-24: a player's pet, summon or hireling keeps the area rule too
	if( attacker.isa(POLCLASS_NPC) )
		if( IsPvPBlockedByArea( attacker, defender ) )
			return 0;
		endif
	endif

	var noPKatk := GetObjProperty(attacker, "NOPKAREA");
	var noPKdef := GetObjProperty(defender, "NOPKAREA");

	var _any_npc := 0;
	if(attacker.isa(POLCLASS_NPC) || defender.isa(POLCLASS_NPC))
		_any_npc := 1;
	endif

	if((!attacker.cmdlevel && !_any_npc && defender != attacker) && (noPKatk || noPKdef))
		attacker.setwarmode(0);
		defender.setwarmode(0);
		return;
	endif

	var noSAatk := GetObjProperty(attacker, "InSafeArea");
	var noSAdef := GetObjProperty(defender, "InSafeArea");

	if((!attacker.cmdlevel && !_any_npc && defender != attacker) && (noSAatk || noSAdef))
		if(!Getobjproperty(attacker, "pvping"))
			attacker.setwarmode(0);
		endif
		if(!Getobjproperty(defender, "pvping"))
			defender.setwarmode(0);
		endif
		return;
	endif

	if( !GetObjProperty( weapon, "Astral" ) )
		return RecalcPhysicalDmg( attacker , defender , weapon , armor , basedamage , piercing );
	else
		return RecalcAstralDmg( attacker , defender , weapon , armor , basedamage , piercing );
	endif

endfunction


function RecalcPhysicalDmg( attacker, defender, weapon, armor, byref basedamage, piercing := 0 )

	//Print("In RecalcPhysicalDmg with basedamage: " + basedamage);

	var rawdamage;
	var absorbed;
	var ar := defender.ar;

   	if( !ar )
    	ar := 0;
    endif

	if(DEBUG_MODE)
		SendSysMessage(attacker, "MY opponents AR is: "+ar, FONT_NORMAL, 2601 );
	endif

	var slayerMultiply := GetSlayMultiplier(weapon, defender);

	if(DEBUG_MODE && slayerMultiply > 1)
		SendSysMessage(attacker, "Slayer Multiplier: "+slayerMultiply, FONT_NORMAL, 2601 );
	endif

	basedamage := basedamage * slayerMultiply;

	if(!attacker.isA(POLCLASS_NPC) && (GetObjProperty(attacker , CLASSEID_THIEF) || GetObjProperty(attacker , CLASSEID_MAGE) || GetObjProperty( attacker , CLASSEID_BARD)))
		if(weapon.graphic in ClassWeapons(GetClass(attacker)))
			basedamage := CalcPhysicalDamage( attacker, defender, weapon, basedamage );
		else
			if(DEBUG_MODE)
				PrintTextAbovePrivate( attacker, "[WARNING] Not using a class weapon so I won't do any damage.", attacker );
			endif
			basedamage := 0;
			return basedamage;
		endif
	else
		basedamage := CalcPhysicalDamage( attacker, defender, weapon, basedamage );
	endif

	//Start Elemental Damage calculations (applied later by DealDamage, see g_pending_elemental)
	g_pending_elemental := array{};
	var ElementalDamage := GetObjProperty(weapon, "ElementalDamage");
	if (ElementalDamage)
		var totalelemental := 0;
		var physdamage := basedamage; // save initial basedamage value
		var has_physical := 0;
		ElementalDamage := SplitWords(ElementalDamage, " ");
		foreach element in ElementalDamage
			var split_element := SplitWords(element, ":");
			var element_ID;
			case(split_element[1])
				"FIRE"		: element_ID := 0x0001;
				"AIR"		: element_ID := 0x0002;
				"EARTH"		: element_ID := 0x0004;
				"WATER"		: element_ID := 0x0008;
				"NECRO"		: element_ID := 0x0010;
				"HOLY"		: element_ID := 0x0020;
				"POISON"	: element_ID := 0x0040;
				"ACID"		: element_ID := 0x0080;
				"PHYSICAL"	: element_ID := 0x0100;
				"MAGIC"		: element_ID := 0x0200;
				"ASTRAL"	: element_ID := 0x0400;
				"NO_RESIST"	: element_ID := 0x0800;
			endcase
			var dmg_amount := physdamage * Cint(split_element[2])/100.0;
			totalelemental += dmg_amount; // add up to check if we'll still do physical later
			if (element_ID == 0x0100)
				basedamage := dmg_amount; // modify physical to pass onto the rest of hitscript
				has_physical := 1;
				continue;
			endif
			g_pending_elemental.append( array{ element_ID, dmg_amount } );
		endforeach
		if (!has_physical) // if no physical damage was specified, it'll process the remainder as physical
			basedamage := Max(basedamage - totalelemental, 0);
		endif
	endif

	if( !piercing )
		if(DEBUG_MODE)
			SendSysMessage( attacker, "Basedamage before absorption is: "+basedamage, FONT_NORMAL, 2569 );
		endif
		rawdamage := GetShieldAbsorption( attacker , defender , weapon , basedamage );
		absorbed  := ArAbsorptionCalc(ar, basedamage);
		CheckEquipmentDamage(defender, armor);
	else
		rawdamage := basedamage;
		absorbed  := 0;
	endif

	rawdamage -= absorbed;


	if(DEBUG_MODE)
		SendSysMessage(attacker, "He absorbed: "+absorbed+ " damage.", FONT_NORMAL, 2567 );
		SendSysMessage( attacker, "Damage after absorption is: "+rawdamage, FONT_NORMAL, 2573 );
	endif
	rawdamage := ModByProt( defender , rawdamage );
	if( rawdamage < 0 )
		rawdamage := 0;
	endif

	if( weapon.attribute == ATTRIBUTEID_MACEFIGHTING )
		MaceHit( attacker , defender , armor );
	endif

	if(DEBUG_MODE)
		SendSysMessage(attacker, "Damage dealt: "+rawdamage, FONT_NORMAL, 2595 );
	endif

	return CInt( rawdamage );

endfunction


function RecalcAstralDmg( attacker, defender, weapon, armor, byref basedamage, piercing := 0 )

	//Print("In RecalcAstralDmg with basedamage: " + basedamage);

	var rawdamage;
	weapon := weapon;
	var absorbed := 0;

	var ar := CInt( GetObjProperty( armor , "Astral" ) ) * 25 * CInt( armor.ar );

	basedamage := basedamage
		* ((GetEffectiveSkill( attacker , SKILLID_SPIRITSPEAK ) + 50.0 + (GetIntelligence(attacker) * 0.2)) * 0.01)
		/ ((GetEffectiveSkill( attacker , SKILLID_TACTICS ) + 50.0 + (GetStrength(attacker) * 0.2)) * 0.01);

	AwardRawSkillPoints( attacker, SKILLID_EVALINT, 30 );
	AwardRawSkillPoints( attacker, SKILLID_SPIRITSPEAK, 30 );

	if( defender.isa(POLCLASS_NPC) )
		basedamage *= ClasseBonus( attacker , CLASSEID_MAGE );
	else
		var level := GetObjProperty( attacker , CLASSEID_MAGE );
		if( level )
			level := level - 2;
			if( level >= 1 )
				basedamage *= ClasseBonusByLevel( level );
			endif
		endif
	endif

	if( GetObjProperty( attacker , CLASSEID_WARRIOR ) )
		if( !GetObjProperty( attacker , CLASSEID_MAGE ) )
			basedamage /= ClasseBonus( attacker , CLASSEID_WARRIOR );
		endif
	endif

	if( GetObjProperty( defender , CLASSEID_WARRIOR ) )
		if( !GetObjProperty( defender , CLASSEID_MAGE ) )
			basedamage *= (ClasseBonus( defender , CLASSEID_WARRIOR ) * 5/6);
		endif
	endif

	basedamage *= ( 1 + GetEffectiveSkill( attacker , SKILLID_EVALINT ) * 0.002 );
	rawdamage  := basedamage;

	if( !piercing )

		var meditation := GetEffectiveSkill( defender , SKILLID_MEDITATION );
		meditation := meditation * ClasseBonus( defender , CLASSEID_MAGE );

		if( (Random(100) + 1) <= CInt( meditation * 0.5 ) )

			var resist := GetEffectiveSkill( defender , SKILLID_MAGICRESISTANCE );
			var defint := GetIntelligence(defender);

			AwardRawSkillPoints( defender, SKILLID_MEDITATION, 30 );
			AwardRawSkillPoints( defender, SKILLID_MAGICRESISTANCE, 30 );
			PerformAction(  defender, ANIM_CAST_AREA );
			SendSysmessage( defender, "You successfully block a part of the astral attack." );

			if( GetObjProperty( defender, CLASSEID_MAGE ) )
				rawdamage -= (resist + defint) * 0.25 * ClasseBonus( defender , CLASSEID_MAGE );
			elseif( GetObjProperty( defender, CLASSEID_WARRIOR ) )
				rawdamage -= (resist + defint) * 0.25 / ClasseBonus( defender , CLASSEID_WARRIOR );
			endif

			if( rawdamage < 0 )
				rawdamage := 0;
			endif

		endif

		if( ar )
			absorbed := CInt( ar * (Random(51) + 50) / 100 );
		endif

	endif

	rawdamage -= absorbed;
	rawdamage := rawdamage * 0.5;
	if( rawdamage < 0 )
		rawdamage := 0;
	endif

	return CInt(rawdamage);

endfunction


function CalcPhysicalDamage( attacker, defender, weapon, basedamage )

	//Print("In CalcPhysicalDamage with basedamage: " + basedamage);

	// 2026-12-24: only the Thief formulas below use the class skill average
	var avg_skill				:= 0;
	if( GetObjProperty( attacker, CLASSEID_THIEF ) )
		avg_skill := GetClasseSkillTotal(attacker, GetClass(attacker)) / 8;
	endif
	var level 					:= GetClasseLevel(attacker);
	var defenderlevel			:= GetClasseLevel(defender);

	//================================= Pre Class Calculations ===================================\\
	// Global base damage modifier.
	/* basedamage *= 1.0; */

	// Crafted weapon quality multiplier.
	if( weapon.quality > 1)
		basedamage += (weapon.quality - 1) * 15;
	endif
	// Damaged weapons deal reduced damage
	var hp_percent := CDbl(weapon.hp) / CDbl(weapon.maxhp);
	if (hp_percent < 0.5)
		basedamage *= hp_percent;
	endif

	if(DEBUG_MODE)
		SendSysMessage( attacker, "Basedamage 0: "+basedamage, FONT_NORMAL, 2569 );
	endif
	//======= Class Calculations ====================================== Class Calculations =======\\
	// Archery.
	if( weapon.attribute == ATTRIBUTEID_ARCHERY )
		// Stats increases damage for players, Dex already helps fire rate so STR matters more
		if(!attacker.isA(POLCLASS_NPC))
			basedamage *= 1 + GetStrength(attacker) * 0.0015;
			basedamage *= 1 + GetDexterity(attacker) * 0.0005;
		endif
		if(DEBUG_MODE)
			SendSysMessage( attacker, "Stat Bonus: "+basedamage, FONT_NORMAL, 2569 );
		endif

		if( GetObjProperty( attacker, CLASSEID_RANGER ) || GetObjProperty( attacker, CLASSEID_BARD ) )
			basedamage *= 1 + GetAttribute(attacker, ATTRIBUTEID_ARCHERY) * 0.007;
		elseif( GetObjProperty( attacker, CLASSEID_THIEF ))
			basedamage *= 1 + avg_skill * 0.003;
		elseif(GetObjProperty( attacker, CLASSEID_WARRIOR ) || GetObjProperty( attacker, CLASSEID_BLADESINGER ))
			basedamage *= 1 + GetAttribute(attacker, ATTRIBUTEID_TACTICS) * 0.003;
		elseif(GetObjProperty( attacker, CLASSEID_POWERPLAYER ))
		    var archerySkillLevel := GetAttribute( attacker, ATTRIBUTEID_ARCHERY );
			var tacticsSkillLevel := GetAttribute( attacker, ATTRIBUTEID_TACTICS );
			var averageSkill := ((CDbl(archerySkillLevel + tacticsSkillLevel)) / 2.00);
			basedamage *= 1 + (averageSkill * 0.003);
		elseif(GetObjProperty( attacker, CLASSEID_MYSTIC_ARCHER))
		    var archerySkillLevel := GetAttribute( attacker, ATTRIBUTEID_ARCHERY );
		    var evalIntSkillLevel := GetAttribute( attacker, ATTRIBUTEID_EVALINT );
			var averageSkill := ((CDbl(archerySkillLevel + evalIntSkillLevel)) / 2.00);
			basedamage *= 1 + (averageSkill * 0.005);
		endif
		if(DEBUG_MODE)
			SendSysMessage( attacker, "Skill Bonus: "+basedamage, FONT_NORMAL, 2569 );
		endif
		// Ranger ranged class bonus from lvl 4.
		if(!attacker.isA(POLCLASS_NPC) && (GetObjProperty( attacker, CLASSEID_RANGER ) || GetObjProperty( attacker, CLASSEID_MYSTIC_ARCHER )))
			level := max(0, level-3);
			basedamage *= ClasseSmallBonusByLevel( level );
			if(DEBUG_MODE)
				SendSysMessage( attacker, "Ranger / MA Bonus: "+basedamage, FONT_NORMAL, 2569 );
			endif
		endif
	// Melee
	else
		// Strength increases damage for players, npcs too often have 2k+STR!
		//Jan 2025 Changes
		//Upped Str damage to 0.005 from 0.002
		//Added Paladin damage based on INT to 0.002
		if(!attacker.isA(POLCLASS_NPC))
			basedamage *= 1 + GetStrength(attacker) *0.005;
		endif
		if(DEBUG_MODE)
			SendSysMessage( attacker, "Stat Bonus: "+basedamage, FONT_NORMAL, 2569 );
		endif
		// Skill Bonuses
		if(attacker.isA(POLCLASS_NPC))
		    //Control NPC Skill Damage Bonuses here
			var tacticsSkillLevel := GetAttribute( attacker, ATTRIBUTEID_TACTICS );
			basedamage *=  1 + (tacticsSkillLevel * 0.00025); //avg of +5% pre absorbtion
		else
		    if(GetObjProperty(attacker, CLASSEID_WARRIOR) || GetObjProperty(attacker, CLASSEID_POWERPLAYER))
		    	var anatomySkillLevel := GetAttribute( attacker, ATTRIBUTEID_ANATOMY );
		    	var tacticsSkillLevel := GetAttribute( attacker, ATTRIBUTEID_TACTICS );
				var averageSkill := ((CDbl(anatomySkillLevel + tacticsSkillLevel)) / 2.00);
		    	basedamage *=  1 + (averageSkill * 0.005);
			elseif(GetObjProperty( attacker, CLASSEID_BLADESINGER))
		    	var anatomySkillLevel := GetAttribute( attacker, ATTRIBUTEID_ANATOMY );
		    	var tacticsSkillLevel := GetAttribute( attacker, ATTRIBUTEID_TACTICS );
				var averageSkill := ((CDbl(anatomySkillLevel + tacticsSkillLevel)) / 2.00);
		    	basedamage *=  1 + (averageSkill * 0.00375);
		    elseif(GetObjProperty( attacker, CLASSEID_THIEF) && (weapon.attribute == ATTRIBUTEID_FENCING))
		    	basedamage *= 1 + avg_skill * 0.005;
		    elseif(GetObjProperty(attacker, CLASSEID_PALADIN))
		        var evalIntSkillLevel := GetAttribute( attacker, ATTRIBUTEID_EVALINT );
		    	var tacticsSkillLevel := GetAttribute( attacker, ATTRIBUTEID_TACTICS );
				var averageSkill := ((CDbl(evalIntSkillLevel + tacticsSkillLevel)) / 2.00);
		    	basedamage *=  1 + (averageSkill * 0.002);
		    endif
		endif
		if(DEBUG_MODE)
			SendSysMessage( attacker, "Skill Bonus: "+basedamage, FONT_NORMAL, 2569 );
		endif
		// Attacks vs Players.
		if(attacker.isA(POLCLASS_NPC))
		    //Control NPC Class Damage Bonuses here
		else
		    if( !defender.isA(POLCLASS_NPC) )
		    	if( GetObjProperty( attacker, CLASSEID_WARRIOR ))
		    		level := max(0, level-3);
		    		basedamage *= ClasseSmallBonusByLevel( level );
		    	elseif( level )
		    		level := max(0, level-4);
		    		basedamage *= ClasseSmallBonusByLevel( level );
		    	endif
		    // Attacks vs NPC's.
		    else
		    	if( GetObjProperty( attacker, CLASSEID_WARRIOR ) || GetObjProperty( attacker, CLASSEID_POWERPLAYER ) || GetObjProperty( attacker, CLASSEID_PALADIN ) || GetObjProperty( attacker, CLASSEID_BLADESINGER ))
		    		level := max(0, level-3);
		    		basedamage *= ClasseSmallBonusByLevel( level );
		    	elseif( level )
		    		level := max(0, level-4);
		    		basedamage *= ClasseSmallBonusByLevel( level );
		    	endif
		    endif
		endif
		if(DEBUG_MODE)
			SendSysMessage( attacker, "War/PP/PALA/BS Bonus: "+basedamage, FONT_NORMAL, 2569 );
		endif
		// Warrior/Paladin/Bladesigner class bonus reduction
		if( GetObjProperty(defender, CLASSEID_PALADIN) )
			if( !attacker.isA(POLCLASS_NPC) )
			    defenderlevel := max(0, defenderlevel-1);
			endif

			basedamage := basedamage * (1 - (defenderlevel * 0.05));

			if(DEBUG_MODE)
				SendSysMessage( attacker, "Paladin reduction: "+basedamage, FONT_NORMAL, 2555 );
			endif
		elseif( GetObjProperty( defender, CLASSEID_WARRIOR ) )
			if( !attacker.isA(POLCLASS_NPC) )
				defenderlevel := max(0, defenderlevel-1);
			endif

			basedamage := basedamage * (1 - (defenderlevel * 0.10));

			if(DEBUG_MODE)
				SendSysMessage( attacker, "Warrior reduction: "+basedamage, FONT_NORMAL, 2555 );
			endif
		elseif( GetObjProperty( defender, CLASSEID_BLADESINGER ) )
			if( !attacker.isA(POLCLASS_NPC) )
			    defenderlevel := max(0, defenderlevel-1);
			endif

			basedamage := basedamage * (1 - (defenderlevel * 0.05));

			if(DEBUG_MODE)
				SendSysMessage( attacker, "Bladesinger reduction: "+basedamage, FONT_NORMAL, 2555 );
			endif
		elseif( GetObjProperty( attacker, CLASSEID_MAGE ) ) // Mage damage reduction.
			basedamage := basedamage / ClasseSmallBonusByLevel( level );
			if(DEBUG_MODE)
				SendSysMessage( attacker, "Mage reduction: "+basedamage, FONT_NORMAL, 2555 );
			endif
		endif

		// Mage increased damage received.
		if( GetObjProperty( defender, CLASSEID_MAGE ) )
			basedamage := CInt( basedamage * 1.5 );
			// Warrior deals more damage towards mage.
			if( GetObjProperty( attacker, CLASSEID_WARRIOR ))
				basedamage := CInt( basedamage * 1.1 );
			endif
			if(DEBUG_MODE)
				SendSysMessage( attacker, "Mage increase: "+basedamage, FONT_NORMAL, 2555 );
			endif
		endif
	endif
	//================================= Global changes ===================================\\
	// Physical PvP slowdown.
	// if(DEBUG_MODE)
	// 	if( !defender.isA(POLCLASS_NPC) && GetGlobalProperty("ReducePhysical"))
	// 		basedamage *= GetGlobalProperty("ReducePhysical");
	// 	endif
	// else
		// A pet, summon or Warrior for Hire hitting a player counts as its master, as in
		// ApplyTheDamage(): a player's pet takes the same PvP cuts as the player.
		var pvp_attacker := attacker;
		if( attacker.isA(POLCLASS_NPC) )
			var master := FindMaster(attacker);
			if( master )
				pvp_attacker := master;
			endif
		endif
		if( !pvp_attacker.isA(POLCLASS_NPC) && !defender.isA(POLCLASS_NPC))
			//if( !defender.isA(POLCLASS_NPC))
				//Print("Applying PvP Physical reduction. Basedamage is: " + basedamage);
				basedamage := CInt( basedamage * 0.4 );
				//Print("Basedamage after PvP Physical reduction is: " + basedamage);
			//endif
		endif
	// endif

	// Ranged distance calculations for players only.
	if(!attacker.isA(POLCLASS_NPC))
		basedamage := DistanceCheck(attacker, defender, weapon, basedamage);
		if(DEBUG_MODE)
			SendSysMessage( attacker, "Distance: "+basedamage, FONT_NORMAL, 2569 );
		endif
	endif

	return basedamage;

endfunction


function MaceHit( attacker, defender, armor)

	var loss := Random(2) + 1;
	if(!attacker.isA(POLCLASS_NPC))
		if(loss > GetStamina(defender) )
			SetStamina(defender, 0);
		else
			SetStamina(defender, GetStamina(defender)-loss);
		endif
	else
		if(Random(100) < 5)
			if(loss > GetStamina(defender) )
				SetStamina(defender, 0);
			else
				SetStamina(defender, GetStamina(defender)-loss);
			endif
		endif
	endif
	//extra armor damage!
	CheckEquipmentDamage(defender, armor);

endfunction


function ModByProt( defender, basedamage )

	var physicalprot := GetPhysicalProtection( defender );
	if( !physicalprot )
		return basedamage;
	else
		basedamage *= ( 1 - physicalprot * 0.05 );
		return basedamage;
	endif

endfunction


function GetShieldAbsorption( attacker, defender, weapon, basedamage )

	var defender_level 	:= GetClasseLevel(defender);
   	var shield_defender := GetEquipmentByLayer( defender, LAYER_HAND2 );
	var weapon_defender;

    if( !shield_defender.IsA( POLCLASS_ARMOR ) )
    	weapon_defender := GetEquipmentByLayer( defender, LAYER_HAND2 );
    	if( !weapon_defender.IsA( POLCLASS_WEAPON ) )
    		weapon_defender := GetEquipmentByLayer( defender, LAYER_HAND1 );
    	endif
    endif

	if( shield_defender.IsA( POLCLASS_ARMOR ) || weapon_defender.IsA( POLCLASS_WEAPON ) )
		var parry_chance := GetAttribute( defender, ATTRIBUTEID_PARRY );
		var parry_roll := ( RandomInt( 750 ) + 1 );

		parry_chance := CInt( parry_chance * ClasseBonusByLevel( defender_level ) );

		if( ( parry_chance < 35 ) && shield_defender.IsA( POLCLASS_ARMOR ) )
			AwardSkillPoints( defender, SKILLID_PARRY, 7 );
		endif

		if( parry_roll <= parry_chance )
			var absorbed := 0;
			if( shield_defender.IsA( POLCLASS_ARMOR ) )

				if( weapon.attribute == ATTRIBUTEID_ARCHERY )
					absorbed := CInt( shield_defender.ar / 2 );
					SendSysMessage( defender, "You successfully deflected the arrow." );
					SendSysMessage( attacker, "Your opponent deflected the arrow with their shield." );
					PerformAction( defender, ANIM_ATTACK_XBOW );
					AwardSkillPoints( defender, SKILLID_PARRY, 20 );
				else
					absorbed := CInt( shield_defender.ar / 2 );
					SendSysMessage( defender, "You successfully parry the attack." );
					SendSysMessage( Attacker, "Your opponent parried the attack." );
					PerformAction( defender, ANIM_ATTACK_XBOW );
					AwardSkillPoints( defender, SKILLID_PARRY, 20 );
				endif
				//Print($"Shield Absorbed " + absorbed);
				CheckEquipmentDamage(defender, shield_defender);
			elseif( weapon_defender.IsA( POLCLASS_WEAPON ) )
				var weapcfg := ReadConfigFile( ":*:itemdesc" );
				if( weapcfg[weapon_defender.objtype].CanWeaponParry == 1 )
					absorbed := CInt( weapcfg[weapon_defender.objtype].WeaponParryChance / 2 );
					//Print($"Weapon Absorbed " + absorbed);
					SendSysMessage( defender, "You successfully parry the attack." );
					SendSysMessage( Attacker, "Your opponent parried the attack." );
					PerformAction( defender, ANIM_ATTACK_XBOW );
					AwardSkillPoints( defender, SKILLID_PARRY, 20 );
				else
					absorbed := 0;
					//Print($"Non-Parry Weapon Absorbed " + absorbed);
					//SendSysMessage( defender, "You shouldnt be able to parry the attack." );
				endif
				CheckEquipmentDamage(defender, weapon_defender);
			endif

			//damage shield chance on parry

			//Print($"Base Damage " + basedamage);
			basedamage -= absorbed;

			if( basedamage < 0 )
				basedamage := 0;
			endif
			//Print($"Base Damage after absorb " + basedamage);
			if(DEBUG_MODE)
				PrintTextAbovePrivate( defender , "I parried this much damage: "+absorbed, defender );
				SendSysMessage( attacker, "Basedamage after shieldparry: "+basedamage, FONT_NORMAL, 2569 );
			endif

      	endif
    endif

	return basedamage;

endfunction


function WFHDamageMultiplier(propname)

	var val := GetGlobalProperty(propname);
	if (!val)
		val := 1.0;
	endif
	return val;

endfunction

// Warrior for Hire damage moderation (Patch 1.1.4, ported from ZH3.0), isolated here so
// DealDamage() itself stays free of template-specific branching. Halves damage between a WFH
// and its own master in both directions (sparring), and applies the .setwfhdamage NPC/Boss
// multipliers otherwise.
function WFHModifyDamage(attacker, defender, rawdamage)

	// Each master read once and compared only when set; an absent CProp and an errored
	// serial compared equal, halving hits on masterless warriors (ZH3.0 3.1.4).
	var attacker_master := 0;
	if (attacker.npctemplate == "warriorforhire")
		attacker_master := CInt(GetObjProperty(attacker,"master"));
	endif
	var defender_master := 0;
	if (defender.npctemplate == "warriorforhire")
		defender_master := CInt(GetObjProperty(defender,"master"));
	endif

	if (attacker.npctemplate == "warriorforhire")
		if (attacker_master and attacker_master == defender.serial)
			rawdamage := CInt(rawdamage / 2);
		elseif (defender.isa(POLCLASS_NPC))
			if (GetObjProperty(defender,"Boss") or GetObjProperty(defender,"SuperBoss"))
				rawdamage := CInt(rawdamage * WFHDamageMultiplier("WFHDamageToBosses"));
			else
				rawdamage := CInt(rawdamage * WFHDamageMultiplier("WFHDamageToNPCs"));
			endif
		endif
	elseif (defender_master and defender_master == attacker.serial)
		rawdamage := CInt(rawdamage / 2);
	elseif (defender.npctemplate == "warriorforhire" and attacker.isa(POLCLASS_NPC))
		if (GetObjProperty(attacker,"Boss") or GetObjProperty(attacker,"SuperBoss"))
			rawdamage := CInt(rawdamage * WFHDamageMultiplier("WFHDamageFromBosses"));
		else
			rawdamage := CInt(rawdamage * WFHDamageMultiplier("WFHDamageFromNPCs"));
		endif
	endif

	return rawdamage;

endfunction

// Applies the elemental damage RecalcPhysicalDmg() worked out for this hit, once.
function ApplyPendingElementalDamage( attacker, defender )

	var pending := g_pending_elemental;
	g_pending_elemental := array{};
	foreach entry in pending
		ApplyElementalDamageNoResist( defender, attacker, entry[2], entry[1] );
	endforeach

endfunction

function DealDamage( attacker, defender, weapon, armor, basedamage, rawdamage )

	//Print("In DealDamage with basedamage: " + basedamage);

	// 2026-12-24: the same area rule as in RecalcDmg() for a player's pet, summon or hireling
	if( attacker.isa(POLCLASS_NPC) )
		if( IsPvPBlockedByArea( attacker, defender ) )
			return;
		endif
	endif

	// Warrior for Hire damage moderation - applied before any routing (astral/onhit/normal)
	// so it covers every downstream path, not just the plain ApplyTheDamage() case.
	rawdamage := WFHModifyDamage(attacker, defender, rawdamage);

	var noPKatk := GetObjProperty(attacker, "NOPKAREA");
	var noPKdef := GetObjProperty(defender, "NOPKAREA");

	var _any_npc := 0;
	if(attacker.isa(POLCLASS_NPC) || defender.isa(POLCLASS_NPC))
		_any_npc := 1;
	endif

	if((!attacker.cmdlevel && !_any_npc && defender != attacker) && (noPKatk || noPKdef))
		attacker.setwarmode(0);
		defender.setwarmode(0);
		return;
	endif

	if (Getobjproperty(defender, "LottoDrops"))
		StoreDamage(attacker, defender, rawdamage);
	endif

	// The weapon's elemental damage lands here, after the checks above. Before the poison block on
	// purpose: a Cursed poisoned weapon swaps defender to the attacker there, and an empty poison
	// charge returns early; neither ever changed who took the elemental damage.
	ApplyPendingElementalDamage( attacker, defender );

	if( !GetObjProperty( weapon, "Astral" ) )
		var poisoned := GetObjProperty( weapon   , "SkillPoisoned" );
		var reactive := GetObjProperty( defender , "ReactiveArmor" );
		var onhit    := GetObjProperty( armor    , "OnHitScript" );
		var psnboost := GetClasseLevel(attacker);
		var plvl := poisoned;

		// Check if range exceeds maximum range to poison someone.
		var dist := Distance( attacker, defender );
		if(dist <= 14)
			//Check if the item was poisoned by someone
			if(GetObjProperty( weapon , "SkillPoisoned" ) /* && GetObjProperty( attacker , CLASSEID_THIEF ) */)
				var charges := CInt( GetObjProperty( weapon, "PoisonCharges" ));

				if( !charges )
					// No charges left (a weapon saved at 0, or poisoned without any): clear the poison and
					// skip only the poisoning. This used to return here, so that swing also lost its
					// physical damage, the target's reactive armor and the armor's on-hit script.
					EraseObjProperty( weapon, "PoisonCharges" );
					EraseObjProperty( weapon , "SkillPoisoned" );
					IncRevision(weapon);
				else
					if(GetObjProperty( weapon, "Cursed"))
						defender := attacker;
					endif

					if(!GetObjProperty( defender , "poison"))
						if( charges > 1 )
							SetObjProperty( weapon, "PoisonCharges", charges - 1 );
						else
							// Last charge used: clear it now so the weapon never sits at 0 charges.
							EraseObjProperty( weapon, "PoisonCharges" );
							EraseObjProperty( weapon , "SkillPoisoned" );
						endif
					endif
					IncRevision(weapon);
					if( GetObjProperty( attacker , CLASSEID_THIEF ) )
						if( defender.isa(POLCLASS_NPC) )
							SetObjProperty( defender , "poisonnpc" , 1 );
						endif
					endif

					var maxx := plvl + psnboost;
					if(maxx >= 9)
						maxx := 9;
					endif

					if( !GetObjProperty( attacker , CLASSEID_THIEF ) )
						SetPoison( defender, plvl, "You have been poisoned by " + attacker.name + ".", attacker );
					else
						SetPoison( defender, maxx, "You have been poisoned by " + attacker.name + ".", attacker );
					endif
				endif
			endif
		else
			if(DEBUG_MODE)
				PrintTextAbovePrivate( attacker , "I've exceeded the range to poison someone!" , attacker );
			endif
		endif

		//Check if reactive armor spell is on
		if( reactive )
			EraseObjProperty( defender , "ReactiveArmor" );
			EraseObjProperty( defender , "#ReactiveArmorPid" );
			BuffOff( defender , "reactivearmor" );
			start_script( ":combat:reactivearmoronhit" , { attacker, defender, basedamage, rawdamage, reactive} );
		endif

		//Check if the armor have an on hit script and launch it
		if( onhit )
			start_script( onhit , {attacker, defender, weapon, armor, basedamage, rawdamage} );
		else
			ApplyTheDamage( defender , attacker , rawdamage );
		endif
	else
		ApplyTheAstralDamage( defender , attacker , rawdamage );
	endif

endfunction


function DestroyEquipment( who, item )

	// Wrestling, core error
	if (item.objtype == 0x1F020)
		return 0;
	endif

	var cursed := GetObjProperty( item , "Cursed" );

	if( cursed )
		SetObjProperty( item , "Cursed" , 3 );
	endif

	if( who.backpack )
		MoveItemToContainer( item , who.backpack );
	endif

	if( !who.isa(POLCLASS_NPC) )
		SendSysMessage(who, "Your "+item.desc+" has been destroyed!", FONT_NORMAL, 2595);
	else
		if( item.attribute )
			PrintTextAbove( who , who.name + " seems exhausted and can barely hit anyone anymore!" );
		elseif(item.ar)
			PrintTextAbove( who , who.name + "'s defenses have been penetrated, making it easier to hit vital parts!" );
		endif
	endif

	DestroyItem( item );

endfunction


function DistanceCheck(attacker, defender, weapon, basedamage)

	if( weapon.attribute == ATTRIBUTEID_ARCHERY )
		// Range limit exceeded = 1/4th damage
		var dist := Distance( attacker, defender );
		if( (dist < 1) || (dist > 14 ) )
			basedamage *= 0.25;
		elseif(dist == 1)
			basedamage *= 0.5;
		endif
	endif

	return basedamage;

endfunction


function ArAbsorptionCalc( ar, basedamage, divider := 5, multiplier := 0.05, exponent := 0.5 )

    var percent := Pow(( ar / divider ), exponent) * multiplier;

    if( percent >= 1.0 )
    	percent := 0.99;
    endif

    var absorbed := basedamage * percent;

    return absorbed;

endfunction

function CheckEquipmentDamage(who, item);
	if(!item)
		return 0;
	endif

	var equip_elem;
	if (item.isa(POLCLASS_WEAPON))
		equip_elem := combat_settingscfg["Weapons"];
	elseif (item.layer <3)
		equip_elem := combat_settingscfg["Parry"];
	else
		equip_elem := combat_settingscfg["Armor"];
	endif

	if (RandomInt(800) < equip_elem.WearChance )
		item.hp -= 1;
		IncRevision(item);
		if ( item.hp <= 1 )
			DestroyEquipment( who, item );
		endif
	endif

endfunction
