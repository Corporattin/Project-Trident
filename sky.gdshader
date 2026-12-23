shader_type canvas_item;
uniform vec2 sun_pixel;
uniform float clock;
uniform float rain = 0.0;
uniform float horizon;
uniform float watch = -1.0;
uniform float sunlight = 1.0;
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
  clear+=.062*cloud*smoothstep(.05,.2,h);
  col=mix(clear,vec3(.5,.59,.68)+cloud*.09,rain);
 }
 COLOR=vec4(mix(vec3(.035,.05,.16)+stars*.72*step(.03,h)*step(sunlight,.32),col,sunlight),1.);
}
