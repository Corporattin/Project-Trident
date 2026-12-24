shader_type spatial;
render_mode unshaded,cull_disabled;
uniform float light_level=1.0;
uniform float storm=0.0;
varying vec3 coast;
float grain(vec2 p) {
	vec2 i=floor(p), f=fract(p);
	f=f*f*(3.-2.*f);
	vec4 g=fract(sin(dot(i,vec2(71.2,31.7))+vec4(0.,71.2,31.7,102.9))*5182.72);
	return mix(mix(g.x,g.y,f.x),mix(g.z,g.w,f.x),f.y);
}
void vertex(){ coast=VERTEX; }
void fragment(){
	// Distant submerged triangles can otherwise silhouette against the sky
	// beyond the transparent sea mesh. Keep all land and the near shelf.
	if(length(VERTEX)>18000. || (coast.y<0. && length(VERTEX)>12000.)) discard;
	vec3 n=normalize(cross(dFdx(VERTEX),dFdy(VERTEX)));
	float haze=smoothstep(900.,18000.-storm*12100.,length(VERTEX));
	vec2 p=coast.xz*.25;
	float groves=grain(p*.24)*.45+grain(p*.077)*.4+grain(p*1.11)*.15;
	float elevation=coast.y+2.8*(groves-.5);
	vec3 beach=mix(vec3(.62,.51,.39),vec3(.87,.76,.59),groves);
	vec3 forest=mix(vec3(.045,.14,.16),vec3(.29,.49,.28),groves);
	vec3 hills=mix(forest,COLOR.rgb,smoothstep(40.,310.,elevation));
	vec3 land=mix(beach,hills,smoothstep(.62,2.1,elevation));
	land=mix(vec3(.62,.86,.86),land,smoothstep(-.5,.58,coast.y));
	vec3 col=land*(.65+.56*abs(dot(n,normalize(vec3(.4,.2,.65)))));
	vec3 mist=mix(vec3(.76,.86,.91),vec3(.49,.57,.72),storm);
	vec3 sand=mix(vec3(.36,.55,.41),vec3(.88,.82,.60),smoothstep(.27,.64,groves));
	col=mix(sand,col,smoothstep(-.8,.4,coast.y));
	ALBEDO=mix(col,mist,haze)*(.25+.75*light_level);
}
