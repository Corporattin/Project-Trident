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

func run():
	if "--resume-career-test" in OS.get_cmdline_user_args():
		await boot()
		assert(p.career.data.points==75 and p.career.data.ledger.size()==3)
		assert(p.career.data.phase=="port" and p.career.data.ship=="WMEC 910")
		key(KEY_ENTER)
		assert(s.hull==1 and p.career.data.mission==4)
		print("Career relaunch passed")
		quit()
		return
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
