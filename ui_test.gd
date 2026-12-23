extends SceneTree
func _initialize():
	call_deferred("run")
func key(p,k):
	var e = InputEventKey.new()
	e.keycode = k
	e.pressed = true
	p._input(e)
func snap(title):
	for i in 4:
		await RenderingServer.frame_post_draw
	var img = root.get_texture().get_image()
	img.resize(800,500)
	img.save_png(ProjectSettings.globalize_path("res://").path_join("../"+title+".png"))
func run():
	var p = load("res://Patrol.tscn").instantiate()
	root.add_child(p)
	await snap("tridentmenu")
	key(p,KEY_ENTER)
	assert(p.chart and not p.menu)
	await snap("tridentchart")
	key(p,KEY_L)
	key(p,KEY_ESCAPE)
	var old = p.air
	p._process(.6)
	assert(p.air != old and p.menu)
	key(p,KEY_SPACE)
	old = p.air
	var t = p.clock
	p._process(.5)
	assert(p.air == old and p.clock==t)
	key(p,KEY_SPACE)
	key(p,KEY_V)
	await snap("tridentdeck")
	key(p,KEY_C)
	await snap("tridentflight")
	print("Menu and pause passed")
	quit()

