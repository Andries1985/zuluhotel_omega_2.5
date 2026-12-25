use uo;
use os;
use datafile;

include "include/time";

//////////////////////////////////////////////////////////////////////////////////////////
// Toadstool
//
// Logoff() - Records when the staff member logs off
//
//////////////////////////////////////////////////////////////////////////////////////////
function LogCommand(who, command, targ := 0, other := 0)

var timeanddate := SplitWords(NowString());
var date := timeanddate[1];
var time := timeanddate[2];
// NPCs have no account; CStr() of that error would create a datafile POL can't save
if (!who.acctname)
	return 0;
endif

var filename := CStr(who.acctname);
var file := OpenDataFile(":staff:"+filename);
if (!file)
	CreateDataFile( ":staff:"+filename, flags := DF_KEYTYPE_STRING );
	file := OpenDataFile(":staff:"+filename);	// 2026-12-24: creating does not open it, so a new account's first line was lost
endif
if (!file)
	return 0;
endif

var currentelement := file.FindElement(date);

if (!currentelement)
	currentelement := file.CreateElement(date);
endif

/* if (!currentelement)
	SendSysMessage(who, "There was a fatal error on your account. You are banned until it's sorted. Contact a dev!", 3, 33);
	sleep(5);
	who.acct.ban();
	DisconnectClient(who);
endif */

var settingprop := "["+time+" - "+who.x+","+who.y+","+who.z+"]"; // set log with time date, 

command := SplitWords(command, "/");
command := command[len(command)];
var toset := "CMD: "+command;

if (targ != 0)
	toset := toset+" - TGT: "+targ;
endif

if (other != 0)
	toset := toset+" - OTHER: "+other;
endif

settingprop := StaffLogFreeKey(currentelement, settingprop);
currentelement.SetProp(settingprop, toset);

UnloadDataFile(":staff:"+filename);

SetObjProperty(who, "#LogXYZ", {who.x, who.y, who.z});

endfunction

//////////////////////////////////////////////////////////////////////////////////////////
// Toadstool
//
// Logoff() - Records when the staff member logs off
//
//////////////////////////////////////////////////////////////////////////////////////////
function LogAction(who, action)

var timeanddate := SplitWords(NowString());
var date := timeanddate[1];
var time := timeanddate[2];
// NPCs have no account; CStr() of that error would create a datafile POL can't save
if (!who.acctname)
	return 0;
endif

var filename := CStr(who.acctname);
var file := OpenDataFile(":staff:"+filename);
if (!file)
	CreateDataFile( ":staff:"+filename, flags := DF_KEYTYPE_STRING );
	file := OpenDataFile(":staff:"+filename);	// 2026-12-24: as in LogCommand
endif
if (!file)
	return 0;
endif

var currentelement := file.FindElement(date);

if (!currentelement)
	currentelement := file.CreateElement(date);
endif

var settingprop := "["+time+" - "+who.x+","+who.y+","+who.z+"]"; // set log with time date, 

settingprop := StaffLogFreeKey(currentelement, settingprop);
currentelement.SetProp(settingprop, action);

UnloadDataFile(":staff:"+filename);

SetObjProperty(who, "#LogXYZ", {who.x, who.y, who.z});

endfunction

// 2026-12-24: a log line is keyed by second and place. When that key is taken, the next line gets
// " #2", " #3"... behind it, so every line is kept.
function StaffLogFreeKey(elem, key)

if (elem.GetProp(key) == error)
	return key;
endif

var n := 2;
while (elem.GetProp(key + " #" + n) != error)
	n := n + 1;
endwhile

return key + " #" + n;

endfunction
