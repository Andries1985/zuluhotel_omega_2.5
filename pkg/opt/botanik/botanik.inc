use uo;
use cfgfile;
use os;
include ":gumps:yesno";

function counttree(leaves)

  var treecount:=0,cfg:=readconfigfile("tree"),restype:=0;

  foreach item in listitemsnearlocation(cint(leaves.x),cint(leaves.y),cint(leaves.z),3)
    restype:=cfg[item.objtype].product;
    if (restype) treecount:=treecount+1; endif
  endforeach

  return treecount;

endfunction

function fixtree(tree,regrow,amt,PlacedBy)
	setobjproperty(tree,"amt",amt);
	setobjproperty(tree,"death",0);
	setobjproperty(tree,"PlacedBy",PlacedBy);
	tree.movable := 0;
	// 2026-12-24: the fruit is worked out from this time, see TreeFruit()
	setobjproperty(tree,"FruitTime",ReadGameClock());
endfunction

// 2026-12-24: the fruit on a tree right now: one more every "regrown" seconds, up to "maxamount"
// (tree.cfg). "amt" is what was on it at "FruitTime". A tree without a FruitTime is full until
// its first harvest.
function TreeFruit(tree,elem)
	var most := cint(elem.maxamount);
	var wait := cint(elem.regrown);
	var amount := cint(getobjproperty(tree,"amt"));
	var since := cint(getobjproperty(tree,"FruitTime"));
	var now := ReadGameClock();

	if(!since)
		if(!getobjproperty(tree,"FirstSetup"))
			amount := most;
		endif
		since := now;
	elseif((wait > 0) and (amount < most))
		var grown := cint((now - since) / wait);
		amount := amount + grown;
		since := since + (grown * wait);
	endif

	if(amount >= most)
		amount := most;
		since := now;
	endif

	setobjproperty(tree,"amt",amount);
	setobjproperty(tree,"FruitTime",since);
	return amount;
endfunction

function DestroyTree(me, tree)
	if (YesNo(me,"Destroy it?")) 
		if(tree.objtype == 0xca8)
			DestroyItem(tree); 
		elseif(tree.objtype == 0xd1e)
			foreach item in listitemsnearlocation(tree.x, tree.y+2, tree.z, 0)
				if(item.objtype == 0xd1b)
					DestroyItem(item); 
				endif
			endforeach
			foreach item in listitemsnearlocation(tree.x, tree.y-2, tree.z, 0)
				if(item.objtype == 0xd1d)
					DestroyItem(item); 
				endif
			endforeach
			DestroyItem(tree); 
		else
			var tribe := readconfigfile("tree");
			foreach item in listitemsnearlocation(tree.x, tree.y, tree.z, 0)
				if(item.objtype == tribe[tree.objtype].treetype)
					DestroyItem(item); 
				endif
			endforeach
			DestroyItem(tree);
		endif
	endif
endfunction
