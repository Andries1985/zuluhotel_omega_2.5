// 2026-12-24: the one IP ban list check, for scripts/misc/logon.src, scripts/misc/reconnect.src and
// .ipban (pkg/opt/ipban/textcmd/admin/ipban.src).
//
// A ban is a full address of four parts. A part of 255 and everything after it matches anything
// ("65.5.255.255" bans 65.5.*.*); every other part has to be the same number. A ban that starts
// with 255 matches nobody, so one entry can never close the shard for everyone.

use uo;
use os;
use datafile;

include ":accounts:accounts";	// ACCT_IsStaff()

const IPBAN_DATAFILE := ":ipban:bannedips";

function IPBan_Matches( ban, address )

	var ban_parts := SplitWords( CStr( ban ), "." );
	var ip_parts := SplitWords( CStr( address ), "." );
	if( len( ban_parts ) != 4 || len( ip_parts ) != 4 )
		return 0;
	endif

	var part;
	for( part := 1; part <= 4; part := part + 1 )
		if( CInt( ban_parts[part] ) == 255 )
			return ( part > 1 );
		elseif( CInt( ban_parts[part] ) != CInt( ip_parts[part] ) )
			return 0;
		endif
	endfor

	return 1;

endfunction

// 1 when this address is on the ban list. For the login hook, before a character is in the world.
function IPBan_IsListed( address )

	var ipdfile := OpenDataFile( IPBAN_DATAFILE );
	if( !ipdfile )
		return 0;
	endif

	var bannedele := ipdfile.FindElement( "BannedIPS" );
	var iplist := array{};
	if( bannedele )
		iplist := bannedele.PropNames();
	endif
	UnloadDataFile( IPBAN_DATAFILE );

	foreach ban in iplist
		if( IPBan_Matches( ban, address ) )
			return 1;
		endif
	endforeach

	return 0;

endfunction

// Tells the online staff and disconnects the character when its address is on the ban list.
function CheckIPBan( who )

	// Staff accounts are not locked out by an address ban; the same test as in the login hook.
	if( who.cmdlevel || ACCT_IsStaff( who.acct ) )
		return 0;
	endif

	var ipdfile := OpenDataFile( IPBAN_DATAFILE );
	if( !ipdfile )
		return 0;
	endif

	var bannedele := ipdfile.FindElement( "BannedIPS" );
	if( !bannedele )
		UnloadDataFile( IPBAN_DATAFILE );
		return 0;
	endif

	var iplist := bannedele.PropNames();
	UnloadDataFile( IPBAN_DATAFILE );

	foreach ban in iplist
		if( IPBan_Matches( ban, who.ip ) )
			foreach person in EnumerateOnlineCharacters()
				if( person.cmdlevel > 1 )
					SendSysMessage( person, "Account: "+who.acctname, 3, 53 );
					SendSysMessage( person, "Character: "+who.name, 3, 53 );
					SendSysMessage( person, "Tried logging in but is IP banned. Consider account ban?", 3, 43 );
				endif
			endforeach
			DisconnectClient( who );
			return 1;
		endif
	endforeach

	return 0;

endfunction
