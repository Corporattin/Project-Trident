extends "res://living/playthrough.gd"
# Manual benchmark. Paused fixed camera, deterministic visible surface contacts.
func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 5: await process_frame
	p = current_scene
	p.menu_seed = 62123
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	if not s.paused: key(KEY_SPACE)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	key(KEY_F4)
	p.auto_frame = false
	p.ocean.yaw = 0.
	p.ocean.distance = 550.
	p.ocean.pitch = .83
	s.speed = 21.
	for count in [0,1,6]:
		for c in s.contacts:
			c.live = c.id<count
			c.known = c.live
			if not c.live: continue
			c.held = false
			c.pos = s.own+Vector2(-.075+.15*(c.id%2),-.1+.1*floori(c.id/2.))
			c.vel = Vector2(0,-14)
		for i in 16:
			s.elapsed+=6
			p.prior_own = s.own+Vector2(0,s.speed/1800.)
			p.record_stern()
			s.own.y-=.018
			for c in s.contacts:
				if c.live: c.pos.y-=.012
		for i in 32: await RenderingServer.frame_post_draw
		assert(p.ocean.sea.get_shader_parameter("nearby")==count)
		var times = []
		var solves = []
		var last = Time.get_ticks_usec()
		for i in 60:
			for frame in 5:
				var tick = p.ocean.wind.tick
				p.scenery+=1./60.
				await RenderingServer.frame_post_draw
				if tick!=p.ocean.wind.tick: solves.append(p.ocean.wind.last_cost_us)
			p.ocean.view.get_texture().get_image()
			var now = Time.get_ticks_usec()
			times.append((now-last)*.0002)
			last = now
		times.sort()
		solves.sort()
		print("FFT update median us ",solves[solves.size()/2]," max ",solves.back())
		print("contacts %d median %.2f ms p95 %.2f ms"%[count,times[30],times[56]])
		await snap("bench-"+str(count))
	quit()
