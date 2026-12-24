extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 4: await process_frame
	key(KEY_F2)
	for i in 4: await process_frame
	var game = current_scene
	key(KEY_H)
	mouse(804,104)
	assert(game.fitting and game.live.base_ammo==[7,7])
	mouse(550,302)
	mouse(726,477)
	assert(game.live.modules==[2,3] and game.live.ammo==[5,6])
	await snap("packages")
	mouse(716,601)
	key(KEY_B)
	mouse(477,375,2)
	assert(game.live.dest==[Vector2(477,375),Vector2(567,460)])
	key(KEY_SPACE)
	key(KEY_TAB)
	for i in 13: await process_frame
	assert(game.live.tick>0 and game.live.heading[0]>0)
	key(KEY_L)
	assert(not game.fitting)
	await snap("linked")
	for i in 280:
		if game.live.result: break
		await process_frame
	assert(game.live.result!="")
	assert(game.audio.counts.get("boost",0)+game.audio.counts.get("short",0)>0)
	print("Launch effects ",game.audio.counts)
	var cues = game.audio.counts.duplicate()
	var old = game.live
	assert(old.history.size()==old.tick+1)
	assert(old.aux!=[4,3])
	assert(old.history[0].pos==[Vector2(430,360),Vector2(520,445)])
	assert(old.history[-1].hp==old.hp)
	print("Kits ",old.result,"  missiles ",old.ammo,"  stopped ",old.kills,"  auxiliary ",old.aux_kills,"  hp ",old.hp)
	await snap("battle")
	mouse(790,110)
	await process_frame
	assert(game.review>=0)
	mouse(429,680)
	var seek = game.review
	key(KEY_RIGHT)
	assert(game.review==seek+20 and game.speed==0)
	var locked = game.f.dest.duplicate()
	mouse(380,195,2)
	key(KEY_F)
	assert(game.f.dest==locked and game.f.enabled==[true,true])
	await snap("replay")
	key(KEY_V)
	for i in 4: await process_frame
	await snap("fleet3d")
	mouse(883,678)
	await snap("damage")
	assert(game.audio.counts==cues)
	key(KEY_J)
	assert(game.live==old and game.review==-1)
	key(KEY_R)
	assert(game.live.modules==[2,3] and game.live.ammo==[5,6] and game.live.history.is_empty())
	key(KEY_H)
	assert(game.live.modules==[0,0] and game.live.ammo==[9,8])
	key(KEY_F)
	key(KEY_2)
	key(KEY_F)
	key(KEY_TAB)
	for i in 300:
		if game.live.result: break
		await process_frame
	assert(game.live.result=="Ship lost")
	assert(game.audio.counts.get("hullhit",0)>0)
	key(KEY_L)
	assert(game.fitting and not game.live.result)
	key(KEY_1)
	key(KEY_ENTER)
	assert(not game.fitting and game.live.ammo==[12,8])
	print("Equipment and replay passed")
	quit()
