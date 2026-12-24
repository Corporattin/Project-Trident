extends Node

const BEDS = ["rainsteel","turbine","port","flight","cic","shaft","seafoam","kite"]
var beds = {}
var radio = AudioStreamPlayer.new()
const MUSIC = ["sundown","nightwatch","late_light"]
const CLIPS = {
	"late_light":"late_light",
	"rainsteel":"rainsteel", "turbine":"turbine", "spray":"spray",
	"spinup":"spinup", "spindown":"spindown", "dock":"dock",
	"airburst":"airburst", "hullhit":"hullhit", "sundown":"sundown", "nightwatch":"nightwatch",
	"port":"port", "flight":"flight", "cic":"cic", "shaft":"shaft",
	"seafoam":"seafoam", "kite":"kite", "battery":"battery", "radio":"radio",
	"detent":"detent", "relay":"relay", "selector":"selector",
	"wash":"alkaibeach_01", "rotor":"rotor", "boost":"rlaunch", "short":"flaunch",
	"key":"click_001", "toggle":"switch_002", "accept":"confirmation_001",
	"reject":"error_002", "select":"select_003", "distress":"error_003"
}
var settings = "user://console_audio.cfg" if not OS.get_cmdline_args().has("--script") else "user://verify_audio.cfg"
var muted = false
var streams = {}
var controls = AudioStreamPlayer.new()
var wash = AudioStreamPlayer.new()
var wash_wait = 1.0
var blades = AudioStreamPlayer.new()
var launcher = AudioStreamPlayer.new()
var burst_wait = 0.
var emergency = AudioStreamPlayer.new()
var counts = {}
const GROUPS = ["Master","Environment","Machinery","Aircraft","Interface","Alerts","Combat","Music"]
var levels = {}
var routes = {}
var point_defense = AudioStreamPlayer.new()

func set_level(group,value):
	levels[group] = clampi(value,0,100)
	var index = AudioServer.get_bus_index(routes[group])
	AudioServer.set_bus_mute(index,levels[group]==0)
	AudioServer.set_bus_volume_db(index,linear_to_db(maxf(.001,levels[group]/100.)))

func save_mix():
	var config = ConfigFile.new()
	config.set_value("sound","mute",muted)
	for group in GROUPS: config.set_value("levels",group,levels[group])
	if config.save(settings)!=OK: push_warning("Could not save audio preference")

func build_mix(config):
	# Scene-owned buses keep the engine master and other scenes untouched.
	for group in GROUPS:
		var index = AudioServer.bus_count
		AudioServer.add_bus()
		routes[group] = "Trident_%s_%s"%[get_instance_id(),group]
		AudioServer.set_bus_name(index,routes[group])
		if group!="Master": AudioServer.set_bus_send(index,routes.Master)
		var saved = config.get_value("levels",group,100)
		set_level(group,saved if saved is int else 100)
	add_child(point_defense)
	point_defense.volume_db = -15.
	point_defense.bus = routes.Combat
	launcher.bus = routes.Combat
	controls.bus = routes.Interface
	emergency.bus = routes.Alerts
	radio.bus = routes.Alerts
	wash.bus = routes.Environment
	blades.bus = routes.Aircraft
	for cue in beds:
		var group = "Machinery" if cue in ["shaft","cic","turbine"] else "Aircraft" if cue=="kite" else "Environment"
		beds[cue].bus = routes[group]


func _ready():
	add_child(radio)
	radio.volume_db = -21.
	add_child(blades)
	add_child(launcher)
	launcher.max_polyphony = 3
	launcher.volume_db = -16.
	blades.volume_db = -60.
	add_child(wash)
	add_child(controls)
	add_child(emergency)
	controls.volume_db = -15.
	emergency.volume_db = -8.
	var config = ConfigFile.new()
	if config.load(settings)==OK:
		muted = config.get_value("sound","mute",false)
	for cue in CLIPS:
		var path = "res://living/sfx/"+CLIPS[cue]+".ogg"
		var clip = AudioStreamOggVorbis.load_from_file(path) if FileAccess.file_exists(path) else null
		if clip:
			clip.loop = cue=="rotor" or cue in BEDS
			if cue in BEDS:
				var layer = AudioStreamPlayer.new()
				layer.stream = clip
				layer.volume_db = -70.
				add_child(layer)
				beds[cue] = layer
			streams[cue] = clip
		else: push_warning("Missing effect "+path)

	build_mix(config)
	setup_sources()

func toggle():
	muted = not muted
	score_cue = ""
	for source in sources.values(): source.stop()
	radio.stop()
	for layer in beds.values():
		layer.stop()
		layer.volume_db = -70.
	controls.stop()
	emergency.stop()
	wash.stop()
	blades.stop()
	launcher.stop()
	point_defense.stop()
	save_mix()
	play("toggle")

func play(cue):
	if muted or not streams.has(cue): return
	var player = emergency if cue=="distress" else controls
	if cue=="distress" and streams.has("radio"):
		radio.stream = streams.radio
		radio.play()
	player.pitch_scale = 1.
	player.stream = streams[cue]
	player.play()
	counts[cue] = counts.get(cue,0)+1

# One surface impact at a time, paced in real seconds even at 60x.
func water(dt,impact,speed,exterior,paused):
	if muted or not streams.has("wash"): return
	var load_factor = smoothstep(4.,24.,speed)
	var gain = lerpf(-18.,-6.,load_factor) if exterior and not paused else -32.
	if emergency.playing: gain -= 10.
	wash.volume_db = move_toward(wash.volume_db,gain,dt*36.)
	if paused or not exterior or speed<5.: return
	wash_wait = maxf(0.,wash_wait-dt)
	if wash_wait>0. or impact<.12 or wash.playing: return
	wash.stream = streams.wash
	wash.volume_db = gain
	wash.play()
	if speed>12. and impact>.28: event("spray",-18.)
	counts.wash = counts.get("wash",0)+1
	wash_wait = lerpf(13.,6.,load_factor)+absf(impact)*2.

func helicopter(dt,lift,range_m,interior,paused):
	if muted or not streams.has("rotor"): return
	if lift<=0.:
		blades.stop()
		blades.volume_db = -60.
		return
	if not blades.playing:
		blades.stream = streams.rotor
		blades.play()
		counts.rotor = counts.get("rotor",0)+1
	var distance_loss = linear_to_db(1./(1.+pow(range_m/170.,1.6)))
	var gain = -7.+distance_loss+linear_to_db(maxf(.001,lift))-(13. if interior else 0.)
	if paused or emergency.playing: gain -= 12.
	blades.volume_db = move_toward(blades.volume_db,maxf(-70.,gain),dt*48.)
	blades.pitch_scale = .68+.32*lift

func _process(dt):
	impact_wait = maxf(0.,impact_wait-dt)
	burst_wait = maxf(0.,burst_wait-dt)

func launch(site,local=Vector3.ZERO):
	if muted or burst_wait>0.: return
	var cue = "battery" if site==2 else "short" if site==1 else "boost"
	if not streams.has(cue): return
	var fire = point_defense if cue=="short" else launcher
	pans["short" if site==1 else "boost"].pan = direction(local)
	fire.volume_db = (-15. if site==1 else -16.)-minf(18.,local.length()*.018)
	if fire.stream!=streams[cue]: fire.stream = streams[cue]
	var n = counts.get(cue,0)
	fire.pitch_scale = (.86 if site==2 else 1.)*[1.,.96,1.035,.985][n%4]
	fire.play()
	counts[cue] = n+1
	burst_wait = .24

func _exit_tree():
	for player in [controls,emergency,wash,blades,launcher,radio,point_defense]+beds.values()+sources.values():
		player.stop()
		player.stream = null
	streams.clear()
	for route in spatial_routes:
		var channel = AudioServer.get_bus_index(route)
		if channel>0: AudioServer.remove_bus(channel)
	for i in range(GROUPS.size()-1,-1,-1):
		var index = AudioServer.get_bus_index(routes.get(GROUPS[i],""))
		if index>0: AudioServer.remove_bus(index)


# Interpolate in wall time. Accelerated watches must not accelerate audio.
func soundscape(dt,knots,shelter,rain,chart,aloft,drone,paused,preview=false):
	if muted: return
	var power = smoothstep(0.,26.,knots)
	var trim = (-12. if paused else -5. if preview else 0.)
	if emergency.playing: trim -= 12.
	var outside = trim - (15. if chart else 0.)
	var hull = outside - (27. if aloft else 0.)
	fade("cic",dt,trim+(-13. if chart else -65. if aloft else -29.))
	fade("port",dt,hull-26.+12.*shelter-6.*power)
	fade("seafoam",dt,hull-25.+7.*power+4.*rain-9.*shelter)
	fade("flight",dt,outside-31.+(13. if aloft else 6.*power-7.*shelter)+7.*rain)
	fade("shaft",dt,hull-22.+linear_to_db(maxf(.001,power)),.77+.37*power)
	fade("rainsteel",dt,hull-14.+linear_to_db(maxf(.001,rain)))
	fade("turbine",dt,hull-22.+linear_to_db(maxf(.001,power)),.82+.28*power)
	fade("kite",dt,outside-17. if drone else outside-20.+kite_loss)

func fade(cue,dt,level,pitch=1.):
	if not beds.has(cue): return
	var player = beds[cue]
	player.volume_db = move_toward(player.volume_db,maxf(-70.,level),dt*(75. if level<player.volume_db else 55.))
	player.pitch_scale = move_toward(player.pitch_scale,pitch,dt*.45)
	if player.volume_db<=-70.:
		if player.playing: player.stop()
	elif not player.playing:
		player.play()


# Each panner returns to its parent mix group. The 3D ocean lives in a
# separate viewport, so use its camera transform explicitly.
var sources = {}
var pans = {}
var spatial_routes = []
var kite_loss = -70.
var deck_loss = 0.
var impact_wait = 0.
var score_cue = ""

func setup_sources():
	for cue in ["spinup","spindown","dock","spray","airburst","hullhit"]+MUSIC:
		var player = AudioStreamPlayer.new()
		add_child(player)
		sources[cue] = player
		player.bus = routes.Aircraft
		if cue=="spray": player.bus = routes.Environment
		if cue in ["airburst","hullhit"]: player.bus = routes.Combat
		if cue in MUSIC: player.bus = routes.Music
		if streams.has(cue): player.stream = streams[cue]
	spatial("short",point_defense)
	spatial("boost",launcher)
	spatial("rotor",blades)
	if beds.has("kite"): spatial("kite",beds.kite)
	for cue in ["airburst","hullhit","dock","spray","spinup","spindown"]:
		spatial(cue,sources[cue])

func spatial(cue,player):
	var index = AudioServer.bus_count
	AudioServer.add_bus()
	var route = routes.Master+"_"+cue
	AudioServer.set_bus_name(index,route)
	AudioServer.set_bus_send(index,player.bus)
	spatial_routes.append(route)
	pans[cue] = AudioEffectPanner.new()
	AudioServer.add_bus_effect(index,pans[cue])
	player.bus = route

func direction(local):
	return .84*local.x/maxf(1.,local.length())

func perspective(dt,camera,heli,drones,deck,bow,chart):
	var nearest = Vector3(0,0,100000)
	for craft in drones:
		if craft.visible:
			var pos = camera.to_local(craft.global_position)
			if pos.length_squared()<nearest.length_squared(): nearest = pos
	kite_loss = linear_to_db(1./(1.+pow(nearest.length()/85.,1.6)))
	deck_loss = -minf(42.,maxf(0.,camera.global_position.distance_to(deck)-150.)*.035)
	if chart: deck_loss -= 10.
	var positions = {"rotor":camera.to_local(heli.global_position),"kite":nearest,
		"dock":camera.to_local(deck),"spray":camera.to_local(bow)}
	positions.spinup = positions.dock
	positions.spindown = positions.dock
	for cue in positions:
		if not pans.has(cue): continue
		pans[cue].pan = move_toward(pans[cue].pan,0. if chart else direction(positions[cue]),dt*3.)

func event(cue,gain):
	if muted or not streams.has(cue): return
	if cue=="spinup": sources.spindown.stop()
	if cue=="spindown": sources.spinup.stop()
	var player = sources[cue]
	player.volume_db = gain+(deck_loss if cue in ["spinup","spindown","dock","spray"] else 0.)
	player.play()
	counts[cue] = counts.get(cue,0)+1

func impact(hit,local):
	if muted or (not hit and impact_wait>0.): return
	var cue = "hullhit" if hit else "airburst"
	pans[cue].pan = direction(local)
	event(cue,(-9. if hit else -14.)-minf(22.,local.length()*.024))
	impact_wait = .27

# Play once per scene change and leave space for environmental audio.
func score(dt,cue,paused):
	if muted: return
	if cue!=score_cue:
		score_cue = cue
		if cue!="" and streams.has(cue) and not sources[cue].playing:
			sources[cue].volume_db = -55.
			sources[cue].play()
	for name_id in MUSIC:
		var track = sources[name_id]
		if not track.playing: continue
		var target = -15. if name_id=="sundown" else -19.
		if emergency.playing or paused: target -= 12.
		if name_id!=cue: target = -70.
		track.volume_db = move_toward(track.volume_db,target,dt*30.)
		if name_id!=cue and track.volume_db<=-69.: track.stop()
