extends Node

const BEDS = ["port","flight","cic","shaft","seafoam","kite"]
var beds = {}
var radio = AudioStreamPlayer.new()
const CLIPS = {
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
const GROUPS = ["Master","Environment","Machinery","Aircraft","Interface","Alerts","Combat"]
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
		var group = "Machinery" if cue in ["shaft","cic"] else "Aircraft" if cue=="kite" else "Environment"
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

func toggle():
	muted = not muted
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
	burst_wait = maxf(0.,burst_wait-dt)

func launch(site):
	if muted or burst_wait>0.: return
	var cue = "battery" if site==2 else "short" if site==1 else "boost"
	if not streams.has(cue): return
	var fire = point_defense if cue=="short" else launcher
	if fire.stream!=streams[cue]: fire.stream = streams[cue]
	var n = counts.get(cue,0)
	fire.pitch_scale = (.86 if site==2 else 1.)*[1.,.96,1.035,.985][n%4]
	fire.play()
	counts[cue] = n+1
	burst_wait = .24

func _exit_tree():
	for player in [controls,emergency,wash,blades,launcher,radio,point_defense]+beds.values():
		player.stop()
		player.stream = null
	streams.clear()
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
	fade("kite",dt,outside-17. if drone else -70.)

func fade(cue,dt,level,pitch=1.):
	if not beds.has(cue): return
	var player = beds[cue]
	player.volume_db = move_toward(player.volume_db,maxf(-70.,level),dt*(75. if level<player.volume_db else 55.))
	player.pitch_scale = move_toward(player.pitch_scale,pitch,dt*.45)
	if player.volume_db<=-70.:
		if player.playing: player.stop()
	elif not player.playing:
		player.play()
