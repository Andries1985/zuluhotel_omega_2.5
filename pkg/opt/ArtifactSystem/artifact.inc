use os;
use uo;
use storage;
include "include/objtype";
include "include/client";
include "include/random";


const ARTIFACT_BOX := "artifactbox";
const ARTIFACT_FONT_COLOR := 43;
// 2026-12-24: saved with the item (no #), so the date survives a restart. Also read by the use
// scripts in this package and by the tooltip (packethooks megacliloc itemdata.src).
const ARTIFACT_EXPIRE_PROP := "ArtifactExpireAt";

function getItemArtifactBox()
	
	var artifact_list := EnumerateItemsInContainer(getArtifactBox());
	if (!artifact_list || !artifact_list.Size())
		return 0;
	endif
	var rand := 1 + RandomInt(artifact_list.Size());

	return artifact_list[rand];
endfunction

function toArtifactBox(item)
	// Once recycled, relic expiry should reset on next pull from the artifact box.
	EraseObjProperty(item, ARTIFACT_EXPIRE_PROP);
	EraseObjProperty(item, "RelicUID");
	MoveItemToContainer(item, getArtifactBox());
endfunction

function getArtifactBox()
	var worldbank := OpenWorldBank();
	var artifact_box := FindRootItemInStorageArea( worldbank, ARTIFACT_BOX );
	if (!artifact_box)
		artifact_box := CreateRootItemInStorageArea( worldbank, ARTIFACT_BOX, UOBJ_BANKBOX);
	endif
	return artifact_box;
endfunction

function openArtifactBox(you)
	SendOpenSpecialContainer(you, getArtifactBox());
endfunction

function OpenWorldBank()
	var bank := FindStorageArea( "World Bank" );
	if (!bank)
		bank := CreateStorageArea( "World Bank" );
	endif
	if (!bank)
		syslog( "Unable to open or create world bank!" );
	endif
	return bank;
endfunction

function SweepExpiredArtifacts(scope)
	set_script_option(SCRIPTOPT_NO_RUNAWAY, 1);	// 2026-12-24: it looks at every stored item
	var now := ReadGameClock();
	var scanned := 0;
	var swept := 0;
	var errors := 0;

	var areas := StorageAreas();
	if (!areas)
		var msg := "[ArtifactSweep " + scope + "] no storage areas returned.";
		syslog(msg);
		print(msg);
		return 0;
	endif

	foreach area in areas
		if (!area)
			continue;
		endif

		// 2026-12-24: a storage area is not an item, its root items are looped directly.
		foreach storage_item in area
			if (!storage_item)
				continue;
			endif
			if (storage_item.isa(POLCLASS_CONTAINER))
				SweepExpiredArtifactsInContainer(storage_item, now, scanned, swept, errors);
			endif
		endforeach
	endforeach

	var summary := "[ArtifactSweep " + scope + "] scanned=" + scanned + " swept=" + swept + " errors=" + errors;
	syslog(summary);
	print(summary);
	return swept;
endfunction

function SweepExpiredArtifactsInContainer(container, now, byref scanned, byref swept, byref errors)
	if (!container)
		return;
	endif

	// 2026-12-24: the list already holds the contents of every bag inside (locked ones too), so no
	// second pass per bag; the pause keeps a sweep of all storage from slowing the shard.
	foreach item in EnumerateItemsInContainer(container, ENUMERATE_IGNORE_LOCKED)
		if (!item)
			continue;
		endif

		scanned := scanned + 1;
		if (scanned % 500 == 0)
			sleepms(50);
			if (!item)
				continue;
			endif
		endif

		if (GetObjProperty(item, "Artifact"))
			var expire_at := CInt(GetObjProperty(item, ARTIFACT_EXPIRE_PROP));
			if (expire_at && expire_at <= now)
				// The destroy script sends it back to the artifact box and clears the date.
				DestroyItem(item);
				if (item && GetObjProperty(item, ARTIFACT_EXPIRE_PROP))
					errors := errors + 1;
				else
					swept := swept + 1;
				endif
			endif
		endif
	endforeach
endfunction