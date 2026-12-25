extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 4: await process_frame
	mouse(244,608)
	for i in 4: await process_frame
	var game = current_scene
	assert(game.coastal)
	await snap("harbor")
	key(KEY_G)
	assert(not game.live.shore_auto)
	mouse(1030,527)
	assert(game.live.shore_auto)
	key(KEY_SPACE)
	key(KEY_TAB)
	for i in 24: await process_frame
	key(KEY_M)
	for i in 3: await process_frame
	assert(game.cinema and game.follow_mercy)
	await snap("mercy")
	key(KEY_V)
	for i in 225:
		if game.live.result: break
		await process_frame
	assert(game.live.result=="Harbor secure")
	assert(game.audio.counts.get("boost",0)+game.audio.counts.get("short",0)>0)
	assert(game.audio.counts.get("airburst",0)>0)
	print("Launch effects ",game.audio.counts)
	await snap("secure")
	key(KEY_M)
	for i in 3: await process_frame
	await snap("pier")
	key(KEY_V)
	key(KEY_J)
	mouse(461,680)
	key(KEY_G)
	assert(game.review>0 and game.f.shore_auto)
	await snap("harbor-review")
	key(KEY_F8)
	assert(game.audio.muted)
	var quiet = game.audio.counts.duplicate()
	key(KEY_J)
	key(KEY_R)
	key(KEY_G)
	key(KEY_SPACE)
	key(KEY_TAB)
	for i in 245:
		if game.live.result: break
		await process_frame
	assert(game.live.result=="Relief ship lost")
	assert(game.live.shore_stock==7 and game.audio.counts==quiet)
	key(KEY_M)
	for i in 3: await process_frame
	assert(game.f.damage[2].sink==80 and game.audio.score_cue=="")
	await snap("mercy-fire")
	key(KEY_V)
	key(KEY_F8)
	assert(not game.audio.muted)
	key(KEY_H)
	key(KEY_2)
	mouse(560,280,2)
	assert(game.live.dest[1]==Vector2(560,280) and game.live.ammo==[7,7])
	key(KEY_SPACE)
	key(KEY_TAB)
	for i in 200:
		if game.live.result: break
		await process_frame
	assert(game.live.result=="Harbor secure" and game.live.damage[2].hits==0)
	await snap("harbor-limited")
	key(KEY_F3)
	for i in 4: await process_frame
	assert(current_scene!=game)
	print("Harbor play passed")
	quit()
