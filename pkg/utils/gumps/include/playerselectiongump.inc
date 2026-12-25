use uo;
use os;
use util;

include ":gumps:gumps";

function SelectCharacter( mobile, cmdlevel:=0 )

        var gump := GFCreateGump();

	GFResizePic( gump, 0, 0, GFGetCfgConst( "Defaults", "BackGround" ), 310, 380 );

	GFResizePic( gump, 15, 15, GFGetCfgConst( "Defaults", "ForeGround" ), 280, 25 );
	GFResizePic( gump, 15, 45, GFGetCfgConst( "Defaults", "ForeGround" ), 280, 320 );

        GFAddAlphaRegion( gump, 0, 0, 310, 380 );

	GFTextLine( gump, 30, 15, 1720, "Select Player (online)" );

	var names_list := GetCharactersList( cmdlevel ),
	    num_players := names_list.Size(),
            list_keys := names_list.Keys(),
	    counter := 0,
	    y_pos := 60;

	GFPage( gump, 1 );
	foreach name in ( list_keys )

                GFTextLine( gump, 25, y_pos, 2100, name );
		GFAddButton( gump, 261, y_pos+3, 2117, 2118, GF_CLOSE_BTN, _name_iter );

		y_pos += 20;
		counter += 1;

		if( counter >= 14 && _name_iter < num_players )
			GFAddButton( gump, 280, 320, 0xA92, 0xA93, GF_PAGE_BTN, gump.cur_page+1 );
			GFPage( gump, gump.cur_page+1 );
			GFAddButton( gump, 280, 60, 0xA90, 0xA91, GF_PAGE_BTN, gump.cur_page-1 );
			counter := 0;
			y_pos := 60;
		endif
		SleepMS(2);
	endforeach

	var input := GFSendGump( mobile, gump );
	if( !input )
		SendSysMessage( mobile, "Cancelled." );
		return 0;
	endif

	input := input[0];

        var result := list_keys[input],
            serial := names_list[result];

        var character := SystemFindObjectBySerial( serial, SYSFIND_SEARCH_OFFLINE_MOBILES );

	return character;
endfunction

function GetCharactersList( cmdlevel );

	// 2026-12-24: only the characters online, so the window opens at once and fits; a second character with the
	// same name is listed with its number
	var the_list := dictionary; // Used to store names in alphabetical order
	foreach character in ( EnumerateOnlineCharacters() )
		if( character.cmdlevel <= cmdlevel )
			var list_name := character.name;
			if( the_list.Exists( list_name ))
				list_name := list_name+" ("+character.serial+")";
			endif
			the_list.Insert( list_name, character.serial );
		endif
	endforeach

	return the_list;
endfunction
