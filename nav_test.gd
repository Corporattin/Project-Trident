extends SceneTree
func _initialize():
	call_deferred("run")
func key(p,k):
	var e = InputEventKey.new()
	e.keycode = k
	e.pressed = true
	p._input(e)
func run():
	var p = load("res://Patrol.tscn").instantiate()
	root.add_child(p)
	key(p,KEY_ENTER)
	p.navigate(Vector2(100,475),false)
	assert(p.route.is_empty())
	p.navigate(Vector2(400,400),false)
	p.navigate(Vector2(500,400),true)
	key(p,KEY_V)
	p.advance(1)
	assert(p.ship==p.air and p.route.size()==2)
	p.advance(10)
	p.advance(10)
	assert(p.ship==Vector2(500,400) and p.air==p.ship)
	p.queue_free()
	await process_frame
	var w = load("res://Watch.tscn").instantiate()
	root.add_child(w)
	key(w,KEY_SPACE)
	w._process(6)
	var n = w.f.tick
	key(w,KEY_V)
	assert(w.cinema and w.f.tick==n)
	key(w,KEY_SPACE)
	for i in 6:
		await RenderingServer.frame_post_draw
	var img = root.get_texture().get_image()
	img.resize(800,500)
	img.save_png(ProjectSettings.globalize_path("res://").path_join("../watchview.png"))
	key(w,KEY_2)
	key(w,KEY_V)
	assert(w.active==1 and w.f.tick==n)
	print("Navigation and camera passed")
	quit()
