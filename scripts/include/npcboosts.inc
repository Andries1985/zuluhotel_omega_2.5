use uo;
use os;

include "include/spelldata";
include "include/attributes";
include "include/dotempmods";
include "include/classes";
include "include/client";

// 2026-12-24: a monster heals or cures itself in answer to a hit at most once every 10 seconds
const NPC_SELFHEAL_SECONDS := 10;

function MayHealItself(healer)

	if (CInt(GetObjProperty(healer, "#NextSelfHeal")) > ReadGameClock())
		return 0;
	endif

	SetObjProperty(healer, "#NextSelfHeal", ReadGameClock() + NPC_SELFHEAL_SECONDS);
	return 1;

endfunction

// 2026-12-24: the health % below which a wounded monster runs. 0 = it stands its ground:
// bosses never flee, what cannot walk doesn't either, and every other monster flees once.
function NpcFleePoint(mob, fleepoint)

	if (GetObjProperty(mob, "LesserBoss") || GetObjProperty(mob, "Boss") || GetObjProperty(mob, "SuperBoss") || GetObjProperty(mob, "Champion"))
		return 0;
	endif

	if (mob.script == "immobile" || mob.script == "immobilespell" || GetObjProperty(mob, "#HasFled"))
		return 0;
	endif

	return fleepoint;

endfunction

// 2026-12-24: a mobile that was just resurrected is left alone for its 5 seconds of protection
function IsResProtected(mob)

	return (CInt(GetObjProperty(mob, "ResProtection")) >= ReadGameClock());

endfunction

// 2026-12-24: somebody a monster in combat may turn to: alive, in view, close enough and not staff
function CanTurnOn(mob, foe)

	if (!foe)
		return 0;
	endif

	if (foe.serial == mob.serial || foe.cmdlevel > 0 || foe.dead || foe.hidden || foe.concealed)
		return 0;
	endif

	if (foe.realm != mob.realm || Distance(mob, foe) >= 20 || IsResProtected(foe))
		return 0;
	endif

	return 1;

endfunction

function checkmymod(player)
	if(player.warmode && IsInSafeArea(player))
		SetObjProperty(player, "guardkill", 1);
		ApplyRawdamage(player, GetMaxHP(player) + 3);
	endif

	var allmods := GetObjProperty( player , "#mods" );
	if(allmods)
		var newmods := {};
		var i;
		for( i := 1 ; i <= len(allmods) ; i := i + 1 )
			if( ReadGameClock() >= allmods[i][3] )
				if(allmods[i][4])
					UndoTheMod( player , allmods[i][1] , allmods[i][2], allmods[i][4] );
				else
					UndoTheMod( player , allmods[i][1] , allmods[i][2] );
				endif
			else	
				newmods.append( allmods[i] );
			endif
		endfor
						
		if( len(newmods) )
			SetObjProperty( player , "#mods" , newmods );
		else
			EraseObjProperty( player , "#mods" );
		endif
	endif
    return;
endfunction