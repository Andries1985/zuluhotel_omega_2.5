use cfgfile;

// 2026-12-24: 1 on the test shard, 0 on live or when it can't be told.
// Every server has its own config/servers.cfg (not in git); the first GameServer in it names the port players use.
const TEST_SHARD_PORT := 2598;

function IsTestShard()

	var servers_cfg := ReadConfigFile( "::servers" );
	if( !servers_cfg )
		return 0;
	endif

	// the GameServer section has no name of its own, so its key is empty
	var gameserver := FindConfigElem( servers_cfg, "" );
	if( !gameserver )
		return 0;
	endif

	return ( CInt( gameserver.Port ) == TEST_SHARD_PORT );

endfunction
