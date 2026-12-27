// include "include/starteqp";
//include ":spawnpoint:customnpc";
include "ai/setup/dressCustom";

set_critical(0);
var ammotype;
var ammoamount;
var theammo;

var spells := {};
var me := self();

drop_anchor(me);

var npccfg := readconfigfile("::npcdesc");
var speechelem := npccfg[me.npctemplate];
var flee_point := speechelem.flee_point;
if (!flee_point)
        flee_point := 10;
endif

var mybow := npccfg[me.npctemplate].missileweapon;

if (!me.backpack)
	var newbackpack := CreateItemAtLocation(me.x, me.y, me.z, 0xe75,1);
	EquipItem(me, newbackpack);
	if (npccfg[me.npctemplate].colorrange)
		var parms := splitwords(npccfg[me.npctemplate].colorrange);
		me.color := Random(cint(parms[2]) - cint(parms[1]))+cint(parms[1]);
		me.truecolor := me.color; // 2026-12-24: its own colour, so a dispel leaves it
		setobjproperty(me,"color",me.color);
	endif
	if (npccfg[me.npctemplate].dress)
		var parms := {};
		parms[1]:= me;
		parms[2]:= npccfg[me.npctemplate].dress;
		start_script("::/misc/dressme", parms);
	elseif (GetObjProperty(me, "customnpc"))
		foreach item in ListEquippedItems(me)
			if (item != newbackpack)
				Destroyitem(item);
			endif
		endforeach
		DressNPCCustom(me);
	elseif (npccfg[me.npctemplate].equip)
    		EquipFromTemplate(me, npccfg[me.npctemplate].equip);
	endif

	if (npccfg[me.npctemplate].ammotype)
		ammotype := npccfg[me.npctemplate].ammotype;
		if (ammotype)
			if(mybow)
        		equipfromtemplate(me, CStr(mybow));
			endif
        	ammoamount := npccfg[me.npctemplate].ammoamount;
			if (!ammoamount)
				ammoamount := 50;
			endif
			theammo := createiteminbackpack(me, ammotype, ammoamount);
		endif
	endif

	if( me.name["<random>"] )
		if ((me.graphic == 400) or (me.graphic == 401))
			me.gender := Random(2);
			me.graphic := 400 + me.gender;
		endif
		SetName ( me , RandomName( me ) );
	endif

	if ( npccfg[me.npctemplate].mount )
		var mymount := CreateItemAtLocation(5288,1176,0,0x1F021,1);
		var mountparms := splitwords(npccfg[me.npctemplate].mount);
		mymount.graphic := cint(mountparms[1]);
		mymount.color := cint(mountparms[2]);
		EquipItem(me, mymount);
	endif

//	MagicalEquip(me);

elseif (npccfg[me.npctemplate].ammotype)
	// 2026-12-24: on every later start of the AI: find the ammunition it was given at the first one
	ammotype := npccfg[me.npctemplate].ammotype;
	theammo := FindObjtypeInContainer(me.backpack, CInt(ammotype));
endif

// 2026-12-24: it puts what it holds in its own pack and remembers it. The property is saved, so the
// weapon is taken back after an AI or server restart too; modsetup.inc hands out no other meanwhile.
function StowWeapons()

	var stowed := {};
	var held := GetEquipmentByLayer(me, LAYER_HAND1);
	if (held)
		if (MoveItemToContainer(held, me.backpack))
			stowed.append(held.serial);
		endif
	endif
	held := GetEquipmentByLayer(me, LAYER_HAND2);
	if (held)
		if (MoveItemToContainer(held, me.backpack))
			stowed.append(held.serial);
		endif
	endif

	if (len(stowed))
		SetObjProperty(me, "StowedWeapons", stowed);
	endif

endfunction

// Takes the stowed weapons back in hand. meleeweapon: objtype of what it held meanwhile, if anything
function TakeStowedWeapons(meleeweapon := 0)

	var held;
	if (meleeweapon)
		held := GetEquipmentByLayer(me, LAYER_HAND1);
		if (held.objtype == meleeweapon)
			MoveItemToContainer(held, me.backpack);
		endif
		held := GetEquipmentByLayer(me, LAYER_HAND2);
		if (held.objtype == meleeweapon)
			MoveItemToContainer(held, me.backpack);
		endif
	endif

	var stowed := GetObjProperty(me, "StowedWeapons");
	EraseObjProperty(me, "StowedWeapons");
	if (stowed)
		foreach stowed_serial in stowed
			held := SystemFindObjectBySerial(CInt(stowed_serial));
			if (held.container.serial == me.backpack.serial)
				EquipItem(me, held);
			endif
		endforeach
	endif

endfunction

// Cornered: stows its bow and fights with one melee weapon, made once and kept in its pack
function DrawMeleeWeapon(meleeweapon)

	StowWeapons();
	var blade := FindObjtypeInContainer(me.backpack, meleeweapon);
	if (!blade)
		blade := CreateItemInInventory(me.backpack, meleeweapon, 1);
	endif
	SetObjProperty(blade, "noloot", 1);
	EquipItem(me, blade);

endfunction
