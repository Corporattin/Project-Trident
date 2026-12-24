extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 5: await process_frame
	p = current_scene
	p.menu_seed = 62123
	p.slot = ProjectSettings.globalize_path("res://.verify-slot-aviation")
	var required_cues = ["key","toggle","accept","reject","select","distress","wash","rotor","boost","short"]
	for required in required_cues:
		assert(p.audio.streams.has(required),required)
	assert(p.audio.streams.size()==p.audio.CLIPS.size())
	for cue in p.audio.streams:
		var clip = p.audio.streams[cue]
		print(cue," seconds ",clip.get_length())
		assert(clip.get_length()>0.)
		if cue in required_cues:
			assert(clip.loop==(cue=="rotor"))
	if p.audio.muted: key(KEY_F8)
	assert(p.audio.beds.size()==8)
	assert(p.audio.sources.sundown.playing)
	assert(p.audio.direction(Vector3.LEFT)<0 and p.audio.direction(Vector3.RIGHT)>0)
	p.audio.impact(false,Vector3(-100,0,0))
	var nearby = p.audio.sources.airburst.volume_db
	assert(p.audio.pans.airburst.pan<0)
	p.audio.impact_wait = 0.
	p.audio.impact(false,Vector3(800,0,0))
	assert(p.audio.pans.airburst.pan>0 and p.audio.sources.airburst.volume_db<nearby)
	mouse(161,648)
	await RenderingServer.frame_post_draw
	assert(p.mix_open)
	mouse(1080,690)
	for i in 3: await process_frame
	assert(p.audio.sources.late_light.playing and p.audio.sources.late_light.bus==p.audio.routes.Music)
	mouse(894,319)
	await snap("audio-mix")
	var bus = AudioServer.get_bus_index(p.audio.routes.Machinery)
	assert(p.audio.levels.Machinery==40 and is_equal_approx(AudioServer.get_bus_volume_db(bus),linear_to_db(.4)))
	assert(p.audio.levels.Environment==100 and AudioServer.get_bus_send(AudioServer.get_bus_index(p.audio.point_defense.bus))==p.audio.routes.Combat)
	var prefs = ConfigFile.new()
	assert(prefs.load(p.audio.settings)==OK and prefs.get_value("levels","Machinery")==40)
	var before = AudioServer.bus_count
	var other = preload("res://living/console_audio.gd").new()
	root.add_child(other)
	assert(other.levels.Machinery==40 and other.routes.Master!=p.audio.routes.Master)
	other.free()
	assert(AudioServer.bus_count==before)
	for i in 4: mouse(784,319)
	assert(AudioServer.is_bus_mute(bus))
	mouse(894,559)
	assert(p.audio.levels.Music==40)
	mouse(1090,626)
	assert(not AudioServer.is_bus_mute(bus) and p.audio.levels.Machinery==100)
	mouse(1100,319)
	assert(p.audio.levels.Machinery==100)
	key(KEY_ESCAPE)
	assert(not p.mix_open and p.page=="home")
	p.audio.soundscape(2.,0.,1.,0.,false,false,false,false)
	assert(p.audio.beds.port.playing and not p.audio.beds.shaft.playing)
	var calm = p.audio.beds.flight.volume_db
	p.audio.soundscape(2.,24.,0.,1.,false,false,false,false)
	assert(p.audio.beds.shaft.playing and p.audio.beds.flight.volume_db>calm)
	assert(p.audio.beds.rainsteel.playing and p.audio.beds.turbine.playing)
	var deck = p.audio.beds.shaft.volume_db
	p.audio.soundscape(2.,24.,0.,1.,true,false,false,false)
	assert(p.audio.beds.shaft.volume_db<deck and p.audio.beds.cic.volume_db>-20.)
	p.audio.water(3.,.8,22.,true,false)
	assert(p.audio.wash.playing and p.audio.sources.spray.playing)
	var hits = p.audio.counts.wash
	p.audio.water(1.,.9,22.,true,false)
	assert(hits==p.audio.counts.wash)
	var tap = AudioEffectCapture.new()
	AudioServer.add_bus_effect(0,tap)
	key(KEY_F8)
	for layer in p.audio.beds.values(): assert(not layer.playing)
	assert(p.audio.muted and not p.audio.wash.playing)
	var check = ConfigFile.new()
	assert(check.load(p.audio.settings)==OK and check.get_value("sound","mute"))
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	assert(not p.audio.controls.playing)
	key(KEY_F8)
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	key(KEY_L)
	key(KEY_C)
	mouse(732,735)
	assert(s.sortie==0 and p.ocean.follow and s.rate==0 and not s.paused)
	for i in 108: await process_frame
	assert(p.audio.sources.nightwatch.playing and p.audio.sources.nightwatch.bus==p.audio.routes.Music)
	assert(p.audio.counts.spinup==1 and not p.audio.sources.sundown.playing)
	assert(p.audio.blades.playing and p.audio.counts.rotor==1)
	var peak = 0.
	for pair in tap.get_buffer(tap.get_frames_available()):
		peak = maxf(peak,maxf(absf(pair.x),absf(pair.y)))
	print("Mixer peak ",peak)
	AudioServer.remove_bus_effect(0,AudioServer.get_bus_effect_count(0)-1)
	assert(peak>0.00001 and peak<1.)
	var old = p.ocean.heli.global_position
	var largest = 0.
	var least = 10.
	for i in 130:
		await process_frame
		var next = p.ocean.heli.global_position
		largest = maxf(largest,old.distance_to(next))
		least = minf(least,old.distance_to(next))
		old = next
	print("Flight step range ",least," to ",largest)
	assert(least>1. and largest<3.)
	key(KEY_SPACE)
	await snap("airborne")
	old = p.ocean.heli.global_position
	var time = s.elapsed
	key(KEY_F8)
	await RenderingServer.frame_post_draw
	assert(not p.audio.blades.playing and not p.audio.sources.nightwatch.playing and s.sortie==0)
	key(KEY_F8)
	await RenderingServer.frame_post_draw
	assert(s.elapsed==time and p.audio.blades.playing and p.audio.counts.rotor==2)
	for i in 6: await process_frame
	assert(old.is_equal_approx(p.ocean.heli.global_position))
	key(KEY_R)
	s.contacts[15].call_at = s.elapsed+2
	for i in 18:
		fast()
		await process_frame
	assert(p.audio.counts.get("distress",0)==1 and s.sortie==-1)
	key(KEY_F5)
	key(KEY_F9)
	await process_frame
	assert(p.audio.counts.distress==1 and p.audio.counts.spindown==1)
	DirAccess.remove_absolute(p.slot)
	key(KEY_ESCAPE)
	await RenderingServer.frame_post_draw
	mouse(213,464)
	await RenderingServer.frame_post_draw
	mouse(355,483)
	await RenderingServer.frame_post_draw
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	assert(not s.has_helo and not p.ocean.heli.visible and p.deck_kite.visible)
	key(KEY_L)
	key(KEY_C)
	await snap("drone-only")
	assert(not p.audio.blades.playing)
	assert(p.kite_cam and not p.deck_kite.visible and s.scout.target==0 and s.sortie==-1)
	key(KEY_R)
	assert(s.scout.target==-2)
	for i in 40:
		if s.scout.target==-1: break
		fast()
		await process_frame
	assert(s.scout.target==-1 and not s.scout.lost and p.audio.counts.dock==1)
	print("Flight and audio passed")
	quit()
