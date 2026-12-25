use uo;
use os;
use basic;

include "include/myutil";
include "include/attributes";
include "include/client";

//function returns 0 if the animal couldn't be created and/or
//if the mount wasn't destroyed; otherwise the new animal (2026-12-24: was 1)

function dismount( me, mount := 0 )

	set_critical(1);

	if( !mount )
		if( !me )
			set_critical(0);
			return 0;
		else
			if( !me.corpseType )
				mount := GetEquipmentByLayer( me, LAYER_MOUNT );
			else
				foreach item in ListRootItemsInContainerOfObjtype(me, 0x1f021)
					mount := item;
				endforeach
			endif
		endif
	endif

	if( !mount )
		set_critical(0);
		return 0;
	endif

	var critter := GetObjProperty( mount, "npctemplate" );
	if( !critter )
		critter := "horse";
	endif

	// 2026-12-24: in the rider's own realm; on a spot where a creature can't normally be made (a rider can
	// die on one) it is forced, so the mount isn't lost
	var animal := CreateNpcFromTemplate(critter, me.x, me.y, me.z, 0, me.realm);
	if( !animal )
		animal := CreateNpcFromTemplate(critter, me.x, me.y, me.z, 0, me.realm, 1);
	endif
	if( !animal )
		set_critical(0);
		return 0;
	endif

	SetObjProperty(animal, "nocut", 1);
	SetObjProperty(animal, "noloot", 1);

	// 2026-12-24: the mark goes by the mount being dismounted (made by a stone), not by the rider
	if( GetObjProperty( mount, "DMountStoneSerial" ) or critter == "donatorhorse" or critter == "donatorllama" or critter == "donatorostard" or critter == "donatorbear" )
		SetObjProperty( animal, "DonatorMount", 1);
		SetObjProperty( me, "DMountSerial", animal.serial);
	endif

	animal.color := mount.color;
	SetObjProperty( animal, "color", mount.color );

	if (GetObjProperty(mount, "petname"))
		animal.name := GetObjProperty(mount, "petname");
	endif

	if (Getobjproperty(mount,"pethp"))
		SetHP(animal,  Getobjproperty(mount,"pethp"));
	endif
	
	if (Getobjproperty(mount,"petmana"))
		SetMana(animal, Getobjproperty(mount,"petmana"));
	endif

	if (Getobjproperty(mount,"DMountStoneSerial"))
		SetObjProperty(animal,"DMountStoneSerial", Getobjproperty(mount,"DMountStoneSerial"));
	endif

	// 2026-12-24: a mount fed lately keeps that. Otherwise tamed.src starts a new count of 40 minutes, as always, so a
	// long ride never makes it hungry at once.
	if (CInt(Getobjproperty(mount,"freetime")) > ReadGameClock() + 2400)
		SetObjProperty(animal,"freetime", Getobjproperty(mount,"freetime"));
	endif

	if( me )
		if( me.corpseType )
			SetObjProperty(animal, "master", me.serial );
			var master := SystemFindObjectBySerial( CInt(GetObjProperty( me, "whose" )) );
			if( master )
				animal.script := "tamed";
				animal.setmaster( master );
			endif
			animal.facing := me.facing;
			RestartScript(animal);
		elseif( !me.npctemplate )
			SetObjProperty( animal, "master", me.serial );
			animal.setmaster( me );
			animal.script := "tamed";
			animal.facing := me.facing;
			RestartScript(animal);
		endif
	else
		SetObjProperty(animal,"killme",1);
	endif



	if (DestroyItem( mount ))
		set_critical(0);
		return animal;
	else
		set_critical(0);
		return 0;
	endif

endfunction