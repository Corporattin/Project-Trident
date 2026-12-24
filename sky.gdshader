shader_type canvas_item;
uniform vec2 sun_pixel;
uniform float clock;
uniform float rain = 0.0;
uniform float horizon;
uniform float watch = -1.0;
uniform float sunlight = 1.0;
uniform float bearing;
float noise_at(vec2 q){
 vec3 k=fract(q.xyx*.1031);
 k+=dot(k,k.yzx+33.33);
 return fract((k.x+k.y)*k.z);
}
float layer(vec2 p){
 vec2 i=floor(p),f=fract(p);
 f=f*f*(3.-2.*f);
 return mix(mix(noise_at(i),noise_at(i+vec2(1,0)),f.x),
            mix(noise_at(i+vec2(0,1)),noise_at(i+1.),f.x),f.y);
}
float vapor(vec2 p){
 mat2 turn=mat2(vec2(.8,.6),vec2(-.6,.8));
 float value=0.,weight=.52;
 for(int i=0;i<5;i++){
  value+=weight*layer(p);
  p=turn*p*2.08+7.;
  weight*=.5;
 }
 return value;
}
void fragment(){
 vec2 uv=UV;
 float h=max(0.,horizon-uv.y);
 vec3 col=mix(vec3(1.,.48,.4),vec3(.55,.15,.54),smoothstep(0.,.16,h));
 col=mix(col,vec3(.065,.035,.22),smoothstep(.09,.42,h));
 float altitude=watch < 0.0 ? .065 : .185-.34*watch*watch;
 float r=length((uv-vec2(.735,horizon-altitude))*vec2(1.6,1.));
 col+=vec3(.62,.23,.06)*exp(-r*9.);
 if(r<.081 && (h>.085 || fract(uv.y*86.)>.18)){col=vec3(1.,.72+h*1.7,.48);}
 col+=.018*sin(uv.y*245.+sin(uv.x*13.+clock*.03)*2.);
 vec2 grid=floor(uv*vec2(560.,340.));
 float stars=step(.9975,fract(sin(dot(grid,vec2(12.9898,78.233)))*43758.54));
 vec2 front=uv*vec2(5.,9.)+vec2(clock*.06,0.);
 float cloud=sin(front.x*5.+cos(front.y*3.))*.11+sin(front.x+sin(front.y*3.))*.25+sin(front.y*16.+sin(front.x*5.))*.03;
 col=mix(col,vec3(.29,.39,.55)*(.9+.38*cloud)+.26*exp(-h*8.),rain);
 if(watch>=0.){
  float day=clamp(sunlight+.32*rain,0.,1.);
  vec3 horizon_color=mix(vec3(.96,.61,.45),vec3(.74,.86,.915),day);
  vec3 clear=mix(horizon_color,vec3(.145,.39,.68),smoothstep(.0,.47,h));
  float sun_d=length((uv-sun_pixel)*vec2(1.6,1.));
  clear+=vec3(1.,.86,.64)*(.38*exp(-sun_d*7.)+1.-smoothstep(.015,.018,sun_d));
  float angle=bearing+atan((uv.x-.5)*1.04);
  vec2 plane=vec2(sin(angle),cos(angle))*.9/(h+.047)+vec2(clock*.008,0.);
  float mass=vapor(plane);
  float cover=smoothstep(.48-.16*rain,.72,mass)*smoothstep(.0,.09,h);
  vec3 edge=mix(vec3(.98,.63,.48),vec3(.99,.98,.93),day);
  vec3 bank=mix(edge,vec3(.48,.59,.73),smoothstep(.54,.86,mass));
  // Distant trade-wind cumulus in bearing space. Light rims and slate bases.
  vec2 bank_uv=vec2(5.5*sin(angle)+clock*.005,5.5*cos(angle));
  float depth=layer(bank_uv*1.7)+.33*layer(bank_uv*4.3);
  float shape=depth+.21*vapor(bank_uv*8.+vec2(h*34.,h*9.))-h*5.1;
  float opacity=smoothstep(.56,.70,shape)*smoothstep(.0,.038,h);
  vec3 cloud_base=mix(vec3(.59,.37,.47),vec3(.47,.62,.77),day);
  vec3 puffs=mix(edge,cloud_base,smoothstep(.61,1.08,shape));
  clear=mix(clear,puffs,.83*opacity);
  clear=mix(clear,bank,cover*.87);
  col=mix(clear,vec3(.43,.53,.64)+(.65-mass)*.46+.14*exp(-h*10.),rain);
 }
 COLOR=vec4(mix(vec3(.035,.05,.16)+stars*.72*step(.03,h)*step(sunlight,.32),col,sunlight),1.);
}
