extends "res://living/wake_test.gd"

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
	var water = p.ocean
	var wind = water.wind
	var frame = wind.solve(0.,0.)
	# Compare decimated samples with direct Fourier sums, independent of the FFT.
	for cell in [Vector2i.ZERO,Vector2i(3,11),Vector2i(15,7)]:
		var direct = 0.
		for mode in wind.modes:
			var i = int(mode.x)
			var k = Vector2(i%16,floori(i/16.))
			if k.x>=8: k.x-=16
			if k.y>=8: k.y-=16
			var alignment = maxf(0.,Vector2.from_angle(-.62).dot(k.normalized()))
			direct+=mode.w*alignment*alignment*cos(mode.y+TAU*k.dot(Vector2(cell))/16.)
		assert(absf(frame.get_pixelv(cell).r-direct)<.0001)
	assert(absf(wind.height(Vector2(-.5,2.))-wind.height(Vector2(319.5,2.)))<.0001)
	assert(water.spectrum.get_format()==Image.FORMAT_RGBA8)
	assert(is_equal_approx(water.wave_gain,1.))
	# Present several identified classes in succession to the actual optics.
	for kind in [0,4,1,2,3]:
		var target
		for c in s.contacts:
			if c.kind==kind:
				target = c
				break
		target.pos = s.own+Vector2(.25,-.05)
		target.fix = target.pos
		target.live = true
		target.known = true
		target.vel = Vector2(0,-13)
		s.selected = target.id
		key(KEY_O)
		key(KEY_F4)
		await snap("profile-"+str(kind))
		assert(p.optics and p.hulls[target.id].visible)
		assert(water.cam.is_position_in_frustum(p.hulls[target.id].position))
		key(KEY_F4)
		key(KEY_O)
		target.live = false
		await RenderingServer.frame_post_draw
		assert(not water.poses.has(p.hulls[target.id]))
	# Check the integration in isolation at two frame rates.
	var boat = Node3D.new()
	var ship = Node3D.new()
	var slower = Node3D.new()
	for node in [boat,ship,slower]: water.ride(node,Vector3.ZERO,30.,0.)
	var goal = Vector3(1.,.08,.04)
	for i in 12:
		water.ride(boat,goal,18.,1./60.)
		water.ride(ship,goal,154.,1./60.)
	for i in 6: water.ride(slower,goal,154.,1./30.)
	assert(boat.position.y>ship.position.y and boat.position.y<1.)
	assert(absf(ship.position.y-slower.position.y)<.00001)
	for node in [boat,ship,slower]:
		water.poses.erase(node)
		node.free()
	print("Sea state profiles passed")
	quit()
