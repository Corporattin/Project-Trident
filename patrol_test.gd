extends SceneTree
func _initialize():
	call_deferred("run")
func run():
	var p = load("res://Patrol.tscn").instantiate()
	root.add_child(p)
	if "--preview" in OS.get_cmdline_user_args():
		for j in 6:
			await RenderingServer.frame_post_draw
		var img = root.get_texture().get_image()
		img.resize(800,500)
		img.save_png(ProjectSettings.globalize_path("res://").path_join("../patrol.png"))
	p.order(KEY_B)
	assert(p.phase==0 and p.task==-1 and p.model!=null)
	p.order(KEY_L)
	p.advance(10)
	assert(p.known[0] and p.phase==0)
	for k in [KEY_2,KEY_L,KEY_H,KEY_I,KEY_B,KEY_R]:
		p.order(k)
		for i in 200:
			p.advance(.1)
	assert(p.phase==5 and p.ship==p.air)
	print("Patrol passed")
	quit()



