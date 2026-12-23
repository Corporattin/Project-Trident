shader_type spatial;
render_mode unshaded, cull_disabled;
uniform float clock;
uniform float rain = 0.0;
uniform float size_ratio=1.0;
uniform float sunlight = 1.0;
uniform float underway = 1.0;
varying vec3 p;
float hash(vec2 u){return fract(sin(dot(u,vec2(41.3,289.1)))*43758.54);}
float n(vec2 u){
 vec2 i=floor(u), f=fract(u); f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void vertex(){
 VERTEX.y+=(1.+.8*rain)*(.28*sin(VERTEX.x*.23+clock*1.7)+.22*sin(VERTEX.z*.42-clock));
 p=VERTEX;
}
void fragment(){
 vec2 u=p.xz+vec2(clock*3.,0.);
 float a=n(u*vec2(.095,.42)+clock*.24);
 float b=n(u*vec2(.37,1.2)-clock*.42);
 float c=n(u*vec2(.9,3.)+a*2.);
 float w=.53*a+.32*b+.15*c;
 float d=length(p-CAMERA_POSITION_WORLD);
 float glint=exp(-pow(abs(SCREEN_UV.x-.735)*6.,2.));
 vec3 col=mix(vec3(.014,.046,.17),vec3(.1,.46,.62),smoothstep(.26,.85,w));
 col+=vec3(.94,.25,.39)*glint*smoothstep(.34,.78,w);
 col+=vec3(.35,.5,.6)*smoothstep(.7,.85,w);
 vec3 hull=p/size_ratio;
 float trail=abs(abs(hull.z)-10.-max(0.,-hull.x-50.)*.19);
 float foam=(1.-smoothstep(.0,5.,trail))*smoothstep(.32,.8,b)*smoothstep(15.,75.,-hull.x);
 foam+=smoothstep(76.,94.,-hull.x)*(1.-smoothstep(2.,14.,abs(hull.z)))*c;
 col=mix(col,vec3(.53,.92,1.),underway*foam*exp(-abs(hull.x+80.)*.008));
 vec3 haze=mix(vec3(1.,.48,.4),vec3(.49,.57,.72),rain);
 col=mix(col,vec3(.03,.09,.17)+vec3(.23,.35,.51)*w+.57*smoothstep(.59,.83,w),rain*.8);
 ALBEDO=(.24+.76*sunlight)*mix(col,haze,smoothstep(180.,1100.-rain*600.,d));
}
