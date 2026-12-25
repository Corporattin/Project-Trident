extends RefCounted
const Sim = preload("res://living/world.gd")
const Mods = preload("res://living/modules.gd")
const SHIP = "WMEC 910"
const TITLES = ["Kingston shakedown","Blue Current patrol"]
var path = "user://kingston-career" if not OS.get_cmdline_args().has("--script") else "user://test-career"
var data = {}
var warning = ""
var changed = false
var pending = {}

func fresh():
	return {"schema":2,"fit":Mods.STOCK.duplicate(),"owned":Mods.STOCK.duplicate(),"spent":{},"generation":0,"ship":SHIP,"points":0,"ledger":[],
		"phase":"port","mission":0,"watch":{},"kind":0,"time":0,"reason":"","progress":[0,0]}

func read_copy(file_name):
	if not FileAccess.file_exists(file_name): return {}
	var file = FileAccess.open(file_name,FileAccess.READ)
	if not file or file.get_length()<12: return {}
	var packet = file.get_var(false)
	if not packet is Dictionary or not packet.get("body") is PackedByteArray: return {}
	if packet.get("digest")!=Marshalls.raw_to_base64(packet.body).sha256_text(): return {}
	var d = bytes_to_var(packet.body)
	if not d is Dictionary: return {}
	if d.get("schema")==1:
		d.schema = 2
		d.fit = Mods.STOCK.duplicate()
		d.owned = Mods.STOCK.duplicate()
		d.spent = {}
	var defaults = fresh()
	for k in defaults:
		if typeof(d.get(k))!=typeof(defaults[k]): return {}
	if d.schema!=2 or d.ship!=SHIP or d.phase not in ["port","out","return"] or d.kind not in [0,1]: return {}
	var total = 0
	for i in d.ledger.size():
		var entry = d.ledger[i]
		if not entry is Dictionary or entry.get("id")!=i+1 or not entry.get("award") is int: return {}
		total += entry.award
	if not Mods.valid(SHIP,d.fit) or d.points<0: return {}
	var inventory = Mods.STOCK.duplicate()
	for id in d.spent:
		if not Mods.ITEMS.has(id) or id in Mods.PREVIEW or id in inventory: return {}
		if not d.spent[id] is int or d.spent[id]<=0: return {}
		inventory.append(id)
		total -= d.spent[id]
	if d.owned!=inventory or Mods.cost(d.fit,d.owned)!=0: return {}
	if total!=d.points or d.mission!=d.ledger.size()+int(d.phase!="port"): return {}
	if d.phase!="port":
		var sim = Sim.new()
		if not sim.restore_state(d.watch.duplicate(true)): return {}
		if sim.s.zone!=0 or sim.s.hull!=1 or sim.s.scout.kit!=int("kite" in d.fit) or sim.s.has_helo!=("dolphin" in d.fit): return {}
	return d

func open():
	warning = ""
	data = fresh()
	var broken = false
	for i in 2:
		var name = path+str(i)
		var d = read_copy(name)
		if d.is_empty():
			if FileAccess.file_exists(name): broken = true
		elif d.generation>data.generation: data = d
	if broken:
		warning = "Recovered last valid checkpoint." if data.generation else "Unreadable career. Files preserved."
		if not data.generation: return false
	return true

func commit(next):
	next.generation = data.generation+1
	var name = path+str(next.generation%2)
	var file = FileAccess.open(name+".tmp",FileAccess.WRITE)
	warning = "Save failed. Check storage and retry."
	if not file: return false
	var body = var_to_bytes(next)
	file.store_var({"body":body,"digest":Marshalls.raw_to_base64(body).sha256_text()},false)
	file.flush()
	var ok = file.get_error()==OK
	file.close()
	if not ok or read_copy(name+".tmp").is_empty(): return false
	if DirAccess.rename_absolute(ProjectSettings.globalize_path(name+".tmp"),ProjectSettings.globalize_path(name))!=OK: return false
	data = next
	warning = ""
	changed = false
	return true

func refit(fit):
	if data.phase!="port" or pending: return false
	warning = Mods.check(fit,data.owned,data.points)
	if warning: return false
	if data.fit==fit: return true
	var next = data.duplicate(true)
	next.fit = fit.duplicate()
	for id in fit:
		if id in next.owned: continue
		next.owned.append(id)
		next.spent[id] = Mods.ITEMS[id][4]
		next.points -= next.spent[id]
	return commit(next)

func depart(kind):
	if data.phase!="port" or kind not in [0,1]: return null
	var next = data.duplicate(true)
	next.mission += 1
	next.kind = kind
	next.reason = ""
	next.progress = [0,0]
	next.phase = "out"
	var start = Sim.Map.new(0).ports[0].mooring
	var goal = start.move_toward(Sim.HOME,2.) if kind==0 else Sim.HOME
	var sim = Sim.new(62122+next.mission,0,1,start,goal)
	sim.modules = next.fit.duplicate()
	sim.fit_scout(int("kite" in next.fit),"dolphin" in next.fit)
	sim.sense()
	if not kind:
		sim.s.log.clear()
		sim.note("Shakedown. Follow the plotted course to the checkpoint.")
		for c in sim.s.contacts: c.call_at = 0
	next.watch = sim.s.duplicate(true)
	return sim if commit(next) else null

func checkpoint(sim):
	if data.phase=="port": return false
	var next = data.duplicate(true)
	next.watch = sim.s.duplicate(true)
	return commit(next)

func inbound(sim,reason):
	var s = sim.s
	if data.phase=="out":
		data.phase = "return"
		data.reason = reason
		data.progress = [roundi(55.*s.correct/3.),10*s.saved] if data.kind else [0,0]
		if reason=="Checkpoint reached": data.progress = [30,0]
		for c in s.contacts: c.call_at = 0
		s.board = -1
		s.service = 0
		if s.sortie!=-1: sim.recall()
		if s.scout.kit: sim.scout_order(-2)
	s.result = ""
	s.paused = false
	s.set_speed = int(sim.unit.cruise)
	var msg = sim.route(s.departure)
	if not sim.route_accepted:
		sim.stop()
		s.paused = true
	changed = true
	return "Returning to Kingston. Recover aircraft before arrival." if sim.route_accepted else msg

func settle(sim,safe):
	if data.phase=="port": return false
	var s = sim.s
	var next = data.duplicate(true)
	var earned = next.progress.duplicate()
	var progress = earned[0]+earned[1]>0
	earned.append((5 if next.kind==0 else 15) if progress and not s.collisions and not s.errors else 0)
	earned.append((5 if next.kind==0 else 10) if safe and progress and s.air_left>0 and not s.scout.lost else 0)
	var award = earned.reduce(func(a,b):return a+b,0)
	next.points += award
	next.time += s.elapsed+(3600 if safe else 21600)
	next.ledger.append({"id":next.mission,"kind":next.kind,"reason":next.reason,"safe":safe,
		"earned":earned,"award":award,"fuel":s.fuel,"elapsed":s.elapsed,"correct":s.correct,"saved":s.saved})
	next.phase = "port"
	next.watch = {}
	if commit(next): return true
	pending = next
	return false

func update(sim):
	var s = sim.s
	if pending:
		if commit(pending): pending = {}
		return
	if data.phase=="port": return
	var failure = s.result in ["Fuel exhausted","Relieved of command"]
	if data.phase=="out":
		if s.result: inbound(sim,s.result)
		elif data.kind==0 and s.own.distance_to(s.destination)<.09:
			inbound(sim,"Checkpoint reached")
			sim.note("Checkpoint reached. Returning to Kingston.",true)
	if data.phase!="return": return
	var home = s.own.distance_to(s.departure)<=.18 and s.sortie==-1 and sim.recovered()
	if home or failure or s.elapsed>=Sim.LIMIT+14400:
		sim.stop()
		s.paused = true
		s.result = ""
		settle(sim,home and not failure)
