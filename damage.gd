extends RefCounted
# Fictional four-section exercise model. Normalized units, 20 simulation ticks/s.
const ZONES = ["Fore", "Bridge", "Plant", "Aft"]
const PARTS = ["Launcher","Feed","Radar","Director","Bus","Turbine","Pumps","Auxiliary"]
const CIVIL = ["Cargo","Hatches","Navigation","Comms","Bus","Diesel","Pumps","Steering"]
const MODES = ["Auto","Fire","Flood","Repair"]
const TYPES = ["Blast / frag","Delayed HE"]
# Global strength loss, local plating, fire, leak, exposed and internal systems.
const LOADS = [[28.,48.,58.,15.,80.,39.],[39.,72.,36.,52.,43.,82.]]

static func fresh():
	return {"skin":[100.,100.,100.,100.],"fire":[0.,0.,0.,0.],"water":[0.,0.,0.,0.],
		"leak":[0.,0.,0.,0.],"parts":[100.,100.,100.,100.,100.,100.,100.,100.],
		"strength":100.,"hits":0,"sink":0,"side":0.,"last":-1,"zone":-1,"mode":0,"work":"Ready"}

static func strike(d,bearing,kind):
	var z = clampi(int((1.-cos(bearing))*2.),0,3)
	var loadout = LOADS[kind]
	d.hits += 1
	d.last = kind
	d.zone = z
	d.side = clampf(d.side+sin(bearing),-1.,1.)
	d.strength = maxf(0.,d.strength-loadout[0]-(100.-d.skin[z])*.11)
	d.skin[z] = maxf(0.,d.skin[z]-loadout[1])
	d.fire[z] = minf(100.,d.fire[z]+loadout[2])
	d.leak[z] = minf(100.,d.leak[z]+loadout[3])
	for j in 2:
		d.parts[z*2+j] = maxf(0.,d.parts[z*2+j]-loadout[4+j])
	if kind==0:
		var adjacent = z+1 if z<3 else z-1
		d.parts[adjacent*2] = maxf(0.,d.parts[adjacent*2]-16.)
	check_loss(d)

static func flood(d):
	return (d.water[0]+d.water[1]+d.water[2]+d.water[3])*.25

static func check_loss(d):
	if d.strength<=0. or flood(d)>=42.:
		d.sink = maxi(d.sink,1)

static func output(d,i):
	if d.sink or d.parts[i]<25. or d.water[i/2]>=75.: return 0.
	return minf(1.,d.parts[i]/80.)

static func drive(d):
	if d.sink: return 0.
	return (.15+.85*output(d,5)*(.45+.55*output(d,4)))*(1.-flood(d)*.012)

static func radar(d):
	return output(d,2)*output(d,4)

static func launcher(d):
	return minf(output(d,0),minf(output(d,1),output(d,3)))

static func advance(d):
	if d.sink:
		d.sink = mini(80,d.sink+1)
		d.work = "Abandon ship"
		return
	if not d.hits: return
	var best = 0.
	var job = 0
	var slot = 0
	for z in 4:
		var heat = d.fire[z]*.01
		d.water[z] = clampf(d.water[z]+d.leak[z]*.009-.048*output(d,6)*output(d,4),0.,100.)
		d.strength = maxf(0.,d.strength-.012*heat-.004*d.water[z]*.01)
		if heat>0.:
			d.fire[z] = minf(100.,d.fire[z]+.055)
			for j in 2:
				var part = z*2+j
				d.parts[part] = maxf(0.,d.parts[part]-.09*heat)
			if heat>.8:
				for adjacent in [z-1,z+1]:
					if adjacent>=0 and adjacent<4: d.fire[adjacent] = minf(100.,d.fire[adjacent]+.11)
		if d.water[z]>85.:
			for adjacent in [z-1,z+1]:
				if adjacent>=0 and adjacent<4: d.water[adjacent] = minf(100.,d.water[adjacent]+.16)
		var scores = [d.fire[z],d.leak[z]+d.water[z]*.7]
		for j in 2:
			var score = scores[j]+(200. if d.mode==j+1 and scores[j]>0. else 0.)
			if score>best:
				best = score
				job = j+1
				slot = z
	for i in 8:
		if d.parts[i]>=70. or d.parts[i]<=0. or d.fire[i/2]>10. or d.water[i/2]>40.: continue
		var score = (70.-d.parts[i])*.4+(200. if d.mode==3 else 0.)
		if score>best:
			best = score
			job = 3
			slot = i
	d.work = "Ready" if not job else MODES[job]+" / "+ZONES[slot/2 if job==3 else slot]
	match job:
		1: d.fire[slot] = maxf(0.,d.fire[slot]-.48)
		2:
			d.leak[slot] = maxf(0.,d.leak[slot]-.42)
			d.water[slot] = maxf(0.,d.water[slot]-.18)
		3: d.parts[slot] = minf(70.,d.parts[slot]+.25)
	check_loss(d)
