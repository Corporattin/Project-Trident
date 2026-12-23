extends SceneTree
# Exercise the viewport using mouse and keyboard events. World access below is for
# the seed, isolated save path, reading displayed state and checking assertions.
var p
var s:
	get: return p.world.s
func _initialize():
	call_deferred("run")
func key(k):
	for down in [true,false]:
		var e = InputEventKey.new()
		e.keycode = k
		e.pressed = down
		root.push_input(e,true)
func mouse(x,y,b=1):
	for down in [true,false]:
		var e = InputEventMouseButton.new()
		e.position = Vector2(x,y)
		e.button_index = b
		e.pressed = down
		root.push_input(e,true)
func snap(id):
	await RenderingServer.frame_post_draw
	var image = root.get_texture().get_image()
	image.resize(960,600)
	image.save_png(ProjectSettings.globalize_path("res://").path_join("../blue-"+id+".png"))
func fast():
	if s.rate!=4 or s.paused:
		mouse(988,733)
func run():
	p = load("res://living/Blue.tscn").instantiate()
	root.add_child(p)
	p.slot = ProjectSettings.globalize_path("res://.playthrough-save")
	p.menu_seed = 62123
	for j in 4:
		await process_frame
	await snap("home")
	mouse(176,363)
	await process_frame
	assert(p.page=="brief")
	await snap("brief")
	mouse(219,657)
	await process_frame
	assert(p.started and s.number==62123)
	await snap("chart")
	key(KEY_B)
	assert(s.board==-1)
	key(KEY_SPACE)
	var stopped = s.elapsed
	await process_frame
	await process_frame
	assert(stopped==s.elapsed)
	mouse(589,114)
	mouse(469,114)
	await RenderingServer.frame_post_draw
	assert(p.paper.priority and p.paper.paired and p.paper.magnification>1)
	assert(p.SMALL.has_point(p.xy(s.own)) and p.SMALL.has_point(p.xy(s.contacts[0].fix)))
	for contact in s.contacts:
		if not contact.lead and contact.id!=s.selected:
			assert(not p.paper.included(contact))
	await snap("priority")
	key(KEY_2)
	await RenderingServer.frame_post_draw
	assert(p.SMALL.has_point(p.xy(s.contacts[1].fix)))
	key(KEY_1)
	key(KEY_V)
	key(KEY_I)
	await RenderingServer.frame_post_draw
	assert(p.compact and not p.chart)
	await snap("plot")
	mouse(1166,362)
	await RenderingServer.frame_post_draw
	assert(p.chart and p.paper.paired and s.selected==0)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	mouse(1180,117)
	assert(not p.compact)
	key(KEY_V)
	key(KEY_D)
	key(KEY_HOME)
	await RenderingServer.frame_post_draw
	assert(not p.paper.priority and not p.paper.paired and p.paper.magnification==1)
	key(KEY_SPACE)
	for j in 4:
		key(KEY_UP)
	assert(s.set_speed==30)
	var view = p.xy(s.contacts[0].fix)
	mouse(view.x,view.y,2)
	assert(s.follow==0)
	key(KEY_V)
	while not s.contacts[0].known:
		fast()
		await process_frame
	assert(s.rate<=1)
	key(KEY_H)
	key(KEY_B)
	for j in 30:
		fast()
		await process_frame
	await snap("approach")
	key(KEY_O)
	await snap("optics")
	assert(p.optics and p.ocean.cam.fov<36)
	key(KEY_F4)
	await snap("clean")
	assert(p.clean and p.buttons.is_empty())
	key(KEY_F4)
	key(KEY_O)
	key(KEY_V)
	key(KEY_D)
	key(KEY_Z)
	var seen_rescue = false
	var checked_save = false
	var reviewed = false
	for frame in 1650:
		if s.result:
			break
		var busy = false
		for n in s.calls:
			var call = s.contacts[n]
			if call.done: continue
			if s.sortie!=n:
				key(KEY_SPACE) if not s.paused else null
				await process_frame
				mouse(962,210)
				assert(s.selected==n and p.paper.priority and p.paper.paired and p.paper.included(call))
				key(KEY_L)
				assert(s.sortie==n)
				if not seen_rescue:
					await snap("sos")
					seen_rescue = true
			if s.air.distance_to(call.fix)<1.65:
				key(KEY_A)
				key(KEY_R)
				assert(call.done)
				print("Assisted at ",p.world.stamp())
			busy = true
			break
		if not busy:
			for i in 3:
				var c = s.contacts[i]
				if c.done: continue
				if s.selected!=i:
					key(KEY_1+i)
				if c.stage=="Open":
					if c.known and c.live:
						key(KEY_H)
					elif s.follow!=i:
						key(KEY_F)
				elif c.stage=="Held" and s.board==-1:
					if s.follow!=i or s.own.distance_to(c.fix)<=1.5 or s.offset>1.5:
						key(KEY_B)
				elif c.stage=="Evidence":
					if not reviewed:
						await snap("evidence")
						reviewed = true
					await process_frame
					mouse(969 if c.report.begins_with("Undeclared") else 1140,514)
					assert(c.done)
					print("Ruling ",i," ",p.world.stamp()," ",c.stage)
				break
		if s.board>=0 and not checked_save:
			key(KEY_F5)
			var at = s.elapsed
			var pos = s.own
			await process_frame
			key(KEY_F9)
			assert(s.paused and s.elapsed==at and s.own==pos and s.board>=0)
			checked_save = true
			key(KEY_D)
			key(KEY_Z)
			await RenderingServer.frame_post_draw
			await snap("boarding")
			DirAccess.remove_absolute(p.slot)
		fast()
		await process_frame
		if frame%200==0:
			print(p.world.stamp()," ",s.selected," ",s.follow," ",p.selected().stage," ",s.last_event)
	print("Result ",s.result," cases ",s.correct," rescues ",s.saved," errors ",s.errors)
	await snap("report")
	assert(s.correct==3 and s.saved==2 and s.errors==0 and checked_save and p.page=="report")
	mouse(210,680)
	await process_frame
	key(KEY_M)
	await process_frame
	assert(p.page=="atlas")
	key(KEY_ESCAPE)
	assert(p.page=="brief")
	key(KEY_ESCAPE)
	key(KEY_ENTER)
	await process_frame
	await RenderingServer.frame_post_draw
	assert(p.page=="report")
	mouse(486,680)
	await RenderingServer.frame_post_draw
	await process_frame
	assert(s.number==62123 and s.correct==0 and s.elapsed<10)
	mouse(983,47)
	await RenderingServer.frame_post_draw
	assert(p.page=="stand")
	mouse(212,352)
	await RenderingServer.frame_post_draw
	await process_frame
	assert(s.result=="Stood down" and p.page=="report")
	print("Living patrol passed")
	quit()
