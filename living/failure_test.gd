extends "res://living/playthrough.gd"

func wait_view():
	for j in 3:
		await RenderingServer.frame_post_draw

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	await wait_view()
	assert(current_scene.scene_file_path=="res://living/Blue.tscn")
	key(KEY_F1)
	await wait_view()
	assert(current_scene.scene_file_path=="res://Patrol.tscn")
	key(KEY_F3)
	await wait_view()
	key(KEY_F2)
	await wait_view()
	assert(current_scene.scene_file_path=="res://Watch.tscn")
	key(KEY_F3)
	await wait_view()
	p = current_scene
	p.menu_seed = 62123
	key(KEY_ENTER)
	await wait_view()
	key(KEY_ENTER)
	await wait_view()
	assert(p.started and s.rate==1)
	mouse(1110,739)
	assert(s.assist=="Pause")
	key(KEY_F)
	key(KEY_U)
	assert(s.station==1)
	while not s.paused:
		fast()
		await process_frame
	assert(s.contacts[0].known and s.elapsed>0)
	key(KEY_J)
	await wait_view()
	await snap("log")
	key(KEY_ESCAPE)
	await wait_view()
	key(KEY_F1)
	await wait_view()
	await snap("orders")
	key(KEY_ESCAPE)
	await wait_view()
	for i in 2:
		key(KEY_1+i)
		key(KEY_F)
		while not s.contacts[i].known:
			fast()
			await process_frame
		key(KEY_H)
		key(KEY_B)
		while s.contacts[i].stage!="Evidence":
			if s.board<0 and s.own.distance_to(s.contacts[i].fix)<1.5:
				key(KEY_B)
			fast()
			await process_frame
		await wait_view()
		var permit = s.contacts[i].report.begins_with("Permit")
		mouse(964 if permit else 1140,517)
		await wait_view()
		assert(s.errors==i+1)
	assert(s.result=="Relieved of command")
	await snap("failed")
	print("Failure and scenario transitions passed")
	quit()

