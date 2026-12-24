shader_type spatial;
uniform vec4 paint : source_color;
uniform bool glazing;
varying vec3 local;

float grain(vec2 p) {
 vec3 k=fract(p.xyx*vec3(.1031,.1030,.0973));
 k+=dot(k,k.yzx+33.33);
 return fract((k.x+k.y)*k.z);
}
void vertex(){ local=VERTEX; }
void fragment(){
 if(glazing){
  float edge=pow(1.-clamp(dot(NORMAL,VIEW),0.,1.),3.);
  vec3 reflected=(INV_VIEW_MATRIX*vec4(reflect(-VIEW,NORMAL),0.)).xyz;
  ALBEDO=paint.rgb*.62;
  ROUGHNESS=.14;
  METALLIC=.32;
  EMISSION=mix(vec3(.012,.045,.07),vec3(.28,.54,.63),smoothstep(-.14,.32,reflected.y))*(.26+.48*edge);
 }else{
  // Local metres keep plating and runoff fixed to the moving mesh.
  vec2 uv=vec2(local.x+local.z*.39,local.y);
  vec2 plate=uv/vec2(4.8,1.38);
  plate.x+=floor(plate.y)*.5;
  vec2 dist=abs(fract(plate+.5)-.5);
  vec2 aa=max(fwidth(uv)/vec2(4.8,1.38),vec2(.0001));
  vec2 lines=1.-smoothstep(vec2(0.),aa+vec2(.004,.012),dist);
  float seam=max(lines.x,lines.y)*(1.-smoothstep(.14,.46,max(aa.x,aa.y)));
  float stain=grain(floor(uv*vec2(5.,.25)))*grain(floor(uv*vec2(.8,.55)));
  float salt=1.-smoothstep(.2,2.4+stain,local.y);
  float shade=.96+.033*grain(floor(plate))-.034*seam-.056*stain-.19*salt;
  ALBEDO=paint.rgb*shade;
  ROUGHNESS=.65+.16*stain-.25*salt;
  METALLIC=.06;
 }
}
