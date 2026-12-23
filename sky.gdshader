shader_type canvas_item;
uniform float clock;
uniform float horizon;
uniform float sunlight = 1.0;
void fragment(){
 vec2 uv=UV;
 float h=max(0.,horizon-uv.y);
 vec3 col=mix(vec3(1.,.48,.4),vec3(.55,.15,.54),smoothstep(0.,.16,h));
 col=mix(col,vec3(.065,.035,.22),smoothstep(.09,.42,h));
 float r=length((uv-vec2(.735,horizon-.065))*vec2(1.6,1.));
 col+=vec3(.62,.23,.06)*exp(-r*9.);
 if(r<.081 && (h>.085 || fract(uv.y*86.)>.18)){col=vec3(1.,.72+h*1.7,.48);}
 col+=.018*sin(uv.y*245.+sin(uv.x*13.+clock*.03)*2.);
 COLOR=vec4(mix(vec3(.035,.05,.16),col,sunlight),1.);
}

