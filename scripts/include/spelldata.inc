//////////////////////////////////////////////////////////////////////////////////
//										//
//	spelldata.inc : 							//
//										//
//	This file include all the constant related to existing spells, as	//
//	well as useful fuction about spells. The first line of each spell	//
//	is the spellid, then his SFX anf finally his FX				//
//										//
//////////////////////////////////////////////////////////////////////////////////
use uo;
use os;
use util;
use basic;
use cfgfile;
use polsys;

//include "include/client";
include "include/random";
include "include/eventid";
include "include/classes";
include "include/damages";
//include "include/areas";
include "include/skillpoints";
include "include/attributes";
include "include/difficulty";
//include ":lootlottery:storedamage";
include "include/math";
include "include/buffs";


////////////////////////////////
// Spell functions' constants //
////////////////////////////////


// TryToCast return values
const IN_ANTIMAGIC_AREA := 1;
const INTERRUPTED       := 2;
const INVALID_EQUIPMENT := 3;
const NO_REGS           := 4;
const NO_MANA           := 5;
const NO_SKILL          := 6;
const SUCCESS           := 7;


// Casting options
const CASTINGOPT_PROP_NAME      := "CastingOpts";
const PERM_CASTINGOPT_PROP_NAME := "PermCastingOpts";
const CASTINGOPT_ANY_EQUIPMENT  := "ANYEQUIP";
const CASTINGOPT_NO_WORDS       := "NOWORDS";
const CASTINGOPT_NO_DELAY       := "NODELAY";
const CASTINGOPT_NO_REAGENTS    := "NOREGS";
const CASTINGOPT_NO_MANA        := "NOMANA";
const CASTINGOPT_NO_SKILL_CHECK := "NOSKILL";
const CASTINGOPT_SCROLL_SKILL_GAIN := "SCROLLGAIN";
const CASTINGOPT_USE_SCROLL 	:= "USESCROLL";

// CalcSpellDamage options
const SINGLE_TARGET_SPELL := 0;
const AREA_EFFECT_SPELL   := 1;

const SPELL_DAMAGES_MAGERY_DIVIDER    := 5;
const SPELL_DAMAGES_ON_PLAYER_DIVIDER := 3;
const SPELL_DAMAGES_CIRCLE_MULTIPLIER := 3; // number of dices to throw per circle
const SPELL_DAMAGES_DICE_TYPE         := 5; // type of dices to throw


// Immunities constants
const IMMUNED	:= 1;
const CURSED	:= 2;


// Elements contants
const FIRE	:= 0x01;
const AIR	:= 0x02;
const EARTH	:= 0x04;
const WATER	:= 0x08;
const NECRO	:= 0x10;
const HOLY	:= 0x20;


// Error messages
const ERROR_MSG_ANTI_MAGIC_AREA		:= "Spells cannot be cast here.";
const ERROR_MSG_FIZZLE				:= "The spell fizzles.";
const ERROR_MSG_INTERRUPTED			:= "You were interrupted during the casting.";
const ERROR_MSG_LOST_CONCENTRATION	:= "You've lost your concentration!";
const ERROR_MSG_NOT_ENOUGH_REAGENTS	:= "Insufficient Reagents.";
const ERROR_MSG_NOT_ENOUGH_MANA		:= "Insufficient Mana.";
const ERROR_MSG_NOT_ENOUGH_SKILL	:= "This spell is above your magical abilities.";
const ERROR_MSG_NOT_IN_SIGHT		:= "You can't see that.";
const ERROR_MSG_WRONG_EQUIPMENT		:= "Your hands must be free to cast spells.";


//////////////////////////////////////////////////////////////////////////////////////////////////
// Spell functions :										//
//	This include all functions from spellrestrictions.inc, plus some more.			//
//	Don't erase the spellrestrictions however, unless you are certain that you changed	//
//	include "include/spellrestrictions" from ALL pkgs that used it.	Some parameters of	//
//	the functions changed however.								//
//////////////////////////////////////////////////////////////////////////////////////////////////


// 2026-12-24: the player against player area rule of ApplyElementalDamage and ApplyPlanarDamage as one call, for
// spells that deal damage without them (healing spells on a player in Liche form). 1 = no damage here.
function IsSpellPvPBlockedByArea( caster, cast_on )

	// 2027-01-01: another player's pet too
	if( cast_on.isa(POLCLASS_NPC) )
		return IsPetPvPBlockedByArea( caster, cast_on );
	endif
	if( cast_on == caster || caster.cmdlevel )
		return 0;
	endif
	if( caster.isa(POLCLASS_NPC) && (!caster.master || caster.master.isa(POLCLASS_NPC)) )
		return 0;
	endif
	if( PvpOffAt(caster) || PvpOffAt(cast_on) )
		return 1;
	endif
	return 0;

endfunction


// unresistable skips Resisted(): no Magic Resistance roll and no class or Eval Int adjustment, so
// only the elemental protection below reduces the damage (champfire, npccastspells.inc).
// prot_percent: the share of the target's elemental protection that counts (champfire uses 50),
// taken before a Mage caster's piercing.
function ApplyElementalDamage( caster, cast_on, circle, dmg, element, unresistable := 0, prot_percent := 100 )

	if(caster.dead) return; endif
	if(cast_on.dead) return; endif
	if(cast_on.hidden) return; endif
	// 2026-12-24: PvpOffAt covers safe areas as well as No-PK areas
	var noPKatk := PvpOffAt(caster);
	var noPKdef := PvpOffAt(cast_on);
	if((!caster.cmdlevel && cast_on.isa(POLCLASS_MOBILE) && !cast_on.isa(POLCLASS_NPC) && cast_on != caster) && (!caster.isa(POLCLASS_NPC) || (caster.master && !caster.master.isa(POLCLASS_NPC))) && (noPKatk || noPKdef))
		return;
	endif
	// 2027-01-01: another player's pet keeps the same rule
	if( IsPetPvPBlockedByArea( caster, cast_on ) )
		return;
	endif

	var resultprot := GetResultingElementalProt( cast_on, element );
	if( prot_percent != 100 )
		resultprot := CInt( resultprot * prot_percent / 100 );
	endif
	//var magebonusdamage := 0;
	//var mageequippedint := 0;
	//var newdamage := 0;

	if( resultprot < 100 )
		if( GetObjProperty( caster , CLASSEID_MAGE ) )
			var level := GetClasseLevel(caster);
			resultprot := resultprot - (level * 3);
			var mage_prot_reduction := Cint(dmg * resultprot / 100);
			dmg := dmg - mage_prot_reduction;
			// foreach thing in ListEquippedItems( caster )
			// 	if( GetObjProperty( thing, "int" ) )
			// 		mageequippedint := mageequippedint + Cint( GetObjProperty( thing, "int" ) );
			// 		//Print("Found item with int: " + thing.desc + " with int value of " + GetObjProperty( thing, "int" ) );
			// 		//Print("Total mage int is now: " + mageequippedint);
			// 	endif
			// endforeach
			//Print("Damage: " + dmg + " Level: " + level + " Mage int: " + mageequippedint);
			// newdamage := mageequippedint / 3  * level / 10;
			// //Print("New damage is " + newdamage);
			// dmg := dmg + newdamage;
			//Print("Damage after mage bonus: " + dmg);
		else
			var prot_reduction := Cint(dmg * resultprot / 100);
			dmg := dmg - prot_reduction;
		endif
		if(DEBUG_MODE)
			PrintTextAbovePrivate( caster , "I've dealt this much Elemental damage: " +dmg, caster );
			PrintTextAbovePrivate( cast_on , "I received this much Elemental damage: " +dmg, cast_on );
		endif

		var final_dmg := dmg;
		if( !unresistable )
			final_dmg := Resisted( caster, cast_on, circle, dmg );
		endif
		ApplyTheDamage( cast_on , caster , final_dmg , DMGID_MAGIC + element );
	else
		// Toadstool - heals x% of the damage that;s over 100. so 120% protection heals 20% of the damage
		var amt := CDbl(resultprot)/100.0;
		HealDamage( cast_on , Cint(dmg * CDbl(amt-1)) );
	endif

endfunction


function ApplyElementalDamageNoResist( on_who, by_who, dmg, element )

	if(by_who.dead) return; endif
	if(on_who.dead) return; endif
	if(on_who.hidden) return; endif
	// 2026-12-24: safe areas count as well as No-PK areas
	var noPKatk := PvpOffAt(by_who);
	var noPKdef := PvpOffAt(on_who);
	if((!by_who.cmdlevel && on_who.isa(POLCLASS_MOBILE) && !on_who.isa(POLCLASS_NPC) && on_who != by_who) && (!by_who.isa(POLCLASS_NPC) || (by_who.master && !by_who.master.isa(POLCLASS_NPC))) && (noPKatk || noPKdef))
		return;
	endif
	// 2027-01-01: another player's pet keeps the same rule
	if( IsPetPvPBlockedByArea( by_who, on_who ) )
		return;
	endif

	var resultprot := GetResultingElementalProt( on_who, element );

	if( resultprot < 100 )
		dmg := dmg - Cint(dmg * resultprot / 100);
		if(DEBUG_MODE)
			PrintTextAbovePrivate( by_who , "I've dealt this much Elemental damage: " +dmg, by_who );
			PrintTextAbovePrivate( on_who , "I received this much Elemental damage: " +dmg, on_who );
		endif
		ApplyTheDamage( on_who , by_who ,dmg, element );
	else
		// Toadstool - heals x% of the damage that;s over 100. so 120% protection heals 20% of the damage
		var amt := CDbl(resultprot)/100.0;
		HealDamage( on_who , Cint(dmg * CDbl(amt-1)) );
	endif

endfunction


function ApplyPlanarDamage( caster, cast_on, circle, dmg, plane )

	if(caster.dead) return; endif
	if(cast_on.dead) return; endif
	if(cast_on.hidden) return; endif
	// 2026-12-24: safe areas count as well as No-PK areas
	var noPKatk := PvpOffAt(caster);
	var noPKdef := PvpOffAt(cast_on);
	if((!caster.cmdlevel && cast_on.isa(POLCLASS_MOBILE) && !cast_on.isa(POLCLASS_NPC) && cast_on != caster) && (!caster.isa(POLCLASS_NPC) || (caster.master && !caster.master.isa(POLCLASS_NPC))) && (noPKatk || noPKdef))
		return;
	endif
	// 2027-01-01: another player's pet keeps the same rule
	if( IsPetPvPBlockedByArea( caster, cast_on ) )
		return;
	endif

	var resultprot := GetResultingPlaneProtection( cast_on, plane );

	if( resultprot < 100 )
		dmg := dmg - Cint(dmg * resultprot / 100);
		ApplyTheDamage( cast_on , caster , Resisted( caster, cast_on, circle, dmg ) , DMGID_MAGIC + plane );
	else
		// Toadstool - heals x% of the damage that;s over 100. so 120% protection heals 20% of the damage
		var amt := CDbl(resultprot)/100.0;
		HealDamage( cast_on , Cint(dmg * CDbl(amt-1)) );
	endif

endfunction


function BurnSelf ( caster , circle )

	if(caster.dead) return; endif

	var dmg;
	var cast_on := caster;
        dmg := CalcSpellDamage( caster , cast_on , circle );
        if( GetObjProperty( caster , CLASSEID_MAGE ) )
        	dmg := Cint( dmg / ClasseBonus( caster , CLASSEID_MAGE ) );
	  elseif( GetObjProperty( caster , CLASSEID_PALADIN ) )
        	dmg := Cint( dmg / ClasseBonus( caster , CLASSEID_PALADIN ) );
        elseif( GetObjProperty( caster , CLASSEID_WARRIOR ) )
        	dmg := Cint( dmg * ClasseBonus( caster , CLASSEID_WARRIOR ) );
        endif

	// 2026-12-24: Resisted() takes the target before the circle; the burn always came to 0
	ApplyRawDamage( caster , Resisted( caster , cast_on , circle , Cint(dmg / 2) ) );

endfunction


function CalcSpellDamage( caster, cast_on, circle, area_spell := SINGLE_TARGET_SPELL )

	if(caster.dead) return 0; endif
	if(cast_on.dead) return 0; endif
	if(cast_on.hidden) return 0; endif
	// 2026-12-24: safe areas count as well as No-PK areas
	var noPKatk := PvpOffAt(caster);
	var noPKdef := PvpOffAt(cast_on);
	if((!caster.cmdlevel && cast_on.isa(POLCLASS_MOBILE) && !cast_on.isa(POLCLASS_NPC) && cast_on != caster) && (!caster.isa(POLCLASS_NPC) || (caster.master && !caster.master.isa(POLCLASS_NPC))) && (noPKatk || noPKdef))
		return 0;
	endif
	// 2027-01-01: another player's pet keeps the same rule
	if( IsPetPvPBlockedByArea( caster, cast_on ) )
		return 0;
	endif

	if( area_spell ) circle := circle-3; endif

	if( circle < 1 ) circle := 1; endif

	var dmg := RandomDiceRoll(
		 circle * SPELL_DAMAGES_CIRCLE_MULTIPLIER+"d"+
		 SPELL_DAMAGES_DICE_TYPE+"+"+
		 CInt( GetEffectiveSkill(caster, SKILLID_MAGERY) / SPELL_DAMAGES_MAGERY_DIVIDER )
	) ;

	if( dmg > CInt(circle * (13 + circle)) )
		dmg := CInt(circle * (13 + circle));
	endif

	dmg := ModifyWithMagicEfficiency( caster, dmg );

	if( !cast_on.npctemplate )
		dmg := CInt(dmg / SPELL_DAMAGES_ON_PLAYER_DIVIDER);
		if( dmg < 1)
			dmg := 1;
		endif
	endif
	if(cast_on.npctemplate)
		dmg := CInt(dmg*1.5);
		if( dmg < 1)
			dmg := 1;
		endif
	endif

	return dmg;

endfunction

function colorstuff(who,ncolor)

	var item,i,armor:={0x03,0x04,0x05,0x06,0x07,0x0a,0x0c,0x0d,0x0e,0x11,0x13,0x14,0x16,0x17,0x18};

	for(i:=1;i<=15;i:=i+1)
		item:=getequipmentbylayer(who,armor[i]);
		if (ncolor>=0)
			item.color:=ncolor;
			setobjproperty(item,"X6",1);
		else
			destroyitem(item);
		endif
	endfor

endfunction


function can_cast( me, circle )

	if(me.dead) return 0; endif

	var max_circle := GetMaxCircle( me );
	if( max_circle )
		if( circle > max_circle )
			PlayObjectCenteredEffect( me , FX_SPELL_FIZZLE , SPEED_SPELL_FIZZLE , LOOP_SPELL_FIZZLE );
			PlaySoundEffect( me, SFX_SPELL_FIZZLE );
			SendSysMessage( me, ERROR_MSG_NOT_ENOUGH_SKILL );
			return 0;
		endif
	endif

	return 1;

endfunction


function CanTargetArea( caster, circle := 1 )

	if (!can_cast(caster, circle))
        	return 0;
	endif

	var cx := caster.x;
	var cy := caster.y;
	var shp := GetHp(caster);

	SetObjProperty(caster, "#Casting", 1);
	Start_script( ":summoning:checkmove", caster );

	var cast_loc := TargetCoordinates( caster );
	if( !cast_loc.x )
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif

	if( (cx != caster.x) or (cy != caster.y) or (shp > GetHP(caster)) || GetObjProperty(caster, "#SpellMove") )
		SendSysMessage( caster, ERROR_MSG_LOST_CONCENTRATION );
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif

	if( !CheckLosAt( caster, cast_loc.x, cast_loc.y, cast_loc.z ) )
        SendSysMessage( caster, ERROR_MSG_NOT_IN_SIGHT );
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif

	if (IsInSafeArea(cast_loc))
		SendSysMessage( caster, "Can't cast spells in safe zone." );
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif
	/*
	if( IsInNOPKArea(cast_loc) )
        SendSysMessage( caster, "Can't cast area of effect spells in NO-PK zone." );
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif
	*/
	if(GetObjProperty(caster, "#SpellMove"))
		EraseObjProperty(caster, "#SpellMove");
	endif
	EraseObjProperty(caster, "#Casting");
	return cast_loc;

endfunction


function CanTargetSpell( caster, circle := 1 , TargOpt := TGTOPT_CHECK_LOS )

	if (!can_cast(caster, circle))
        	return 0;
	endif


	var cx := caster.x;
	var cy := caster.y;
	var shp := GetHP(caster);

	SetObjProperty(caster, "#Casting", 1);
	Start_script( ":summoning:checkmove", caster );

	var cast_on := Target( caster, TargOpt );
	if(!cast_on  or !cast_on.isa(POLCLASS_MOBILE))
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif

	if( GetObjProperty(caster, "#TargetRejected") )
		EraseObjProperty(caster, "#TargetRejected");
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		return 0;
	endif

	if ( (cx != caster.x) or (cy != caster.y) or (shp > GetHP(caster)) || GetObjProperty(caster, "#SpellMove") )
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		SendSysMessage( caster, ERROR_MSG_LOST_CONCENTRATION );
		return 0;
	endif

	if(GetObjProperty(caster, "#SpellMove"))
		EraseObjProperty(caster, "#SpellMove");
	endif
	EraseObjProperty(caster, "#Casting");
	return cast_on;

endfunction


function CanTargetThing( caster, circle := 1, TargOpt := TGTOPT_CHECK_LOS )

	var cx := caster.x;
	var cy := caster.y;
	var shp := GetHP(caster);

	if(!can_cast(caster, circle))
        	return 0;
	endif

	SetObjProperty(caster, "#Casting", 1);
	Start_script( ":summoning:checkmove", caster );

	var cast_on := Target( caster, TargOpt );
	if(!cast_on)
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif

	if ( (cx != caster.x) or (cy != caster.y) or (shp > GetHP(caster)) || GetObjProperty(caster, "#SpellMove") )
		SendSysMessage( caster, ERROR_MSG_LOST_CONCENTRATION );
		if(GetObjProperty(caster, "#SpellMove"))
			EraseObjProperty(caster, "#SpellMove");
		endif
		EraseObjProperty(caster, "#Casting");
		return 0;
	endif

	if(GetObjProperty(caster, "#SpellMove"))
		EraseObjProperty(caster, "#SpellMove");
	endif
	EraseObjProperty(caster, "#Casting");
	return cast_on;

endfunction


function CheckForAnotherProtItem( who, item, prot )
	item := item;
	var prots := { "PoisonImmunity",
			 "MagicImmunity",
			 "SpellReflect" };

	if( !(prot in prots) )
		return 0;
	endif

	EraseObjProperty( who, prot );
	foreach thing in ListEquippedItems( who )
		if( GetObjProperty( thing, prot ) )
			SetObjProperty( who, prot, thing.serial );
			break;
		endif
	endforeach

	return 1;

endfunction


function ExtractName( name )

	var words := SplitWords( name );

	//Trunc the articles
	if( (words[1] == "A") or (words[1] == "a") or (words[1] == "An") or (words[1] == "an") )
		name := words[2];
		var i := 3;
		for( i ; i <= len(words) ; i := i + 1 )
			name := name + " " + words[i];
		endfor
	endif


	//Remove the "corpse of" from the name
	words := SplitWords( name );
	if( (words[1] == "corpse") and (words[2] == "of") )
		name := words[3];
		var i := 4;
		if( words[3] == "a" )
			name := words[4];
			i := 5;
		endif

		for( i ; i <= len(words) ; i := i + 1)
			name := name + " " + words[i];
		endfor
	endif


	//Remove the "Reanimated" or "conjured" from the name
	words := SplitWords( name );
	if( (words[1] == "Reanimated") or (words[1] == "conjured") )
		name := words[2];
		var i := 3;
		for( i ; i <= len(words) ; i := i + 1 )
			name := name + " " + words[i];
		endfor
	endif

	if( !name )
		name := "creature";
	endif

	return name;

endfunction


function FindOption( options, wanted )

	if( wanted in options )
		return 1;
	else
		return 0;
	endif

endfunction


function GetCircle( spell )

	var conf   	:= ReadConfigFile(":*:spells");
	var elem   	:= FindConfigElem(conf, spell);
	var circ 	:= GetConfigString(elem, "Circle");
	conf		:= ReadConfigFile(":*:circles");
	var circle	:= conf[circ].UseCircle;
	if (!circle)
		circle 	:= circ;
	endif

	return Cint(circle);

endfunction


function GetMagicEfficiencyPenalty( who )

	var penalty := 0;

	if(who.dead) return 0; endif

	if( who.npctemplate ) return 0; endif

	foreach item in ListEquippedItems( who )
		if(GetObjProperty( who , CLASSEID_MAGE ) && item.graphic in ByPassForMages(CLASSEID_MAGE))
		elseif( GetObjProperty( item , "MagicPenalty" ) )
			penalty := penalty + GetObjProperty( item , "MagicPenalty" );
		endif
	endforeach
	if( penalty > 100 )
		penalty := 100;
	endif

	var mageequippedint := 0;
	var magebonusefficiency := 0;
	if( GetObjProperty( who, CLASSEID_MAGE ) )
		foreach mageitem in ListEquippedItems( who )
			if( GetObjProperty( mageitem, "int" ) )
				mageequippedint := mageequippedint + Cint( GetObjProperty( mageitem, "int" ) );
				//Print("Found item with int: " + mageitem.desc + " with int value of " + GetObjProperty( mageitem, "int" ) );
				//Print("Total mage int is now: " + mageequippedint);
			endif
		endforeach
		//Print("Magic efficiency penalty is: " + penalty);
		//Print("Mage equipped int is: " + mageequippedint);
		magebonusefficiency := Trunc((mageequippedint / 10), 0);
		//Print("Mage bonus efficiency is: " + magebonusefficiency);
		penalty := Cint( penalty - magebonusefficiency );
		//Print("In GMEP: Total magic efficiency penalty is: " + penalty);

	endif

	return Cint(penalty);

endfunction


function GetProtLevel( cast_on, element )

	var prot;

	case( element )

		FIRE:	prot := GetObjProperty( cast_on , "FireProtection" );
			break;

		AIR:	prot := GetObjProperty( cast_on , "AirProtection" );
			break;

		EARTH:	prot := GetObjProperty( cast_on , "EarthProtection" );
			break;

		WATER:	prot := GetObjProperty( cast_on , "WaterProtection" );
			break;

		NECRO:	prot := GetObjProperty( cast_on , "NecroProtection" );
			break;

		HOLY:	prot := GetObjProperty( cast_on , "HolyProtection" );
			break;

		default:

	endcase

	if( !prot )
		prot := 0;
	endif

	return prot;

endfunction


function GetResultingElementalProt( cast_on, element )

	// Remove opposing complementing prots, what u get is what u get now
	return GetProtLevel( cast_on, element );

	var complementary;
	var opposed;
	case( element )
		FIRE:	complementary 	:= WATER;
			opposed		:= AIR;
			break;

		AIR:	complementary 	:= FIRE;
			opposed		:= EARTH;
			break;

		EARTH:	complementary 	:= AIR;
			opposed		:= WATER;
			break;

		WATER:	complementary 	:= EARTH;
			opposed		:= FIRE;
			break;
	endcase

	var eprot := GetProtLevel( cast_on, element );
	var cprot := GetProtLevel( cast_on, complementary );
	var oprot := GetProtLevel( cast_on, opposed );

	if( oprot < 0 )
		oprot := 6 - oprot;
	endif

	var resultprot := eprot + Cint(cprot / 2) -  Cint(oprot / 2);

	return resultprot;

endfunction


function GetResultingPlaneProtection( cast_on, plane )

	// remove complementary/opposing prots
	return GetProtLevel( cast_on, plane );

	var opposed;
	if( plane == NECRO )
		opposed := HOLY;
	elseif( plane == HOLY )
		opposed := NECRO;
	else
		return 0;
	endif

	var planeprot := GetProtLevel( cast_on, plane );
	var opposedprot := GetProtLevel( cast_on, opposed );

	if( opposedprot < 0 )
		opposedprot := 6 - opposedprot;
	endif

	var resultingprot := planeprot - opposedprot;

	return resultingprot;

endfunction


function GetScript( spellid )

	var spellcfg := ReadConfigFile( ":*:spells" );
	var script := spellcfg[spellid].Script;
	if( spellid <= MAX_NORMAL_SPELL )
		script := ":spells:" + script;
	elseif( spellid <= MAX_NECRO_SPELL )
		script := ":necro:" + script;
	elseif( spellid <= MAX_EARTH_SPELL )
		script := ":earth:" + script;
	elseif( spellid <= MAX_RITUAL_SPELL )
		script := ":artificier:" + script;
	elseif( spellid <= 181 and spellid >= 166 )
		script := ":holybook:" + script;
	elseif( spellid <=197 and spellid >= 182 )
		script := ":songbook:" + script;
	endif

	return script;

endfunction


function IsProtected( caster, cast_on, circle, nomsg := 0 )

	if( caster == cast_on )
		return 0;
	endif

	var protserial := GetObjProperty( cast_on, "MagicImmunity" );
	var protlvl	 := GetObjProperty( cast_on, "PermMagicImmunity" );
	if( !protlvl )
		protlvl := 0;
	endif

	if(GetObjProperty( cast_on , CLASSEID_WARRIOR ))
		//Print($"Target is a warrior!");
		if( protlvl == 0)
			circle := circle * ClasseBonus( cast_on, CLASSEID_WARRIOR );
		elseif( protlvl <= 6)
			circle := circle;
		else
			circle := circle * ClasseBonus( cast_on, CLASSEID_WARRIOR );
		endif
	endif

	var cmi := 0 - protlvl;
	var item;
	var charges;
	var cursed;

	if( protserial )
		foreach thing in ListEquippedItems( cast_on )
			if( thing.serial == protserial )
				item := thing;
				charges := Cint( GetObjProperty( item, "MagicImmunity" ) );
				cursed := GetObjProperty( item, "Cursed" );
				if( !charges )
					EraseObjProperty( cast_on, "MagicImmunity" );
					EraseObjProperty( item, "MagicImmunity" );
					PrintTextAbovePrivate(item, cstr(item.desc + " is out of charges!"), cast_on );
					CheckForAnotherProtItem( cast_on, item, "MagicImmunity" );
					IncRevision(item);
				endif
				break;
			endif
		endforeach
	endif

	if( charges >= circle )
		charges := charges - circle;
		SetObjProperty( item, "MagicImmunity", charges );
		IncRevision(item);
		if( !cursed )
			if(nomsg)
				return IMMUNED;
			endif
			PrintTextAbovePrivate( cast_on, cstr("Your " + item.desc + " protected you from the spell!"), cast_on );
			return IMMUNED;
		else
			return CURSED;
		endif

	elseif( cmi >= circle )
		return CURSED;

	elseif( protlvl >= circle )
		if(nomsg)
			return IMMUNED;
		endif
		PrintTextAbovePrivate( cast_on, cstr(caster.name + "'s spell is absorbed by your magical protection!") , cast_on );
		PrintTextAbovePrivate( cast_on, cstr("The spell dissipates upon contact with " + cast_on.name + "'s magical barrier!") , caster );
		return IMMUNED;
	endif

	return 0;

endfunction


function ModifyWithMagicEfficiency( who, val )

	if( GetObjProperty( who, CLASSEID_MAGE ) )
		val := CInt(val * ClasseBonus( who, CLASSEID_MAGE ));
	elseif( GetObjProperty( who, CLASSEID_MYSTIC_ARCHER ) )
		val := CInt(val * ClasseBonus( who, CLASSEID_MYSTIC_ARCHER ));
	elseif( GetObjProperty( who, CLASSEID_WARRIOR ) )
		val := CInt(val / ClasseBonus( who, CLASSEID_WARRIOR ));
	endif

	var penalty := CInt( GetMagicEfficiencyPenalty( who ) );
	if( penalty >= 100 )
		return 0;
	endif

	//Print("In MwME: Magic efficiency penalty is: " + penalty + "%" );
	return CInt( val * ( 100 - penalty ) / 100 );

endfunction


function ModifyWithBardicEfficiency( who, val )

	if( GetObjProperty( who, CLASSEID_BARD ) )
		val := CInt(val * ClasseBonus( who, CLASSEID_BARD ));
	endif

	var penalty := 0;

	return CInt( val * ( 100 - penalty ) / 100 );

endfunction


function PolymorphMobile( cast_on, new_form, new_color, duration, modd := 0, liche := 0 )

	var parms := {};

	parms[1] := cast_on;
	parms[2] := Cint( new_form );
	parms[3] := Cint( new_color );
	parms[4] := Cint( duration );
	if( modd )
		parms[5] := modd;
	endif
	if(liche)
		parms[6] := liche;
	endif

	Start_script( ":summoning:polymorphing", parms );

endfunction


function Reflect( source, targ )

	if(source.dead) return; endif
	if(targ.dead) return; endif

	PlaySoundEffect( source, SFX_SPELL_MAGIC_REFLECTION );
	PlayObjectCenteredEffect( source, FX_SPELL_MAGIC_REFLECTION , SPEED_SPELL_MAGIC_REFLECTION , LOOP_SPELL_MAGIC_REFLECTION );
	SendSysMessage( source, "Your magic reflect spell saved you!" );
	if( source.SPELL_EFFECT_TYPE_MOVING == 1 )
		Sleep( 1 );
		PlayMovingEffect(source, targ, source.SPELL_EFFECT_ID, source.SPELL_EFFECT_SPEED, source.SPELL_EFFECT_LOOP, explode := 0);
	endif

endfunction


function Reflected( caster, cast_on, circle )

	var source	:= caster;
	var targ	:= cast_on;

	if(GetObjProperty( cast_on , CLASSEID_WARRIOR ))
		return targ;
	endif

	if( source == targ )
		return targ;
	endif

	var permmr   := Cint( GetObjProperty( targ, "Permmr" ) );
	var corrupmr := Cint( 0 - permmr );
	var protserial := Cint( GetObjProperty( targ, "SpellReflect") );
	var item;
	var cursed;
	var charges;
	if( protserial )
		set_critical(1);
		foreach thing in ListEquippedItems( targ )
			if( thing.serial == protserial )
				item := thing;
				cursed  := GetObjProperty( item, "Cursed" );
				charges := Cint( GetObjProperty( item, "SpellReflect" ) );
				if( !charges )
					EraseObjProperty( item, "SpellReflect" );
					EraseObjProperty( targ, "SpellReflect" );
					PrintTextAbovePrivate( item, cstr(item.desc + " is out of charges!"), targ );
					CheckForAnotherProtItem( targ, item, "SpellReflect" );
					IncRevision(item);
				endif
				break;
			endif
		endforeach
		set_critical(0);
	endif


	if( charges and charges >= circle )
		charges := Cint(charges - circle);
		SetObjProperty( item, "SpellReflect", charges );
		IncRevision(item);
		if( !cursed )
			PrintTextAbovePrivate( targ , cstr("Your " + item.desc + " reflected the spell!") , targ );
			source := cast_on;
			targ := caster;
			Reflect( source, targ );
			//ReflectBack( caster, cast_on, source, targ, circle );
		else
			PrintTextAbovePrivate( targ, cstr("Your " + item.desc + " prevent all reflections!"), targ );
		endif

	elseif( corrupmr >= circle )
		PrintTextAbovePrivate( targ, cstr("One of your item prevent all reflections!"), targ );

	elseif( Cint(GetObjProperty( targ, "mr" )) >= circle )
		EraseObjProperty(targ, "mr");
		BuffOff( targ , "magicreflection" );
		source := cast_on;
		targ := caster;
		Reflect( source, targ );
		//ReflectBack( caster, cast_on, source, targ, circle );

	elseif( permmr >= circle )
		source := cast_on;
		targ := caster;
		Reflect( source, targ );
		//ReflectBack( caster, cast_on, source, targ, circle );
	endif


	if( targ == caster )
		SendSysmessage( caster , "The spell is reflected back to you!" );
	endif

	return targ;

endfunction


// 2026-12-24: what is left of a stat curse after the target's protection against its element (in percent);
// 0 at full protection. Used by Shifting Earth and its creature versions, before Resisted().
function CurseAfterProtection( cast_on , element , amount )

	var curse_prot := CInt( GetResultingElementalProt( cast_on , element ) );
	if( curse_prot >= 100 )
		return 0;
	elseif( curse_prot > 0 )
		amount := CInt( amount * ( 100 - curse_prot ) / 100 );
	endif

	return amount;

endfunction


function Resisted( caster , cast_on , circle , dmg )

	//Print("Calculating resistance for " + cast_on.name + " against spell of circle " + circle + " with base damage " + dmg);
	if( cast_on.dead ) return 0; endif
	if( caster.dead ) return 0; endif

	var points 	:= circle * 40;
	var magery 	:= GetEffectiveSkill( caster  , SKILLID_MAGERY );
	var evalint 	:= GetEffectiveSkill( caster  , SKILLID_EVALINT );
	var resist 	:= GetEffectiveSkill( cast_on , SKILLID_MAGICRESISTANCE );
	var chance 	:= Cint( resist / 6);
	var chance2 	:= Cint( resist - ((magery / 4) + (circle * 6)) );

	if( chance2 > chance )
		chance := chance2;
	endif

	if( GetObjProperty( cast_on , CLASSEID_MAGE ) )
		chance := Cint( chance * ClasseBonus( cast_on , CLASSEID_MAGE ) );
	elseif( GetObjProperty( cast_on , CLASSEID_PALADIN ) )
		//Print("Base Chance Pala 1: " + chance);
		var halfmod := ClasseBonus(cast_on , CLASSEID_PALADIN) - 1; // 1.75  - 1   = 0.75
		halfmod := halfmod * 0.5;                                   // 0.75  * 0.5 = 0.375
		halfmod := (1 + halfmod);                                   // 0.375 + 1   = 1.375
		chance := Cint( chance * halfmod );
		//Print("Base Chance Pala 2: " + chance);
	elseif( GetObjProperty( cast_on , CLASSEID_WARRIOR ) )
		var bonus := ClasseBonus( cast_on , CLASSEID_WARRIOR );
		chance := Cint( chance / bonus / 2 );
		resist := Cint( resist / bonus );
	endif

	if( GetObjProperty( caster , CLASSEID_MAGE ) )
		chance := Cint( chance / ClasseBonus( caster , CLASSEID_MAGE ) );
	elseif( GetObjProperty( caster , CLASSEID_PALADIN ) )
		chance := Cint( chance / ClasseBonus( caster , CLASSEID_PALADIN ) );
	elseif( GetObjProperty( caster , CLASSEID_WARRIOR ) )
		var bonus := ClasseBonus( caster , CLASSEID_WARRIOR );
		chance := Cint( chance * bonus * 2 );
		resist := Cint( resist * bonus );
	endif

	if( resist < 35 )
		AwardSkillPoints( cast_on , SKILLID_MAGICRESISTANCE , Cint( points / 3 ) );
	endif

	if( Random(100)+1 <= chance )
		SendSysMessage( cast_on , "You feel yourself resisting magical energy!" );
		PlaySoundEffect( cast_on , SFX_SPELL_WEAKEN );
		PlayObjectCenteredEffect( cast_on , FX_SPELL_CURSE , 5 , 5 );
		dmg := Cint( dmg / 2 );
		if( dmg < 1 )
			dmg := 1;
		endif
		AwardSkillPoints( cast_on , SKILLID_MAGICRESISTANCE , points );
	endif

	dmg := Cint( dmg * (1 + (evalint - resist) / 200) );

	if( GetObjProperty( cast_on , CLASSEID_MAGE ) )
		dmg := Cint( dmg / ClasseBonus( cast_on , CLASSEID_MAGE ) );
	// elseif( GetObjProperty( cast_on , CLASSEID_PALADIN ) )
	// 	dmg := Cint( dmg / ClasseBonus( cast_on , CLASSEID_PALADIN ) );
	elseif( GetObjProperty( cast_on , CLASSEID_WARRIOR ) )
		if( caster.npctemplate && GetObjProperty( caster , CLASSEID_MAGE ) )
			var warrior_level := CInt( GetObjProperty( cast_on , CLASSEID_WARRIOR ) );
			dmg := CInt( dmg * ClasseHalfBonusByLevel( warrior_level ) );
		else
			dmg := Cint( dmg * ClasseBonus( cast_on , CLASSEID_WARRIOR ) );
		endif
	endif
	if( dmg < 0 )
		dmg := 1;
	endif

	return dmg;

endfunction


// 2026-12-24: 1 when who resists. CheckSkill always succeeds for an NPC, so an NPC rolls its Magic Resistance
// against the difficulty here, with the same chance as a player's skill check (shilhook.src).
function MagicResistRoll( who , difficulty , points := 0 )

	if( !who.isa(POLCLASS_NPC) )
		return CheckSkill( who , SKILLID_MAGICRESISTANCE , difficulty , points );
	endif

	var mr_skill := GetEffectiveSkill( who , SKILLID_MAGICRESISTANCE );
	if( mr_skill <= 0 )
		return 0;
	endif

	var mr_chance := CInt( mr_skill - difficulty + 20 );
	if( mr_chance < 0 )
		return 0;
	elseif( mr_chance < 2 )
		mr_chance := 2;
	else
		mr_chance := CInt( mr_chance * 2.5 );
		if( mr_chance > 98 )
			mr_chance := 98;
		endif
	endif

	if( RandomInt( 100 ) < mr_chance )
		return 1;
	endif
	return 0;

endfunction


function ResistedDefinedSkillGain( caster , cast_on , dmg , diff , points := 0 )

	if( cast_on.dead ) return 0; endif
	if(caster.dead) return 0; endif

	var evalint;
	if( caster )
		evalint := GetEffectiveSkill( caster  , SKILLID_EVALINT );
	endif

	if( !evalint )
		evalint := 0;
	endif

	var resist	:= GetEffectiveSkill( cast_on , SKILLID_MAGICRESISTANCE );

	// 2026-12-24: a real roll for NPCs too (CheckSkill always succeeds for them)
	if( MagicResistRoll( cast_on, diff, points ) )
		dmg := Cint( dmg / 2 );
		if( dmg < 1 )
			dmg := 1;
		endif
	endif

	dmg := Cint( dmg * (1 + (evalint - resist) / 200) );

	if( GetObjProperty( cast_on , CLASSEID_MAGE ) )
		dmg := Cint( dmg / ClasseBonus( cast_on , CLASSEID_MAGE ) );
	elseif( GetObjProperty( cast_on , CLASSEID_PALADIN ) )
		dmg := Cint( dmg / ClasseBonus( cast_on , CLASSEID_PALADIN ) );
	elseif( GetObjProperty( cast_on , CLASSEID_WARRIOR ) )
		dmg := Cint( dmg * ClasseBonus( cast_on , CLASSEID_WARRIOR ) );
	endif

	if( dmg < 0 )
		dmg := 1;
	endif

	return dmg;

endfunction


function Send_Attack( ttarget , source , spellid := 0 )

	var ev := array;
	ev.+type;
	ev.+source;

	ev.type := SYSEVENT_ENGAGED;
	ev.source := source;

 	if (spellid)
		ev.+spell;
		ev.type := 0x0800; //spell attack
		ev.spell := spellid;
		SendEvent(ttarget, ev);
 	else
		SendEvent( ttarget , ev );
	endif

endfunction


function SummonCreature( caster , npctemplate , cast_loc , sfx := 0x0218 , delay := 0 )

	var parms := {};

	parms[1] := caster;
	parms[2] := npctemplate;
	parms[3] := cast_loc;
	parms[4] := sfx;
	parms[5] := delay;

	Start_script( ":summoning:summoning" , parms );

endfunction

function TruncPkgName( name )

	if( name[1] == ":" )
		var i;
		for( i := 2 ; i <= len(name) ; i := i + 1 )
			if( name[i] == ":" )
				break;
			endif
		endfor

		return name[i+1,len(name)];

	else
		return name;
	endif

endfunction


// 2026-12-24: for the scroll scripts, right after they set the casting options, erased #OptsTaken and started the
// spell. Waits until the spell takes the options in TryToCast or ends without that (a place or class that refuses
// it). 1 = the cast began and the scroll is used up, 0 = refused before it, the scroll stays.
function ScrollSpellReachedCast( who, spell_process )

	var spell_pid := spell_process.pid;
	while( GetObjProperty( who, CASTINGOPT_PROP_NAME ) )
		if( !GetProcess( spell_pid ) )
			break;
		endif
		SleepMS( 50 );
	endwhile

	if( GetObjProperty( who, "#OptsTaken" ) )
		EraseObjProperty( who, "#OptsTaken" );
		return 1;
	endif
	return 0;

endfunction


function TryToCast( caster, spell, anim := ANIM_CAST_DIR )
	var allowed_spells := array{
	//Magery Spells
	2, //Create Food
	4, //Heal
	6, //Night Sight
	7, //Reactive Armor
	9, //Agility
	10, //Cunning
	11, //Cure
	14, //Magic Untrap
	15, //Protection
	16, //Strength
	17, //Bless
	21, //Telekinesis
	22, //Teleport
	23, //Unlock
	25, //Arch Cure
	26, //Arch Protection
	29, //Greater heal
	32, //Recall
	35, //Incognito
	36, //Spell Reflection
	44, //Invisibility
	45, //Mark
	48, //Reveal
	52, //Gate
	56, //Polymorph
	59, //Resurrection
	//Necro Book Spells
	78, //Liche
	//Earth Book Spells
	81, //Antidote
	82, //Owl Sight
	86, //Earth Blessing
	87, //Earth Portal
	88, //Nature's Touch
	91, //Shapeshift
	//Holy Book Spells
	166, //Grand Feast
	168, //Light of Day
	169, //Angelic Aura
	171, //Seraphim's Will
	172, //Angelic Gate
	173, //Remove Curse
	177, //Enlightenment
	178, //Revive
	179 //Sanctuary
	};

	var allowed := spell in allowed_spells;
	if(!allowed)
		if( !caster.cmdlevel )
			if( IsInAntiMagicArea( caster ) )
				SendSysMessage( caster, ERROR_MSG_ANTI_MAGIC_AREA );
				return IN_ANTIMAGIC_AREA;
			endif
		endif
	endif

	if (caster.hidden)
		caster.hidden := 0;
	endif

	if (caster.dead)
		return 0;
	endif

	//Variables declaration and initialisation
	var conf	 := ReadConfigFile( ":*:spells" );
	var elem	 := FindConfigElem( conf, spell );
	var circ	 := GetConfigInt( elem, "Circle" );
	conf	 	 := ReadConfigFile( ":*:circles" );
	var spelldelay := Cint( conf[circ].Delay );
	var value	 := Cint( conf[circ].PointValue );
	var manacost	 := Cint( conf[circ].Mana );
	var difficulty := Cint( conf[circ].Difficulty );
	var circle	:= conf[circ].UseCircle;

	//Casting Options management
	var options := GetObjProperty( caster, CASTINGOPT_PROP_NAME );
	if( !options )
		options := GetObjProperty( caster, PERM_CASTINGOPT_PROP_NAME );
		if( !options )
			options := "";
		endif
	else
		EraseObjProperty( caster, CASTINGOPT_PROP_NAME );
		SetObjProperty( caster, "#OptsTaken", 1 );	// 2026-12-24: for ScrollSpellReachedCast
	endif

	sendDiff( caster, difficulty );
	//Try to cast the spell
	PerformAction( caster, anim );

	//Speak the power words
	if ( !FindOption( options, CASTINGOPT_NO_WORDS ) )
		SpeakPowerWords( caster, spell );
	endif

	//Check for the equipment in hands
	if( !FindOption( options, CASTINGOPT_ANY_EQUIPMENT ) )

		var hand1	:= GetEquipmentByLayer( caster, LAYER_HAND1 );
		var hand2	:= GetEquipmentByLayer( caster, LAYER_HAND2 );

		if( hand1 or hand2 )
			var weapcfg := ReadConfigFile( ":*:itemdesc" );

			if( hand1 and weapcfg[hand1.objtype].BlocksCastingIfInHand != 0 )
				SendSysmessage( caster, ERROR_MSG_WRONG_EQUIPMENT );
				PlayObjectCenteredEffect( caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE );
				PlaySoundEffect( caster, SFX_SPELL_FIZZLE );
				return INVALID_EQUIPMENT;
			endif

			if( hand2 and weapcfg[hand2.objtype].BlocksCastingIfInHand != 0)
				SendSysmessage( caster, ERROR_MSG_WRONG_EQUIPMENT );
				PlayObjectCenteredEffect( caster, FX_SPELL_FIZZLE , SPEED_SPELL_FIZZLE , LOOP_SPELL_FIZZLE );
				PlaySoundEffect( caster, SFX_SPELL_FIZZLE );
				return INVALID_EQUIPMENT;
			endif
		endif
	endif

	//Delay and interruption management
	if( !FindOption( options, CASTINGOPT_NO_DELAY ) )
		var shp := GetHP(caster);
		var sx := caster.x;
		var sy := caster.y;
		var sz := caster.z;

		//Warriors cast slower
		if( GetObjProperty( caster, CLASSEID_WARRIOR ) )
			spelldelay := Cint( spelldelay * ClasseBonus( caster, CLASSEID_WARRIOR ) );
		endif
		if(spell == 32)
			spelldelay := 5000;
		elseif(spell == 52)
			spelldelay := 8000;
		endif
		var nearbyDanger;

		while( spelldelay >= 500 )
			if (!can_cast(caster, circle))
				return 0;
			endif
			Sleepms( 500 );
			spelldelay := spelldelay - 500;
			nearbyDanger := ListHostiles(caster,4);
			if( (spell == 32 || spell == 52) && len(nearbyDanger) )
				foreach mob in nearbyDanger
					if(CheckLineOfSight( mob, caster ))
						SendSysmessage( caster, ERROR_MSG_INTERRUPTED );
						PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE );
						PlaySoundEffect(caster, SFX_SPELL_FIZZLE);
						return INTERRUPTED;
					endif
				endforeach
			endif

			if( (spell == 32 || spell == 52) && GetHP(caster) < shp )
				SendSysmessage( caster, ERROR_MSG_INTERRUPTED );
				PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE );
				PlaySoundEffect(caster, SFX_SPELL_FIZZLE);
				return INTERRUPTED;
			endif

			// Using a scroll? Not allowed to move then!
			if( FindOption( options , CASTINGOPT_USE_SCROLL ) )
				if( caster.x != sx or caster.y != sy or caster.z != sz )
					SendSysmessage( caster, ERROR_MSG_LOST_CONCENTRATION );
					PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE );
					PlaySoundEffect(caster, SFX_SPELL_FIZZLE);
					return INTERRUPTED;
				endif
			endif

			if(/* circ > 8 || */ spell == 32 || spell == 52)
				if( caster.x != sx or caster.y != sy or caster.z != sz )
					SendSysmessage( caster, ERROR_MSG_LOST_CONCENTRATION );
					PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE );
					PlaySoundEffect(caster, SFX_SPELL_FIZZLE);
					return INTERRUPTED;
				endif
			endif
		endwhile

		sleepms( spelldelay );

		// 2026-12-24: only Recall and Gate are interrupted by damage (in the loop above); the test that sat here
		// compared the health with itself and is gone
/*
		if( caster.x != sx or caster.y != sy or caster.z != sz )
			SendSysmessage( caster, ERROR_MSG_LOST_CONCENTRATION );
			PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE );
			PlaySoundEffect(caster, SFX_SPELL_FIZZLE);
			return INTERRUPTED;
		endif
*/
	endif

	//Consume the mana
	if( !FindOption( options, CASTINGOPT_NO_MANA ) )
		if( !ConsumeMana( caster, spell ) )
			PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE);
			PlaySoundEffect(caster, SFX_SPELL_FIZZLE);
			SendSysMessage( caster, ERROR_MSG_NOT_ENOUGH_MANA );
			return NO_MANA;
		endif
	endif

	//Consume the reagents
	if( !FindOption( options, CASTINGOPT_NO_REAGENTS ) )
		if( !ConsumeReagents( caster, spell ) )
			PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE , LOOP_SPELL_FIZZLE );
			PlaySoundEffect(caster, SFX_SPELL_FIZZLE);
			SendSysMessage( caster, ERROR_MSG_NOT_ENOUGH_REAGENTS );
			return NO_REGS;
		endif
	endif

	// toad - half skill gain for scrolls
	if( FindOption( options , CASTINGOPT_SCROLL_SKILL_GAIN ) )
		value := CInt(value);
	endif

	//Do the skill check and return mana if failure occur
	if( !FindOption( options , CASTINGOPT_NO_SKILL_CHECK ) )
      if( !CheckSkill( caster , SKILLID_MAGERY , difficulty , value ) )
			SetMana(caster, GetMana(caster)+manacost);
			if( GetMana(caster) > GetMaxMana(caster) )
				SetMana(caster, GetMaxMana(caster));
			endif
			PlayObjectCenteredEffect(caster, FX_SPELL_FIZZLE, SPEED_SPELL_FIZZLE, LOOP_SPELL_FIZZLE );
			PlaySoundEffect( caster, SFX_SPELL_FIZZLE );
			SendSysmessage( caster, ERROR_MSG_FIZZLE );
			return NO_SKILL;
		endif
	endif

	return SUCCESS;

endfunction

function SendBoostMessage( mobile, targ, spell, points, delay, a )
points := CInt(points*0.8);
	if(!delay)
        if( mobile.serial != targ.serial )
			SendSysMessage( mobile, "You cast "+spell+" on "+targ.name+" for "+points+" points." );
		else
			SendSysMessage( mobile, "You cast "+spell+" on yourself for "+points+" points." );
        endif

        if( mobile.serial != targ.serial )
			if( a == 1 )
                 SendSysMessage( targ, "You recieved an "+spell+" boost for "+points+" points." );
			else
                 SendSysMessage( targ, "You recieved a "+spell+" boost for "+points+" points." );
			endif
		endif
	else
        if( mobile.serial != targ.serial )
			SendSysMessage( mobile, "You cast "+spell+" on "+targ.name+" for "+points+" points. The effect will last for "+ delay / 60.0+" minutes." );
		else
			SendSysMessage( mobile, "You cast "+spell+" on yourself for "+points+" points. The effect will last for "+ delay / 60.0 +" minutes." );
        endif

        if( mobile.serial != targ.serial )
			if( a == 1 )
                 SendSysMessage( targ, "You recieved an "+spell+" boost for "+points+" points. The effect will last for "+ delay / 60.0 +" minutes." );
			else
                 SendSysMessage( targ, "You recieved a "+spell+" boost for "+points+" points. The effect will last for "+ delay / 60.0 +" minutes." );
			endif
		endif
	endif
 return 1;
endfunction

/*  Old Code for Smart AoE and Smart Boost, not used anymore but kept for reference
function SmartAoE( caster, victims)

	var caster_RPer := GetObjProperty(caster, "IsRPer");
	var caster_noPK := GetObjProperty(caster, "NOPKAREA");
	var caster_CW := GetObjProperty(caster, "cwarring");
	var caster_CWcolor := GetObjProperty(caster,"cwcolor");
	var to_remove := {};
	var i;
	if(DEBUG_MODE)
		SendSysMessage( caster, "caster_noPK "+caster_noPK, color :=53);
		SendSysMessage( caster, "caster_CW "+caster_CW, color :=53);
		SendSysMessage( caster, "caster_CWcolor "+caster_CWcolor, color :=53);
	endif
	for(i:=1; i<=victims.Size(); i:=i+1)
		var victim_RPer := GetObjProperty(victims[i], "IsRPer" );
		var victim_noPK := GetObjProperty(victims[i], "NOPKAREA");
		var victim_CWcolor := GetObjProperty(victims[i],"cwcolor");
		var same_faction := caster_RPer == victim_RPer;
		var same_CWcolor := 0;
		if (caster_CW)
			if (GetGlobalProperty("cwtype") != "k")
				same_CWcolor := victim_CWcolor == caster_CWcolor;
			endif
		endif
		if(DEBUG_MODE)
			SendSysMessage( caster, victims[i].name, color :=63);
			SendSysMessage( caster, "victim_noPK "+victim_noPK, color :=53);
			SendSysMessage( caster, "same_faction "+same_faction, color :=53);
			SendSysMessage( caster, "same_CWcolor "+same_CWcolor, color :=53);
		endif
		if ((victims[i].isa(POLCLASS_NPC)) && (victims[i].master == caster))
			to_remove.append(i);
		elseif ((victims[i].isa(POLCLASS_NPC)) && victims[i].master && caster.party && (victims[i].master.party == caster.party))
			to_remove.append(i);
		elseif ((!victims[i].isa(POLCLASS_NPC)) && caster.party && (victims[i].party == caster.party))
			to_remove.append(i);
		elseif (!caster.isa(POLCLASS_NPC) && !caster.cmdlevel && !victims[i].isa(POLCLASS_NPC))
			if((caster_noPK) || (victim_noPK) || (!same_faction) || (same_CWcolor))
				if (DEBUG_MODE)
					SendSysMessage( caster, "erased", color :=34);
				endif
				to_remove.append(i);
			endif
		endif
	endfor

	// Erase in reverse order so indices stay valid
	for(i:=to_remove.Size(); i>=1; i:=i-1)
		if(DEBUG_MODE)
			SendSysMessage( caster, "SmartAoE removing: " + victims[to_remove[i]].name, color :=34);
		endif
		victims.erase(to_remove[i]);
	endfor

	return victims;
endfunction

function SmartBoost(caster, affected)

	var caster_RPer := GetObjProperty(caster, "IsRPer");
	var caster_CW := GetObjProperty(caster, "cwarring");
	var caster_CWcolor := GetObjProperty(caster,"cwcolor");
	var to_remove := {};
	var i;
	if(DEBUG_MODE)
		SendSysMessage( caster, "caster_RPer "+caster_RPer, color :=53);
		SendSysMessage( caster, "caster_CW "+caster_CW, color :=53);
		SendSysMessage( caster, "caster_CWcolor "+caster_CWcolor, color :=53);
	endif
	for(i:=1; i<=affected.Size(); i:=i+1)
		var victim_RPer := GetObjProperty(affected[i], "IsRPer" );
		var victim_CWcolor := GetObjProperty(affected[i],"cwcolor");
		var same_faction := caster_RPer == victim_RPer;
		var same_CWcolor := 1;
		if (caster_CW)
			if (GetGlobalProperty("cwtype") != "k")
				same_CWcolor := victim_CWcolor == caster_CWcolor;
			endif
		endif
		if(DEBUG_MODE)
			SendSysMessage( caster, affected[i].name, color :=63);
			SendSysMessage( caster, "victim_RPer "+victim_RPer, color :=53);
			SendSysMessage( caster, "same_faction "+same_faction, color :=53);
			SendSysMessage( caster, "same_CWcolor "+same_CWcolor, color :=53);
		endif
		if (!caster.isa(POLCLASS_NPC) && !caster.cmdlevel && !affected[i].isa(POLCLASS_NPC))
			if((!same_faction) || (!same_CWcolor))
				if (DEBUG_MODE)
					SendSysMessage( caster, "erased", color :=34);
				endif
				to_remove.append(i);
			endif
		endif
	endfor

	// Erase in reverse order so indices stay valid
	for(i:=to_remove.Size(); i>=1; i:=i-1)
		if(DEBUG_MODE)
			SendSysMessage( caster, "SmartBoost removing: " + affected[to_remove[i]].name, color :=34);
		endif
		affected.erase(to_remove[i]);
	endfor

	return affected;

endfunction
*/

function SmartAoE( caster, victims)

	if( caster.isa(POLCLASS_NPC) )
		return NpcSmartAoE( caster, victims );
	endif

	var caster_RPer := GetObjProperty(caster, "IsRPer");
	var caster_noPK := PvpOffAt(caster);	// 2026-12-24: safe areas too
	var caster_CW := GetObjProperty(caster, "cwarring");
	var caster_CWcolor := GetObjProperty(caster,"cwcolor");
	var to_remove := {};
	var i;
	if(DEBUG_MODE)
		SendSysMessage( caster, "caster_noPK "+caster_noPK, color :=53);
		SendSysMessage( caster, "caster_CW "+caster_CW, color :=53);
		SendSysMessage( caster, "caster_CWcolor "+caster_CWcolor, color :=53);
	endif
	for(i:=1; i<=victims.Size(); i:=i+1)
		var victim_RPer := GetObjProperty(victims[i], "IsRPer" );
		var victim_noPK := PvpOffAt(victims[i]);
		var victim_CWcolor := GetObjProperty(victims[i],"cwcolor");
		var same_faction := caster_RPer == victim_RPer;
		var same_CWcolor := 0;
		if (caster_CW)
			if (GetGlobalProperty("cwtype") != "k")
				same_CWcolor := victim_CWcolor == caster_CWcolor;
			endif
		endif
		if(DEBUG_MODE)
			SendSysMessage( caster, victims[i].name, color :=63);
			SendSysMessage( caster, "victim_noPK "+victim_noPK, color :=53);
			SendSysMessage( caster, "same_faction "+same_faction, color :=53);
			SendSysMessage( caster, "same_CWcolor "+same_CWcolor, color :=53);
		endif
		// 2026-12-24: the caster never hits themselves, in a party or not
		if (victims[i] == caster)
			to_remove.append(i);
		elseif ((victims[i].isa(POLCLASS_NPC)) && (victims[i].master == caster))
			to_remove.append(i);
		elseif ((victims[i].isa(POLCLASS_NPC)) && victims[i].master && caster.party && (victims[i].master.party == caster.party))
			to_remove.append(i);
		elseif ((!victims[i].isa(POLCLASS_NPC)) && caster.party && (victims[i].party == caster.party))
			to_remove.append(i);
		elseif (( !victims[i].isa(POLCLASS_NPC)) && victims[i].master == caster )
			to_remove.append(i);
		// 2027-01-01: other players' pets in or from a No-PK or safe area
		elseif (IsPetPvPBlockedByArea( caster, victims[i] ))
			to_remove.append(i);
		elseif (!caster.isa(POLCLASS_NPC) && !caster.cmdlevel && !victims[i].isa(POLCLASS_NPC))
			if((caster_noPK) || (victim_noPK) || (!same_faction) || (same_CWcolor))
				if (DEBUG_MODE)
					SendSysMessage( caster, "erased", color :=34);
				endif
				to_remove.append(i);
			endif
		endif
	endfor

	// Erase in reverse order so indices stay valid
	for(i:=to_remove.Size(); i>=1; i:=i-1)
		if(DEBUG_MODE)
			SendSysMessage( caster, "SmartAoE removing: " + victims[to_remove[i]].name, color :=34);
		endif
		victims.erase(to_remove[i]);
	endfor

	return victims;
endfunction

function SmartBoost(caster, affected)

    if( caster.isa(POLCLASS_NPC) )
        return NpcSmartBoost( caster, affected );
    endif

    var caster_RPer := GetObjProperty(caster, "IsRPer");
    var caster_CW := GetObjProperty(caster, "cwarring");
    var caster_CWcolor := GetObjProperty(caster,"cwcolor");
    var to_remove := {};
    var i;
    if(DEBUG_MODE)
        SendSysMessage( caster, "caster_RPer "+caster_RPer, color :=53);
        SendSysMessage( caster, "caster_CW "+caster_CW, color :=53);
        SendSysMessage( caster, "caster_CWcolor "+caster_CWcolor, color :=53);
    endif
    for(i:=1; i<=affected.Size(); i:=i+1)
        var victim_RPer := GetObjProperty(affected[i], "IsRPer" );
        var victim_CWcolor := GetObjProperty(affected[i],"cwcolor");
        var same_faction := caster_RPer == victim_RPer;
        var same_CWcolor := 1;
        if (caster_CW)
            if (GetGlobalProperty("cwtype") != "k")
                same_CWcolor := victim_CWcolor == caster_CWcolor;
            endif
        endif
        if(DEBUG_MODE)
            SendSysMessage( caster, affected[i].name, color :=63);
            SendSysMessage( caster, "victim_RPer "+victim_RPer, color :=53);
            SendSysMessage( caster, "same_faction "+same_faction, color :=53);
            SendSysMessage( caster, "same_CWcolor "+same_CWcolor, color :=53);
        endif
        if (!caster.isa(POLCLASS_NPC) && !caster.cmdlevel && !affected[i].isa(POLCLASS_NPC))
            if((!same_faction) || (!same_CWcolor))
                if (DEBUG_MODE)
                    SendSysMessage( caster, "erased", color :=34);
                endif
                to_remove.append(i);
            endif
        endif
    endfor

    // Erase in reverse order so indices stay valid
    for(i:=to_remove.Size(); i>=1; i:=i-1)
        if(DEBUG_MODE)
            SendSysMessage( caster, "SmartBoost removing: " + affected[to_remove[i]].name, color :=34);
        endif
        affected.erase(to_remove[i]);
    endfor

    return affected;

endfunction

// Npc versions of SmartAoE/SmartBoost. SmartAoE and SmartBoost hand npc casters to these, so every
// area spell and song an npc casts follows the same rules (npccast.inc's mass spells too, through
// SmartFilterTamedTargets). Monsters (npcs with no master) are on one side, players and their pets
// on the other: a monster's area spells hit players and pets and boost monsters, a pet's do the
// reverse. Town npcs, guards and vendors are bystanders that npc area spells never touch.
function IsBystanderNpc( mobile )

	if( !mobile.isa(POLCLASS_NPC) || mobile.master )
		return 0;
	endif

	if( mobile.invul )
		return 1;
	endif

	// Townsfolk, guards, merchants, healers, shrines and player vendors are all alignment good
	var npccfg := ReadConfigFile( "::npcdesc" );
	if( npccfg[mobile.npctemplate].alignment == "good" )
		return 1;
	endif

	return 0;

endfunction

function IsMonsterSide( mobile )

	if( mobile.isa(POLCLASS_NPC) && !mobile.master && !IsBystanderNpc( mobile ) )
		return 1;
	endif

	return 0;

endfunction

// A pet's area spell treats players the way its master's own would (party, faction, no-pk areas,
// clan war), so a pet can't hit what its master couldn't.
function NpcPetCanHitPlayer( master, victim )

	if( master.party && victim.party == master.party )
		return 0;
	elseif( master.cmdlevel )
		return 1;
	endif

	var same_faction := GetObjProperty( master, "IsRPer" ) == GetObjProperty( victim, "IsRPer" );
	var same_CWcolor := 0;
	if( GetObjProperty( master, "cwarring" ) && GetGlobalProperty("cwtype") != "k" )
		same_CWcolor := GetObjProperty( victim, "cwcolor" ) == GetObjProperty( master, "cwcolor" );
	endif

	// 2026-12-24: safe areas count as well as No-PK areas
	if( PvpOffAt( master ) || PvpOffAt( victim ) || !same_faction || same_CWcolor )
		return 0;
	endif

	return 1;

endfunction

function NpcSmartAoE( caster, victims )

	var master := caster.master;
	var kept := array;
	foreach victim in victims
		if( victim == caster || IsBystanderNpc( victim ) )
			continue;
		endif

		if( !master )
			// A monster hits players and pets, never other monsters
			if( !IsMonsterSide( victim ) )
				kept.append( victim );
			endif
		elseif( victim.isa(POLCLASS_NPC) )
			// A pet hits monsters and other players' pets, not its master's or his party's pets
			// 2027-01-01: and nobody else's pets in or from a No-PK or safe area
			if( IsPetPvPBlockedByArea( caster, victim ) )
				continue;
			elseif( !victim.master )
				kept.append( victim );
			elseif( victim.master != master && !(master.party && victim.master.party == master.party) )
				kept.append( victim );
			endif
		elseif( victim != master && NpcPetCanHitPlayer( master, victim ) )
			kept.append( victim );
		endif
	endforeach

	return kept;

endfunction

function NpcSmartBoost( caster, affected )

	var master := caster.master;
	var kept := array;
	foreach mobile in affected
		if( !master )
			// A monster boosts itself and other monsters
			if( mobile == caster || IsMonsterSide( mobile ) )
				kept.append( mobile );
			endif
		elseif( mobile.isa(POLCLASS_NPC) )
			// A pet boosts itself and other pets
			if( mobile == caster || mobile.master )
				kept.append( mobile );
			endif
		elseif( mobile == master || master.cmdlevel || mobile.party && mobile.party == master.party )
			kept.append( mobile );
		elseif( GetObjProperty( mobile, "IsRPer" ) == GetObjProperty( master, "IsRPer" ) )
			// Same rule as SmartBoost: not across factions or opposing clan war colors
			if( !GetObjProperty( master, "cwarring" ) || GetGlobalProperty("cwtype") == "k" || GetObjProperty( mobile, "cwcolor" ) == GetObjProperty( master, "cwcolor" ) )
				kept.append( mobile );
			endif
		endif
	endforeach

	return kept;

endfunction

function SmartAoEPartyAgnostic( caster, victims)

	var caster_RPer := GetObjProperty(caster, "IsRPer");
	var caster_noPK := PvpOffAt(caster);	// 2026-12-24: safe areas too
	var caster_CW := GetObjProperty(caster, "cwarring");
	var caster_CWcolor := GetObjProperty(caster,"cwcolor");
	var to_remove := {};
	var i;
	if(DEBUG_MODE)
		SendSysMessage( caster, "caster_noPK "+caster_noPK, color :=53);
		SendSysMessage( caster, "caster_CW "+caster_CW, color :=53);
		SendSysMessage( caster, "caster_CWcolor "+caster_CWcolor, color :=53);
	endif
	for(i:=1; i<=victims.Size(); i:=i+1)
		var victim_RPer := GetObjProperty(victims[i], "IsRPer" );
		var victim_noPK := PvpOffAt(victims[i]);
		var victim_CWcolor := GetObjProperty(victims[i],"cwcolor");
		var same_faction := caster_RPer == victim_RPer;
		var same_CWcolor := 0;
		if (caster_CW)
			if (GetGlobalProperty("cwtype") != "k")
				same_CWcolor := victim_CWcolor == caster_CWcolor;
			endif
		endif
		if(DEBUG_MODE)
			SendSysMessage( caster, victims[i].name, color :=63);
			SendSysMessage( caster, "victim_noPK "+victim_noPK, color :=53);
			SendSysMessage( caster, "same_faction "+same_faction, color :=53);
			SendSysMessage( caster, "same_CWcolor "+same_CWcolor, color :=53);
		endif
		// if ((victims[i].isa(POLCLASS_NPC)) && (victims[i].master == caster))
		// 	to_remove.append(i);
		// elseif ((victims[i].isa(POLCLASS_NPC)) && victims[i].master && caster.party && (victims[i].master.party == caster.party))
		// 	to_remove.append(i);
		// elseif ((!victims[i].isa(POLCLASS_NPC)) && caster.party && (victims[i].party == caster.party))
		// 	to_remove.append(i);
		// 2027-01-01: other players' pets in or from a No-PK or safe area
		if (IsPetPvPBlockedByArea( caster, victims[i] ))
			to_remove.append(i);
		elseif (!caster.isa(POLCLASS_NPC) && !caster.cmdlevel && !victims[i].isa(POLCLASS_NPC))
			if((caster_noPK) || (victim_noPK) || (!same_faction) || (same_CWcolor))
				if (DEBUG_MODE)
					SendSysMessage( caster, "erased", color :=34);
				endif
				to_remove.append(i);
			endif
		endif
	endfor

	// Erase in reverse order so indices stay valid
	for(i:=to_remove.Size(); i>=1; i:=i-1)
		if(DEBUG_MODE)
			SendSysMessage( caster, "SmartAoE removing: " + victims[to_remove[i]].name, color :=34);
		endif
		victims.erase(to_remove[i]);
	endfor

	return victims;
endfunction
