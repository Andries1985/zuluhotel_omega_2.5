//include ":spawnpoint:customnpc";
include "ai/setup/dressCustom";

set_critical(0);
var me := self();

var flee_point;

// 2026-12-24: a spawnpoint's own limit (CProp "Anchor", applied in modsetup.inc) goes before the template's
if (!GetObjProperty(me, "Anchor"))
	drop_anchor(me);
endif

flee_point := 10;

if (!me.backpack)
	var newbackpack := CreateItemAtLocation(me.x, me.y, me.z, 0xe75,1);
	EquipItem(me, newbackpack);
	if (!Random(100) )
		me.color := 1109;
		me.truecolor := me.color; // 2026-12-24: its own colour, so a dispel leaves it
		setobjproperty(me,"color",1109);
	endif
if (GetObjProperty(me, "customnpc"))
		foreach item in ListEquippedItems(me)
			if (item != newbackpack)
				Destroyitem(item);
			endif
		endforeach
		DressNPCCustom(me);
	endif
endif
