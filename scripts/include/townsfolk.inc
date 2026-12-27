/////////////////////////////////////////////////////////////////////////////
// SayRandomFromArray - says a random string from the given array
/////////////////////////////////////////////////////////////////////////////
function SayRandomFromArray(arr)
        // 2026-12-24: the tables below hold lines 1 to 10
        var idx := Random(10) + 1;
        say(arr[idx]);
endfunction
// Shared sayings for disengaged event (dynamic array assignment)
var DISENGAGED_SAYINGS := array{};	// 2026-12-24: an array from the start, filled from 1
DISENGAGED_SAYINGS[1] := "Is it over?";
DISENGAGED_SAYINGS[2] := "Thank the heavens!";
DISENGAGED_SAYINGS[3] := "I survived... somehow.";
DISENGAGED_SAYINGS[4] := "That was too close!";
DISENGAGED_SAYINGS[5] := "I hope they're gone for good.";
DISENGAGED_SAYINGS[6] := "Back to safety at last.";
DISENGAGED_SAYINGS[7] := "I need a drink after that!";
DISENGAGED_SAYINGS[8] := "I thought I was done for.";
DISENGAGED_SAYINGS[9] := "Maybe I should lay low for a while.";
DISENGAGED_SAYINGS[10] := "Thank you, whoever helped me!";
// Shared sayings for random responses (dynamic array assignment)
var ENGAGED_SAYINGS := array{};	// 2026-12-24: as above
ENGAGED_SAYINGS[1] := "Help! Help! I'm being attacked!";
ENGAGED_SAYINGS[2] := "Somebody stop this madness!";
ENGAGED_SAYINGS[3] := "Guards! Guards!";
ENGAGED_SAYINGS[4] := "Why are you doing this?";
ENGAGED_SAYINGS[5] := "Please, I mean no harm!";
ENGAGED_SAYINGS[6] := "No! Stay away from me!";
ENGAGED_SAYINGS[7] := "Mercy! Mercy!";
ENGAGED_SAYINGS[8] := "What did I do to deserve this?";
ENGAGED_SAYINGS[9] := "Leave me alone!";
ENGAGED_SAYINGS[10] := "I just want to live!";

var DAMAGED_SAYINGS := array{};	// 2026-12-24: as above
DAMAGED_SAYINGS[1] := "Ouch! Heeelp!";
DAMAGED_SAYINGS[2] := "That hurts! Stop it!";
DAMAGED_SAYINGS[3] := "Aaaagh! Why?!";
DAMAGED_SAYINGS[4] := "By the virtues, that stings!";
DAMAGED_SAYINGS[5] := "No more, please!";
DAMAGED_SAYINGS[6] := "I'm bleeding!";
DAMAGED_SAYINGS[7] := "You fiend!";
DAMAGED_SAYINGS[8] := "Is this the end for me?";
DAMAGED_SAYINGS[9] := "I need a healer!";
DAMAGED_SAYINGS[10] := "Someone, save me!";
/////////////////////////////////////////////////////////////////////////////
//
// townsfolk.inc - Shared logic for city-bound civilian NPCs.
//
// Provides:
//   FleeOpenDistance(opponent) - run away and open doors
//   RunFromOpponent(opponent, halt_threshold) - full flee loop with town-bound enforcement
//   singsongs / PlayMidi / PlaySFX - music functions for minstrel/performer
//
// Requires (in the including script):
//   use npc; use os; use uo; use basic; use math;
//   include "include/eventid";
//   include "include/client";   (for SFX_MUSIC_* constants, music scripts only)
//   var me := Self();
//
// This include pulls in anchors.inc transitively, so scripts that include
// townsfolk.inc do NOT need a separate include "include/anchors".
//
/////////////////////////////////////////////////////////////////////////////

include "include/anchors";
include "include/eventid";

/////////////////////////////////////////////////////////////////////////////
//
//  FleeOpenDistance - open the distance between self and an opponent,
//  also tries nearby NPC doors.
//  Returns: 1 if distance is already 10, 0 if movement was attempted.
//
/////////////////////////////////////////////////////////////////////////////
function FleeOpenDistance( opponent, halt_threshold )
        var me := Self();
        if (Distance( me, opponent ) >= halt_threshold)
                return 1;
        endif

        TryOpenNearbyNpcDoors();
        StepCivilianThroughDoorIfNeeded();
        RunAwayFrom( opponent );
        return 0;
endfunction

/////////////////////////////////////////////////////////////////////////////
//
//  RunFromOpponent - shared flee loop used by civilian NPCs.
//  Responds to "hold" keyword, DISENGAGED, and damage events.
//  Returns 1 when the flee ends (opponent died/disengaged/held). The return
//  value is kept so existing callers' checks still compile.
//
/////////////////////////////////////////////////////////////////////////////
function RunFromOpponent( opponent, HALT_THRESHOLD )
        TurnAwayFrom( opponent );
        DisableEvents( SYSEVENT_ENTEREDAREA + SYSEVENT_LEFTAREA );

        var waittime;
  outer:
	while (opponent and !opponent.dead)
		waittime := FleeOpenDistance( opponent, HALT_THRESHOLD ) * 15;
		if (!waittime)
			waittime := 1;
		endif

		var ev := wait_for_event( waittime );
		case (ev.type)
			SYSEVENT_SPEECH:
				if (ev.text["hold"])
					say( "Very well then." );
					break outer;
				endif

			SYSEVENT_DISENGAGED:
				if (ev.source.serial == opponent.serial)
					SayRandomFromArray(DISENGAGED_SAYINGS);
					break outer;
				endif

			SYSEVENT_ENGAGED:
			SYSEVENT_DAMAGED:
				if (ev.source)
					if (ev.source.serial != opponent.serial)
						SayRandomFromArray(ENGAGED_SAYINGS);
					else
						// 2026-12-24: the event's type is a number
						if (ev.type == SYSEVENT_DAMAGED)
							SayRandomFromArray(DAMAGED_SAYINGS);
						endif
					endif
				endif

			SYSEVENT_OPPONENT_MOVED:

			SYSEVENT_ENTEREDAREA:
			SYSEVENT_LEFTAREA:
				// ignore
		endcase
	endwhile

        EnableEvents( SYSEVENT_ENTEREDAREA + SYSEVENT_LEFTAREA, HALT_THRESHOLD );
        SetWarMode( 0 );
        return 1;
endfunction

/////////////////////////////////////////////////////////////////////////////
// Music functions shared by minstrel and performer.
/////////////////////////////////////////////////////////////////////////////

function singsongs(singer, character)
        var counting := 1;
        var songcfg  := ReadConfigFile("songs");
        var maxsongs := FindConfigElem( songcfg, "songs");
        var numsongs := GetConfigInt( maxsongs, "number");
        var songnumb := Random(numsongs) + 1;
        var songelem := FindConfigElem( songcfg, songnumb);
        var midinum  := GetConfigString( songelem, "midi");
        var number   := GetConfigInt( songelem, "count");

        if ( midinum )
                PlayMidi( singer, character, midinum );
        else
                PlaySFX( character );
        endif

        while ( counting <= number )
                var linename := "line" + cint( counting );
                var song := GetConfigString( songelem, linename );
                say(song);
                sleep(4);
                counting := counting + 1;
        endwhile
endfunction

function PlayMidi(singer, character, song_id)
        var packet_id;
        var xdist := Abs(singer.x - character.x);
        var ydist := Abs(singer.y - character.y);

        foreach character in EnumerateOnlineCharacters()
                if ( xdist <= 15 and ydist <= 15 )
                        packet_id := "6D00" + song_id;
                        SendPacket( character, packet_id );
                endif
        endforeach
endfunction

function PlaySFX( character )
        var randy := Random(4);

        case( randy )
                0: playsoundeffect( character, SFX_MUSIC_LUTE_GOOD );
                1: playsoundeffect( character, SFX_MUSIC_HARP_LAP_GOOD );
                2: playsoundeffect( character, SFX_MUSIC_DRUM_GOOD );
                3: playsoundeffect( character, SFX_MUSIC_TAMBORINE_GOOD );
        endcase
endfunction
