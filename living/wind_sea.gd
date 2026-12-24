extends RefCounted
# Long wave band. A small separable inverse FFT avoids compute-only renderer features.
const N = 16
const EXTENT = 320.
const STEP = .25
var modes = PackedVector4Array()
var reverse = PackedInt32Array()
var roots = PackedVector2Array()
var field = PackedVector2Array()
var line = PackedVector2Array()
var images = [null,null]
var maps = [null,null]
var tick = -100
var mix_t = 0.
var last_cost_us = 0

func _init():
	var random = RandomNumberGenerator.new()
	random.seed = 72113
	field.resize(N*N)
	line.resize(N)
	for j in N:
		var bits = 0
		for b in 4: bits = (bits<<1)|((j>>b)&1)
		reverse.append(bits)
		roots.append(Vector2.from_angle(TAU*j/N))
	for y in N:
		for x in N:
			var k = Vector2(x if x<N/2 else x-N,y if y<N/2 else y-N)*TAU/EXTENT
			var f = k.length()
			if f<.03 or f>.122: continue
			var amplitude = .084*exp(-pow((f-.06)/.043,2.))
			modes.append(Vector4(x+y*N,random.randf()*TAU,sqrt(9.81*f),amplitude))

func transform(start:int,stride:int):
	for j in N: line[j] = field[start+reverse[j]*stride]
	var half_size = 1
	while half_size<N:
		var span = half_size*2
		for base in range(0,N,span):
			for j in half_size:
				var a = line[base+j]
				var b = line[base+j+half_size]
				var root = roots[j*N/span]
				var product = Vector2(b.x*root.x-b.y*root.y,b.x*root.y+b.y*root.x)
				line[base+j] = a+product
				line[base+j+half_size] = a-product
		half_size = span
	for j in N: field[start+j*stride] = line[j]

func solve(t:float,storm:float):
	var wind = Vector2.from_angle(-.62+.28*sin(t*.034)+storm*.85)
	field.fill(Vector2.ZERO)
	for mode in modes:
		var i = int(mode.x)
		var x = i%N
		var y = floori(i/float(N))
		var dir = Vector2(x if x<N/2 else x-N,y if y<N/2 else y-N).normalized()
		var alignment = maxf(0.,wind.dot(dir))
		# Real projection supplies the conjugate half. Amplitudes are in metres.
		field[i] = Vector2.from_angle(mode.y-mode.z*t)*mode.w*alignment*alignment
	for j in N: transform(j*N,1)
	for j in N: transform(j,N)
	var frame = Image.create(N,N,false,Image.FORMAT_RGBAF)
	for y in N:
		for x in N:
			var i = x+y*N
			var dx = field[y*N+(x+1)%N].x-field[y*N+(x+N-1)%N].x
			var dz = field[x+((y+1)%N)*N].x-field[x+((y+N-1)%N)*N].x
			frame.set_pixel(x,y,Color(field[i].x,dx*N/(2.*EXTENT),dz*N/(2.*EXTENT),1.))
	return frame

func update(t:float,storm:float,material:ShaderMaterial):
	var next = floori(t/STEP)
	if tick!=next:
		var start = Time.get_ticks_usec()
		for j in range(1 if next==tick+1 else 0,2):
			var slot = (next+j)%2
			images[slot] = solve((next+j)*STEP,storm)
			if maps[slot]==null: maps[slot] = ImageTexture.create_from_image(images[slot])
			else: maps[slot].update(images[slot])
		tick = next
		material.set_shader_parameter("wind_a",maps[tick%2])
		material.set_shader_parameter("wind_b",maps[(tick+1)%2])
		last_cost_us = Time.get_ticks_usec()-start
	mix_t = t/STEP-tick
	material.set_shader_parameter("wind_mix",mix_t)

func read_height(image:Image,cell:Vector2i,f:Vector2):
	var x = (cell.x+1)%N
	var y = (cell.y+1)%N
	return lerpf(lerpf(image.get_pixelv(cell).r,image.get_pixel(x,cell.y).r,f.x),
		lerpf(image.get_pixel(cell.x,y).r,image.get_pixel(x,y).r,f.x),f.y)

func height(q:Vector2):
	if tick<0: return 0.
	var grid = (q*(N/EXTENT)).posmod(N).posmod(N)
	var cell = Vector2i(grid)
	var f = grid-grid.floor()
	return lerpf(read_height(images[tick%2],cell,f),read_height(images[(tick+1)%2],cell,f),mix_t)
