extends Node

const CLIPS = {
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

func _ready():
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
			clip.loop = cue=="rotor"
			streams[cue] = clip
		else: push_warning("Missing effect "+path)

func toggle():
	muted = not muted
	controls.stop()
	emergency.stop()
	wash.stop()
	blades.stop()
	launcher.stop()
	var config = ConfigFile.new()
	config.set_value("sound","mute",muted)
	if config.save(settings)!=OK: push_warning("Could not save audio preference")
	play("toggle")

func play(cue):
	if muted or not streams.has(cue): return
	var player = emergency if cue=="distress" else controls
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
	var cue = "short" if site==1 else "boost"
	if not streams.has(cue): return
	var fire = controls if cue=="short" else launcher
	if fire.stream!=streams[cue]: fire.stream = streams[cue]
	var n = counts.get(cue,0)
	fire.pitch_scale = (.86 if site==2 else 1.)*[1.,.96,1.035,.985][n%4]
	fire.play()
	counts[cue] = n+1
	burst_wait = .24

func _exit_tree():
	for player in [controls,emergency,wash,blades,launcher]:
		player.stop()
		player.stream = null
	streams.clear()
