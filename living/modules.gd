extends RefCounted
# Fictional game layouts keyed by the catalogue hull ID. Size is independent of mount type.
const SIZE = ["","S","M","L"]
const CUTTER = "WMEC 910"
const DDG = "DDG 107"
const HULLS = {
	CUTTER: {"name":"Thetis","power":7,"slots":[
		["Hangar",2,"air",.79],["Mast",1,"sensor",.42],
		["Hold",2,"stores",.59],["Foredeck",1,"mount",.22]]},
	DDG: {"name":"Gravely","power":16,"slots":[
		["Hangar",3,"air",.83],["Main mast",2,"sensor",.40],
		["Forward hold",2,"stores",.29],["Bow mount",3,"mount",.15],
		["Aft mast",1,"sensor",.53],["Aft hold",3,"stores",.63],
		["Aft mount",2,"mount",.73]]}
}
const STOCK = ["dolphin","lookout","lockers","lines"]
const ITEMS = {
	"dolphin":["MH-65 Dolphin","air",2,3,0,"120 min flight time. Can assist at sea."],
	"kite":["Kite UAV","air",1,1,40,"45 min + spare. Ship must handle rescues."],
	"pair":["Twin UAV bay","air",3,4,80,"Two Kites and a shared battery."],
	"lookout":["Patrol optics","sensor",1,1,0,"Visual ID at 6 NM in clear daylight."],
	"eo":["Stabilized optics","sensor",1,3,20,"25% longer ship visual ID in all weather."],
	"array":["Wide search array","sensor",2,4,60,"Extends surface radar coverage."],
	"lockers":["General stores","stores",1,0,0,"Standard fuel and inspection equipment."],
	"fuel":["Reserve tanks","stores",2,0,15,"20% less fuel gauge depletion underway."],
	"tools":["Inspection workshop","stores",2,1,20,"Inspections take 3 minutes instead of 4."],
	"lines":["Line launcher","mount",1,1,0,"Standard ship rescue radius of 1.7 NM."],
	"boat":["Rescue boat davit","mount",1,2,15,"Ship can assist at 2.4 NM. Air unchanged."],
	"gun":["Point-defense gun","mount",2,3,65,"Fleet combat integration pending."],
	"cells":["Missile cells","mount",3,5,100,"Fleet combat integration pending."]
}
const PREVIEW = ["pair","array","gun","cells"]
const DDG_FIT = ["pair","array","lockers","cells","lookout","fuel","lines"]

static func compatible(hull,index,item):
	if not HULLS.has(hull) or not ITEMS.has(item): return false
	var slots = HULLS[hull].slots
	if index<0 or index>=slots.size(): return false
	return slots[index][2]==ITEMS[item][1] and slots[index][1]>=ITEMS[item][2]

static func power(fit):
	var used = 0
	for id in fit: used += ITEMS[id][3]
	return used

static func valid(hull,fit):
	if not HULLS.has(hull) or fit.size()!=HULLS[hull].slots.size(): return false
	for i in fit.size():
		if not compatible(hull,i,fit[i]): return false
		if hull==CUTTER and fit[i] in PREVIEW: return false
	return power(fit)<=HULLS[hull].power

static func cost(fit,owned):
	var total = 0
	for id in fit:
		if id not in owned: total += ITEMS[id][4]
	return total

static func check(fit,owned,balance):
	if not valid(CUTTER,fit): return "Check slot size, type and available power."
	if cost(fit,owned)>balance: return "Need %d more CP."%(cost(fit,owned)-balance)
	return ""
