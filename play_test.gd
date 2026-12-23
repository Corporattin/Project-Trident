extends SceneTree
func _initialize():
	call_deferred("run")
func press(k):
	for down in [true,false]:
		var e = InputEventKey.new()
		e.keycode = k
		e.pressed = down
		root.push_input(e,true)
func click(x,y,b):
	for down in [true,false]:
		var e = InputEventMouseButton.new()
		e.position = Vector2(x,y)
		e.button_index = b
		e.pressed = down
		root.push_input(e,true)
func snap(n):
	await RenderingServer.frame_post_draw
	var image = root.get_texture().get_image()
	image.resize(800,500)
	image.save_png(ProjectSettings.globalize_path("res://").path_join("../"+n+".png"))
func run():
	var p = load("res://Patrol.tscn").instantiate()
	root.add_child(p)
	await process_frame
	click(200,365,1)
	press(KEY_UP)
	click(477,270,2)
	press(KEY_B)
	assert(p.chart and p.task==-1 and p.route.size()==1)
	while p.route:
		await process_frame
		if p.ship.distance_to(p.contacts[0])>75:
			assert(not p.known[0])
	assert(p.known[0] and p.phase==0 and not p.airborne)
	print("Civilian cleared")
	click(680,390,2)
	press(KEY_V)
	assert(not p.chart)
	while p.route:
		await process_frame
	assert(p.phase==1 and p.sel==1 and p.ship==p.air)
	await snap("approach")
	press(KEY_V)
	await snap("identify")
	click(980,640,1)
	assert(p.phase==3)
	click(980,640,1)
	assert(p.task==4)
	while p.task==4:
		await process_frame
	assert(p.phase==5 and not p.airborne)
	print("Ship only patrol passed")
	quit()
