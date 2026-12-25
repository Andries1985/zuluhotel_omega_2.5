use uo;
use os;
use util;
use basic;
use polsys;

include "include/dismount";
include "include/client";
include "include/spelldata";
include "include/classes";
include "include/random";
include ":admin:include/adminpanel";
include "include/spellprots";
include "include/buffs";


function AddToPersistedMods( byref allmods , byref mmod )

	set_critical(1);
	var i;
	for( i := 1 ; i <= len(allmods) ; i := i + 1 )
		if ( allmods[i][1] == mmod[1] )
			return 0;
		endif
	endfor

	allmods.append( mmod );
	set_critical(0);
	
	return i;

endfunction


function AddToPoisonMod( byref currentmod , byref mmod )

	set_critical(1);
	if( mmod[1] > currentmod[1] )
		currentmod[1] := mmod[1];
	endif
	
	if( mmod[2] > currentmod[2] )
		currentmod[2] := mmod[2];
	endif
	set_critical(0);

endfunction


function AddToStatMods( byref allmods , byref mmod )

	set_critical(1);
	var i;
	for( i := 1 ; i <= len(allmods) ; i := i + 1 )
		if ( TempModConflicts( allmods[i][1] , mmod[1] ) )
			return 0;
		endif
	endfor

	allmods.append( mmod );
	set_critical(0);
	
	return i;

endfunction


function TempModTouchesStrength( modname )

	return ( modname == "str" || modname == "cstr" );

endfunction


function TempModTouchesDexterity( modname )

	return ( modname == "dex" || modname == "cdex" );

endfunction


function TempModTouchesIntelligence( modname )

	return ( modname == "int" || modname == "cint" );

endfunction


function TempModIsSingleStat( modname )

	return (
		TempModTouchesStrength(modname) ||
		TempModTouchesDexterity(modname) ||
		TempModTouchesIntelligence(modname)
	);

endfunction


function TempModIsBlessPoly( modname )

	return (
		modname == "all" || modname == "call" ||
		modname == "ebless" || modname == "cebless" ||
		modname == "poly" || modname == "cpoly"
	);

endfunction


function TempModIsPoly( modname )

	return ( modname == "poly" || modname == "cpoly" );

endfunction


function TempModTouchesArmor( modname )

	return ( modname == "ar" || modname == "car" );

endfunction


function TempModTouchesParalyze( modname )

	return ( modname == "p" );

endfunction


function TempModConflicts( existing_mod , incoming_mod )

	if( existing_mod == incoming_mod )
		return 1;
	endif

	// Same-attribute stat mods conflict with each other, but different stat mods can coexist.
	if( (TempModTouchesStrength(existing_mod) && TempModTouchesStrength(incoming_mod)) ||
		(TempModTouchesDexterity(existing_mod) && TempModTouchesDexterity(incoming_mod)) ||
		(TempModTouchesIntelligence(existing_mod) && TempModTouchesIntelligence(incoming_mod)) )
		return 1;
	endif

	// One of: bless/all/poly family at a time.
	if( TempModIsBlessPoly(existing_mod) && TempModIsBlessPoly(incoming_mod) )
		return 1;
	endif

	// One AR instance at a time for direct AR buffs.
	if( TempModTouchesArmor(existing_mod) && TempModTouchesArmor(incoming_mod) )
		return 1;
	endif

	// Poly contributes AR as well, so do not allow AR buffs with active poly.
	if( (TempModIsPoly(existing_mod) && TempModTouchesArmor(incoming_mod)) ||
		(TempModTouchesArmor(existing_mod) && TempModIsPoly(incoming_mod)) )
		return 1;
	endif

	if( TempModTouchesParalyze(existing_mod) && TempModTouchesParalyze(incoming_mod) )
		return 1;
	endif

	return 0;

endfunction


function CanMod( who , stat , persistedprop := 0 )

	var modarray := "#mods";
	if( persistedprop )
		modarray := "mods";
	endif

	var currentmods := GetObjProperty( who , modarray );
	if (!currentmods)
		return 1;
	endif
	
	foreach mmod in currentmods
		if ( mmod[1] == stat )
			return 0;
		endif
	endforeach
		
	return 1;

endfunction


// 2026-12-24: CanMod() only sees a running mod of the same name. AddToStatMods() also refuses one that conflicts with
// a running mod (TempModConflicts), so ask this one before something is used up for a buff.
function CanModNoConflict( who , stat )

	var currentmods := GetObjProperty( who , "#mods" );
	if( !currentmods )
		return 1;
	endif

	foreach mmod in currentmods
		if( TempModConflicts( mmod[1] , stat ) )
			return 0;
		endif
	endforeach

	return 1;

endfunction


function CurePoison( who , sound := 0 , msg := 0)

	Set_Critical( 1 );
	
	var currentmod := GetObjProperty( who , "poison" );
	if( !currentmod && !who.poisoned)
		Set_Critical( 0 );
		return;
	endif

	EraseObjProperty(who, "poison_level");
	EraseObjProperty( who , "poison" );
	RestoreHpRegenRate( who );
	who.SetPoisoned( 0 );
	IncRevision(who);
	Set_Critical( 0 );
	BuffOff( who , "poison" );
	
	if( sound )
		PlaySoundEffectPrivate( who , sound , who );
	endif
	
	if( msg )
		PrintTextAbovePrivate( who , msg , who );
	endif

endfunction


//for name, graphic and color changes!
function DoPersistedMod( who , prop , newvalue , oldvalue , duration )

	var parms := {};
	parms[1] := who;
	parms[2] := prop;
	parms[3] := newvalue;
	parms[4] := oldvalue;
	parms[5] := duration;
	
	Start_Script( ":summoning:processpersistedmod" , parms );
	Sleepms(250);

endfunction


//for nonpersistedmods
function DoTempMod( who , stat , amt , duration , liche := 0)

	var parms := {};
	parms[1] := who;
	parms[2] := stat;
	parms[3] := CInt(amt);
	parms[4] := duration;
	if(liche)
		parms[5] := liche;
	endif
	
	Start_Script( ":summoning:processtempmod" , parms );
	Sleepms(250);

endfunction


function GetModAmount( who ) 

	var magery := GetEffectiveSkill( who , SKILLID_MAGERY );
	var amount := 5 + Cint(magery/7);
	if (GetObjProperty( who, CLASSEID_MAGE ))
		amount := ModifyWithMagicEfficiency( who, amount );
	endif
	if( !amount )
		amount := 1;
	endif

	return Cint(amount);

endfunction


function GetModDuration( who )

	var magery := GetEffectiveSkill( who , SKILLID_MAGERY );
	var duration := (magery * 20) + 5;
	//duration := ModifyWithMagicEfficiency( who , duration );
	if( !duration )
		duration := 1;
	endif
	//duration := (duration * 2);
	return Cint(duration);

endfunction


function GetPoisonRegenMod( plvl )

	case (plvl)
		0: return 100;
		1: return -500;
		2: return -750;
		3: return -2500;
		4: return -5000;
		5: return -5500;
		6: return -6000;
	endcase

/*	
		0: return 0;
		1: return -500;
		2: return -1000;
		3: return -2000;
		4: return -4000;
		5: return -8000;
		6: return -16000;
*/

endfunction


function PoisonLevel( who )

	var currentmod := GetObjProperty( who , "poison" );
	if( !currentmod )
		currentmod := {};
	endif
	
	if( !len(currentmod) )
		return 0;
	else
		return Cint( currentmod[1] );
	endif

endfunction


function PoisonProtected( cast_on , plvl, thiefPoison := 0 )

	if(thiefPoison)
		return 0;
	endif

	//var prot := "PoisonImmunity";
	var protserial := GetObjProperty( cast_on , "PoisonImmunity" );
	var protlvl := GetPoisonImmunityLevel( cast_on );
	
	var cmi := 0 - protlvl;
	var item;
	var charges;
	var cursed;
	
	if( protserial )
		foreach thing in ListEquippedItems( cast_on )
			if ( thing.serial == protserial )
				item := thing;
				charges := GetObjProperty( item , "PoisonImmunity" );
				cursed := GetObjProperty( item , "Cursed" );
				if (!charges)
					EraseObjProperty( cast_on , "PoisonImmunity" );
					EraseObjProperty( item, "PoisonImmunity" );
					PrintTextAbovePrivate(item , item.desc + " is out of charges!", cast_on );
					CheckForAnotherProtItem( cast_on , item , "PoisonImmunity" );
					IncRevision(item);
				endif
				break;
			endif
		endforeach
	endif

	if( charges >= plvl ) 
		charges := charges - plvl;
		setobjproperty( item , "PoisonImmunity" , charges );
		IncRevision(item);
		if( !cursed )
			PrintTextAbovePrivate( cast_on , "Your " + item.desc + " protected you from the poison!" , cast_on );
			return IMMUNED;
		else
			return CURSED;
		endif
		
	elseif( cmi >= plvl )
		return CURSED;
		
	elseif( protlvl >= plvl )
		PrintTextAbovePrivate( cast_on , "Your poison immunity protected you from the poison!" , cast_on );
		return IMMUNED;
	endif
		
	return 0;

	
endfunction


function RandomHairColor()

	return Random(46)+1102;

endfunction


// caster picks the damage table, duration and protection rules in processpoisonmod (a Thief caster
// gets the Thief table and pierces poison protection). credit is only who gets the kill: pass it
// alone when the poisoner must not change the damage, e.g. a dropped poison weapon. It defaults to
// the caster.
function SetPoison( who , plvl , msg := 0, caster := 0, shuriken := 0, credit := 0)

	if( plvl < 1 )
		plvl := 1;
	endif

	if( !credit )
		credit := caster;
	endif

	// processpoisonmod records the credit, once it knows whether this poisoning lands.
	// 2026-12-24: and the admin panel's poison history, for the same reason.
	var parms := {};
	parms[1] := who;
	parms[2] := plvl;
	parms[3] := Cstr( msg );
	parms[4] := caster;
	parms[5] := shuriken;
	parms[6] := credit;
	
	Start_script( ":summoning:processpoisonmod" , parms );
	Sleepms(250);

endfunction


function UndoTheMod( who , prop , amt , liche := 0 )

	var 	msg,
		sound;
		
	var 	oldvalue := amt;

	case (prop)
		"cstr":
		"str" :		SetStrengthMod(who, GetStrengthMod(who) - amt); 
					if(amt > 0)
						BuffOff(who, "strength");
					else
						BuffOff(who, "weaken");
					endif
		"cdex":
		"dex" :		SetDexterityMod(who, GetDexterityMod(who)-amt);
					if(amt > 0)
						BuffOff(who, "agility");
					else
						BuffOff(who, "clumsy");
					endif
		
		"cint":
		"int" :		SetIntelligenceMod(who, GetIntelligenceMod(who)-amt);
					if(amt > 0)
						BuffOff(who, "cunning");
					else
						BuffOff(who, "feeblemind");
					endif
		
		"car":
		"ar"  :		who.ar_mod := who.ar_mod - amt;
					msg := "Armor is now " + who.ar;
					sound := 0x01E3;
					BuffOff(who, "protection");
				
		"p"   :		who.SetParalyzed( 0 );
					BuffOff(who, "paralyze");
		"call":
		"all" :		SetStrengthMod(who, GetStrengthMod(who) - amt);
					SetDexterityMod(who, GetDexterityMod(who) - amt);
					SetIntelligenceMod(who, GetIntelligenceMod(who) - amt);
					if(amt > 0)
						BuffOff(who, "bless");
					else
						BuffOff(who, "curse");
					endif
		"cebless":
		"ebless": 
					SetStrengthMod(who, GetStrengthMod(who) - amt);
					SetDexterityMod(who, GetDexterityMod(who) - amt);
					SetIntelligenceMod(who, GetIntelligenceMod(who) - amt);
					if(amt > 0)
						BuffOff(who, "bless");
					else
						BuffOff(who, "curse");
					endif
		"cpoly":
		"poly":		
					if(!GetObjProperty( who, "IsLiche" ))
						who.ar_mod := who.ar_mod - cint( amt / 2 );
						msg := "Armor is now " + who.ar;
						SetStrengthMod(who, GetStrengthMod(who) - amt);
						SetDexterityMod(who, GetDexterityMod(who)-amt);
						SetIntelligenceMod(who, GetIntelligenceMod(who)-amt);
					else
						SetStrengthMod(who, GetStrengthMod(who) - amt);
						// 2026-12-24: liche is { Intelligence, Dexterity }, as processtempmod.src put them on;
						// another form's mod carries no pair and changed all three stats by amt
						if( !liche )
							liche := { amt, amt };
						endif
						SetDexterityMod(who, GetDexterityMod(who) - liche[2]);
						SetIntelligenceMod(who, GetIntelligenceMod(who) - liche[1]);
						EraseObjProperty( who, "IsLiche" );
						if(GetObjProperty( who, "Type" ) == "Undead")
							EraseObjProperty( who, "Type" );
						endif
					endif
					SendSysMessage( who , "You resume to your true form." );
					who.graphic := who.trueobjtype;
					who.color	:= GetObjProperty(who, "old_colah");
							
					if( who.dead )
						who.graphic := who.graphic + 2;
					endif
					sound := 0x01E3;
					BuffOff(who, "polymorph");
				
        "name": 	who.name := oldvalue;
					msg := "Your name is now " + who.name;
					sound := 0x01E3;
				
		"graphic" : 	who.graphic := oldvalue;
		
		"color"   : 	who.color := oldvalue;
		
		"spiritspeak":	if (!amt)
							RevokePrivilege( who, "hearghosts" );
						endif
				
        "title_prefix": who.title_prefix := oldvalue;
        	
        "title_suffix": who.title_suffix := oldvalue;
        	
		"gender":	who.gender := oldvalue;
		
		"hair":
					DestroyItem( GetEquipmentByLayer( who , LAYER_HAIR ));
					if (oldvalue)
						var newhair := CreateItemAtLocation(5288 , 1176 , 0, oldvalue, 1);
						newhair.color := GetObjProperty(who,"haircolor");
						EquipItem(who,newhair);
					endif
		"beard":
					DestroyItem(GetEquipmentByLayer(who,LAYER_BEARD));
					if (oldvalue)
						var newhair := CreateItemAtLocation(5288 , 1176 , 0, oldvalue, 1);
						newhair.color := GetObjProperty(who,"haircolor");
						EquipItem(who,newhair);
					endif
		"poison":
					RestoreHpRegenRate( who );
					who.SetPoisoned( 0 );
	endcase

	if( sound )
		PlaySoundEffectPrivate(who, sound, who);
	endif
	
	if( msg )
		PrintTextAbovePrivate(who,msg,who);
	endif
	IncRevision(who);
endfunction


// 2026-12-25: called at death. Ends the Liche form and nothing else: its own stat bonus comes off, every other running effect stays
function EndLicheForm( who )

	if( !GetObjProperty( who , "IsLiche" ) )
		return 0;
	endif

	Set_Critical( 1 );

	var newmods := {};
	var modarray := GetObjProperty( who , "#mods" );
	if( modarray )
		foreach mmod in modarray
			if( mmod[1] == "poly" )
				UndoTheMod( who , mmod[1] , mmod[2] , mmod[4] );
			else
				newmods.append( mmod );
			endif
		endforeach
	endif

	if( len( newmods ) )
		SetObjProperty( who , "#mods" , newmods );
	else
		EraseObjProperty( who , "#mods" );
	endif

	// Without a bonus (after a restart) only the marks are left
	EraseObjProperty( who , "IsLiche" );
	if( GetObjProperty( who , "Type" ) == "Undead" )
		EraseObjProperty( who , "Type" );
	endif

	Set_Critical( 0 );

	return 1;

endfunction


function WipeMods( who )

	Set_Critical( 1 );
	
	var had_mods := 0;
	var modarray := GetObjProperty( who , "#mods" );
	if( !modarray )
		modarray := {};
	else
		had_mods := 1;
	endif
	
	foreach mmod in modarray
		if(mmod[4])
			UndoTheMod( who , mmod[1] , mmod[2] , mmod[4] );
		else
			UndoTheMod( who , mmod[1] , mmod[2] );
		endif
	endforeach
	EraseObjProperty( who , "#mods" );
	
	
	var persitedmodarray := GetObjProperty( who , "mods" );
	var newmods := {};
	if( !persitedmodarray )
		persitedmodarray := {};
	else
		had_mods := 1;
	endif
	
	foreach mmod in persitedmodarray
		if( mmod[1] != "poison" )
			UndoTheMod( who , mmod[1] , mmod[2] );
		else
			newmods.append( mmod );
		endif
	endforeach
	
	if( len(newmods) )
		SetObjProperty( who , "mods" , newmods );
	else
		EraseObjProperty( who , "mods" );
	endif

	// Timed buffs that don't go through the mods arrays. Their casting scripts are still asleep;
	// they check ownership on waking (see spellprots.inc / #...Pid) and find nothing to undo.
	if( GetObjProperty( who , SPELLPROT_POISON ) )
		EraseObjProperty( who , SPELLPROT_POISON );
		BuffOff( who , "poisonimmunity" );
		had_mods := 1;
	endif

	if( GetObjProperty( who , SPELLPROT_DRAGONSKIN ) )
		EraseObjProperty( who , SPELLPROT_DRAGONSKIN );
		BuffOff( who , "dragonskin" );
		had_mods := 1;
	endif

	if( GetObjProperty( who , "ReactiveArmor" ) )
		EraseObjProperty( who , "ReactiveArmor" );
		EraseObjProperty( who , "#ReactiveArmorPid" );
		BuffOff( who , "reactivearmor" );
		had_mods := 1;
	endif

	var realname := GetObjProperty( who , "realname" );
	if( realname )
		SetName( who , realname );
		EraseObjProperty( who , "realname" );
		BuffOff( who , "incognito" );
		had_mods := 1;
	endif

	Set_Critical(0);
	
	return had_mods;

endfunction
