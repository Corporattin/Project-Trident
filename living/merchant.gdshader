shader_type spatial;
render_mode cull_disabled;
uniform vec4 paint : source_color;
uniform float length_m;
uniform bool freight;
varying vec3 point;
void vertex(){point=VERTEX;}
void fragment(){
 vec3 col=paint.rgb;
 float deck=length_m*.055;
 float y=point.y/deck;
 float aa=max(.0002,fwidth(y));
 float wear=sin(floor(point.x*3.)*137.2)*sin(floor(point.x*.82)*4.2);
 float wet=1.-smoothstep(.13,.42,y+.07*wear);
 float lip=1.-smoothstep(.01,.032+aa,abs(y-.926));
 float belt=1.-smoothstep(.015,.06+aa,abs(y-.26));
 float fade=1.-smoothstep(.04,.29,aa);
 col*=1.-wet*.27-.085*wear*fade-.22*smoothstep(.95,1.,y);
 col=mix(col,vec3(.85,.77,.59),lip*fade*.68);
 col=mix(col,vec3(.055,.095,.119),belt*.75*fade);
 if(freight){
  vec2 anchor=vec2(abs(point.x/length_m-.429),abs(y-.69)*.05);
  col*=.26+.74*smoothstep(.005,.009+aa*.05,length(anchor));
  float drain=1.-smoothstep(.001,.003+aa*.02,abs(fract(point.x*.22)-.5)*.11);
  col*=1.-.24*drain*fade*smoothstep(.55,.9,y);
 }
 ALBEDO=col;
 ROUGHNESS=.72-.38*wet;
 METALLIC=.13;
}
