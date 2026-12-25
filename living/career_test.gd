extends "res://living/playthrough.gd"
var path = "user://career-test"
func boot():
	if p:
		p.queue_free()
		await process_frame
	p = load("res://living/Blue.tscn").instantiate()
	root.add_child(p)
	p.career.path = path
	p.slot = path+"-scenario"
	for i in 4: await process_frame
	mouse(200,465)
	await RenderingServer.frame_post_draw
	assert(p.page=="career" and p.career_ok)

func sail():
	var returning = false
	for i in 320:
		if not p.on_duty: break
		if p.career.data.phase=="return": returning = true
		fast()
		await process_frame
	assert(returning and p.page=="career")

func tap(x,y):
	mouse(x,y)
	await RenderingServer.frame_post_draw

func verify_modules():
	var m = preload("res://living/modules.gd")
	var sim = preload("res://living/world.gd")
	var baseline = sim.new(123,-1,1)
	var fitted = sim.new(123,-1,1)
	fitted.modules = ["kite","eo","fuel","boat"]
	baseline.helm(120)
	fitted.helm(120)
	assert(is_equal_approx(100.-fitted.s.fuel,.8*(100.-baseline.s.fuel)))
	assert(fitted.visual_range()==7.5 and baseline.visual_range()==6.)
	for w in [baseline,fitted]:
		var sos = w.s.contacts[3]
		sos.pos = w.s.own+Vector2(2.,0.)
		sos.deadline = 200
		w.assist(3)
	assert(baseline.s.saved==0 and fitted.s.saved==1)
	fitted.modules[2] = "tools"
	assert(m.valid(m.CUTTER,fitted.modules))
	var lead = fitted.s.contacts[0]
	lead.stage = "Held"
	lead.pos = fitted.s.own+Vector2(.2,0.)
	fitted.board(0)
	assert(fitted.s.board==0 and fitted.s.finish==180)
	var old = preload("res://living/career.gd").new()
	old.path = path+"-migration"
	old.data = old.fresh()
	assert(old.depart(1))
	var v1 = old.data.duplicate(true)
	for id in ["owned","spent","fit"]: v1.erase(id)
	v1.schema = 1
	var body = var_to_bytes(v1)
	var file = FileAccess.open(old.path+"1",FileAccess.WRITE)
	file.store_var({"body":body,"digest":Marshalls.raw_to_base64(body).sha256_text()})
	file.close()
	assert(old.open() and old.data.schema==2 and old.data.fit==m.STOCK and old.data.phase=="out")

func run():
	if "--refit-test" in OS.get_cmdline_user_args():
		await boot()
		var c = p.career
		assert(c.data.points==0 and c.data.fit==["kite","eo","fuel","lines"])
		await tap(200,510)
		assert(s.scout.kit==1 and not s.has_helo and p.world.visual_range()==7.5)
		assert(not c.refit(p.Mods.STOCK))
		for i in 15:
			fast()
			await process_frame
		key(KEY_T)
		var target = p.xy(s.own.move_toward(p.Sim.HOME,4.))
		mouse(target.x,target.y)
		assert(s.scout.target==p.Sim.ORBIT)
		for i in 9:
			fast()
			await process_frame
		key(KEY_F5)
		key(KEY_F9)
		assert(s.scout.target==p.Sim.ORBIT and not s.has_helo and "fuel" in p.world.modules)
		key(KEY_P)
		await RenderingServer.frame_post_draw
		await tap(220,360)
		assert(s.scout.target==-2)
		await snap("refit-return")
		await sail()
		assert(p.world.recovered() and p.career.data.points==0)
		await RenderingServer.frame_post_draw
		await tap(375,694)
		await tap(921,213)
		await tap(1000,712)
		assert(p.career.data.fit[0]=="dolphin" and p.career.data.points==0)
		await tap(147,711)
		key(KEY_ENTER)
		assert(s.has_helo and not s.scout.kit)
		print("Refit voyage passed")
		quit()
		return
	if "--resume-career-test" in OS.get_cmdline_user_args():
		await boot()
		assert(p.career.data.points==75 and p.career.data.ledger.size()==3)
		assert(p.career.data.phase=="port" and p.career.data.ship=="WMEC 910")
		var c = p.career
		assert(p.Mods.valid(p.Mods.DDG,p.Mods.DDG_FIT))
		assert(not c.refit(["gun","lookout","fuel","lines"]))
		assert(not c.refit(["pair","lookout","fuel","lines"]))
		await tap(375,694)
		assert(p.page=="yard")
		await tap(576,94)
		await tap(509,290)
		await tap(901,396)
		assert(p.ddg_draft[6]=="gun" and p.Mods.power(p.ddg_draft)==17)
		await tap(901,489)
		assert(p.ddg_draft[6]=="gun")
		await tap(178,289)
		await tap(902,395)
		assert(p.Mods.valid(p.Mods.DDG,p.ddg_draft) and p.ddg_draft[3]=="gun")
		await snap("yard-ddg")
		await tap(576,94)
		await tap(900,310)
		key(KEY_ESCAPE)
		assert(c.data.points==75 and c.data.fit==p.Mods.STOCK)
		key(KEY_R)
		await snap("yard")
		await tap(330,289)
		await tap(900,310)
		await tap(217,289)
		await tap(900,310)
		assert(p.Mods.power(p.draft)>7 and not c.refit(p.draft))
		await snap("yard-over")
		await tap(815,715)
		await tap(546,289)
		await tap(900,310)
		await tap(330,289)
		await tap(900,310)
		await tap(429,289)
		await tap(900,310)
		assert(p.draft==["kite","eo","fuel","lines"])
		await snap("yard-fit")
		var valid_path = c.path
		c.path += "/missing/"
		await tap(1014,713)
		assert(c.data.points==75 and c.data.fit==p.Mods.STOCK)
		c.path = valid_path
		await tap(1014,713)
		assert(c.data.points==0 and c.refit(p.draft) and c.data.points==0)
		assert(not c.refit(["kite","eo","tools","lines"]))
		await snap("yard-saved")
		print("Career relaunch passed")
		quit()
		return
	verify_modules()
	for i in 2:
		if FileAccess.file_exists(path+str(i)): DirAccess.remove_absolute(ProjectSettings.globalize_path(path+str(i)))
	await boot()
	await snap("career-desk")
	mouse(230,360)
	assert(p.on_duty and s.hull==1 and s.has_helo and not s.scout.kit)
	await snap("career-watch")
	key(KEY_X)
	assert(s.path.is_empty())
	mouse(1020,403)
	assert(not s.path.is_empty())
	for i in 14:
		fast()
		await process_frame
	key(KEY_F5)
	var elapsed = s.elapsed
	var pos = s.own
	assert(elapsed>0)
	await boot()
	key(KEY_ENTER)
	assert(p.on_duty and s.paused and s.elapsed==elapsed and pos==s.own)
	await sail()
	await snap("career-award")
	assert(p.career.data.points==40 and not p.career.settle(p.world,true))
	await boot()
	assert(p.career.data.points==40)
	mouse(200,510)
	assert(p.on_duty and p.career.data.kind==1)
	for i in 14:
		fast()
		await process_frame
	mouse(984,42)
	await RenderingServer.frame_post_draw
	mouse(220,360)
	assert(p.career.data.phase=="return")
	key(KEY_ESCAPE)
	assert(p.page=="career")
	key(KEY_ENTER)
	assert(s.paused and p.career.data.phase=="return")
	key(KEY_F9)
	assert(p.on_duty and s.paused)
	await sail()
	assert(p.career.data.points==40 and p.career.data.ledger.size()==2)
	await RenderingServer.frame_post_draw
	mouse(200,510)
	assert(p.on_duty and s.hull==1)
	for i in 220:
		if s.calls: break
		fast()
		await process_frame
	assert(s.calls.size()==1)
	key(KEY_SPACE)
	await RenderingServer.frame_post_draw
	mouse(962,210)
	key(KEY_L)
	assert(s.sortie==s.calls[0])
	var call = s.contacts[s.calls[0]]
	for i in 220:
		if s.air.distance_to(call.fix)<1.65: break
		fast()
		await process_frame
	key(KEY_A)
	assert(s.saved==1)
	key(KEY_P)
	await RenderingServer.frame_post_draw
	mouse(220,360)
	assert(s.sortie==-2 and p.career.data.phase=="return")
	await snap("career-recall")
	await sail()
	await snap("career-rescue")
	assert(p.career.data.ledger.back().earned==[0,10,15,10] and p.career.data.points==75)
	assert(not FileAccess.file_exists(p.slot))
	key(KEY_ESCAPE)
	assert(p.page=="home" and not p.started and p.hull==0 and p.departure==p.Sim.HOME)
	var c = p.career
	c.path = path+"/missing/"
	assert(c.depart(0)==null and c.data.phase=="port")
	c.path = path
	c.path = path+"-fault-"+str(Time.get_ticks_usec())
	var backup = c.path
	var watch = c.depart(0)
	assert(watch)
	c.inbound(watch,"Early return")
	assert(c.checkpoint(watch))
	c.path = backup+"/missing/"
	c.update(watch)
	assert(c.pending and c.data.ledger.size()==3 and c.data.phase=="return")
	c.path = backup
	c.update(watch)
	assert(not c.pending and c.data.ledger.size()==4 and c.data.points==75)
	var generation = c.data.generation
	for i in 2:
		var file = FileAccess.open(backup+str((generation+i)%2),FileAccess.WRITE)
		file.store_8(1)
		file.close()
		if i==0:
			assert(c.open() and c.warning and c.data.points==75)
		else:
			assert(not c.open() and c.warning)
	print("Career round trip passed")
	quit()
