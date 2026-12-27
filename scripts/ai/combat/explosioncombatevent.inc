include "include/random";

function process_combat_event(ev)

	ThrowPotion(ev.source);

        if (ev.type == SYSEVENT_DAMAGED)
		if ((GetHP(me) * 100/GetMaxHP(me)) < flee_point)
			EraseObjProperty(me,"#flees");
			flee(ev.source);
		endif
        endif

endfunction

function in_combat_event_loop(opponent)

	ThrowPotion(opponent);

endfunction

function post_combat()

	DisableCombatEvents();
	EnableMainEvents();

	SetWarMode( 0 );
	SetOpponent( 0 );

	sleep(1);
	look_around();

endfunction

function prepare_for_fight(opponent)

	DisableMainEvents();
	EnableCombatEvents();

endfunction

function ThrowPotion(you)

	if (!GetObjProperty(me,"#lastbreath"))
		SetObjProperty(me,"#lastbreath",ReadGameClock() + 5);
	endif

	if (GetObjProperty(me,"#lastbreath") > ReadGameClock() )
		return;
	endif

	SetObjProperty(me,"#lastbreath",ReadGameClock() + 5);

	// 2026-12-24: throws a real explosion potion (:alchemy:exploder: 3 seconds, then fire around the spot)
	if ( you and (distance(me,you)>2) and Random(2) and CheckLineOfSight(me,you) )

		// The potion never lies within reach: it is made at the hidden creation spot, cannot be
		// picked up or saved, and exploder.src uses it up as its first act.
		var potion := CreateItemAtLocation( 5288, 1176, 0, 0xdc09, 1, "britannia" );
		if (!potion)
			return;
		endif
		potion.movable := 0;
		potion.saveonexit := 0;
		SetObjProperty( potion, "noloot", 1 );

		var where := struct;
		where.+x := you.x;
		where.+y := you.y;
		where.+z := you.z;
		where.+realm := you.realm;

		PlayMovingEffectXYZ( me.x, me.y, me.z+15, where.x, where.y, where.z, 0x0f0d, 8, 0, 0, where.realm );

		var parms := {};
		parms[1] := me;
		parms[2] := potion;
		parms[3] := where;

		if (!start_script( ":alchemy:exploder", parms ))
			DestroyItem( potion );
		endif

	endif

endfunction
