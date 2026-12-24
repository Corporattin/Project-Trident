shader_type spatial;
render_mode ambient_light_disabled,specular_disabled,cull_disabled;
uniform sampler2D seabed : filter_linear,repeat_disable;
uniform bool mapped=false;
uniform vec2 origin_nm;
uniform vec2 east=vec2(1.,0.);
uniform float clock;
uniform sampler2D spectrum : filter_linear, repeat_disable;
uniform bool spectral=false;
vec3 sample_tile(vec2 grid,float frame){
 vec2 tile=vec2(mod(frame,12.),floor(frame/12.));
 return textureLod(spectrum,(tile*98.+grid+1.5)/vec2(1176.,784.),0.).rgb;
}
vec3 ocean_band(vec2 q){
 if(!spectral) return vec3(0.);
 vec2 grid=mod(mod(q*.25,96.),96.);
 float time_index=mod(clock*4.,96.);
 float i=floor(time_index);
 return (mix(sample_tile(grid,i),sample_tile(grid,mod(i+1.,96.)),fract(time_index))-.5)*vec3(5.,.48,.48);
}
uniform vec2 wave_axis=vec2(1.,0.);
uniform vec2 wave_origin;
uniform vec4 vessels[6]; // local x,z and forward unit vector
uniform vec2 dimensions[6]; // length and speed
uniform int nearby=0;
uniform vec4 streams[48]; // 8 stern samples per visible hull, packed in display order
float residual(int slot,vec2 point,vec2 stern,float len,float power,float rough){
 vec4 prev=vec4(stern,0.,power);
 float best=1e8;
 vec2 state=vec2(0.);
 for(int j=0;j<8;j++){
  vec4 past=streams[slot*8+j];
  if(past.z<=0.) break;
  vec2 leg=past.xy-prev.xy;
  float u=clamp(dot(point-prev.xy,leg)/max(.001,dot(leg,leg)),0.,1.);
  vec4 hit=mix(prev,past,u);
  vec2 delta=point-hit.xy;
  float r=dot(delta,delta);
  if(r<best){ best=r; state=hit.zw; }
  prev=past;
 }
 float width=.085*len+state.x*.44;
 float spread=sqrt(best)/width+(rough-.5)*.65;
 float churn=1.-smoothstep(.1,1.35,spread);
 float edge=1.-smoothstep(.0,.48,abs(spread-1.-state.x*.018));
 return state.y*(churn+.33*edge)*(1.-smoothstep(1.,48.,state.x));
}
vec2 ocean_point(vec2 point){
 return wave_origin+mat2(wave_axis,vec2(-wave_axis.y,wave_axis.x))*point;
}
vec3 phases(vec2 q){
 return vec3(dot(q,vec2(.032,.018))+clock*.63,dot(q,vec2(-.022,.083))-clock*.94,dot(q,vec2(.146,-.087))+clock*1.29);
}
uniform float rain=0.;
uniform float size_ratio=1.;
uniform float sunlight=1.;
uniform vec4 history[16];
uniform int samples_used=0;
uniform bool patrol_wake=false;
uniform float underway=1.;
uniform vec3 to_sun = vec3(.4,.35,-.8);
uniform vec3 mist = vec3(.76,.86,.91);
varying vec3 p;
float hash(vec2 u){vec3 q=fract(u.xyx*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float n(vec2 u){
 vec2 i=floor(u),f=fract(u); f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
// XY is a stern position in ship-local metres, Z seconds old, W wash strength.
float prop_wash(vec2 point,float eddy,float spray){
 if(samples_used==0 || length(point)>1650.) return 0.;
 vec4 prev=vec4(-76.*size_ratio,0.,0.,min(1.,underway*1.14));
 float best=10000000.;
 vec2 state=vec2(0.);
 for(int i=0;i<16;i++){
  if(i>=samples_used) break;
  vec4 past=history[i];
  vec2 leg=past.xy-prev.xy;
  float t=clamp(dot(point-prev.xy,leg)/max(.001,dot(leg,leg)),0.,1.);
  vec4 nearest=mix(prev,past,t);
  vec2 delta=point-nearest.xy;
  float dist2=dot(delta,delta);
  if(dist2<best){best=dist2;state=nearest.zw;}
  prev=past;
 }
 float age=state.x;
 float width=size_ratio*7.+age*.29;
 float radius=sqrt(best)+(eddy-.5)*width*.65;
 float core=1.-smoothstep(width*.28,width*1.45,radius);
 float wave=1.-smoothstep(0.,width*.47,abs(radius-width-age*.68));
 float jets=1.-smoothstep(.3,3.7,abs(radius-3.8*size_ratio));
 return state.y*(1.-smoothstep(2.,94.,age))*
   (core*(.24+.68*spray)+.54*wave*eddy+.43*jets*exp(-age*.12));
}
void vertex(){
 vec2 a=VERTEX.xz/900.;
 VERTEX.xz*=1.+28.*a*a*a*a;
 p=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
 vec2 q=ocean_point(p.xz);
 vec3 phase=phases(q);
 float h=(1.+.86*rain)*(ocean_band(q).x+dot(vec3(.87,.35,.13),sin(phase))-.1*cos(2.*phase.x)+.66*sin(dot(q,vec2(.014,-.021))+clock*.5));
 VERTEX.y+=h;p.y+=h;
}
void fragment(){
 vec3 ray=CAMERA_POSITION_WORLD-p;
 float d=length(ray);
 vec3 v=normalize(ray);
 vec2 uv=(origin_nm+mat2(east,vec2(-east.y,east.x))*p.xz/1852.)/vec2(72.,48.);
 float bed=640.;
 if(mapped && all(greaterThanEqual(uv,vec2(0.))) && all(lessThanEqual(uv,vec2(1.)))) bed=max(.1,texture(seabed,uv).r);
 vec2 q=ocean_point(p.xz);
 vec2 u=q+vec2(clock*.63,clock*.27);
 float a=n(u*vec2(.052,.15)+clock*.12);
 float b=n(mat2(vec2(.8,.6),vec2(-.6,.8))*u*vec2(.16,.51)+a-clock*.22);
 float c=n(u*vec2(.64,1.32)+a*1.7);
 float chop=1.-smoothstep(105.,640.,d);
 vec3 phase=phases(q);
 float cross_sea=dot(q,vec2(.014,-.021))+clock*.5;
 vec3 weights=cos(phase)*vec3(.87,.35,.13);
 vec3 band=ocean_band(q);
 weights.x+=.20*sin(2.*phase.x);
 vec2 g=-band.yz-(.66*cos(cross_sea)*vec2(.014,-.021)+weights.x*vec2(.032,.018)+weights.y*vec2(-.022,.083)+weights.z*vec2(.146,-.087));
 float swell=n(q*.019+clock*.044);
 vec2 ripples=vec2(a-.5,swell-.5)*.14+vec2(b-.5,c-.5)*(.036+.11*chop);
 // Keep large swells legible while filtering small facets at grazing angles.
 float facets=1.-smoothstep(180.,1600.,d/max(.32,abs(v.y)));
 vec2 grad=g*(1.+rain*.86)+ripples*(.36+.64*facets);
 vec2 slope=vec2(dot(grad,wave_axis),dot(grad,vec2(-wave_axis.y,wave_axis.x)));
 vec3 normal=normalize(vec3(slope.x,1.,slope.y));
 float incidence=clamp(dot(v,normal),0.,1.);
 float fresnel=.035+.89*pow(1.-incidence,4.);
 float path=bed/max(.24,abs(v.y));
 float transmission=exp(-path*(.088+.28*rain));
 vec3 deep=mix(vec3(.014,.125,.213),vec3(.05,.305,.396),a*.35+swell*.5+b*.15);
 vec3 turquoise=mix(vec3(.06,.62,.56),vec3(.04,.395,.49),smoothstep(1.,45.,bed));
 vec3 col=mix(turquoise,deep,smoothstep(12.,110.,bed));
 col=mix(col,vec3(.12,.22,.29),.69*rain);
 vec3 refl=reflect(-v,normal);
 col=mix(col,mix(mist,vec3(.19,.47,.72),smoothstep(0.,.86,refl.y)),fresnel);
 float crest=dot(sin(phase),vec3(.32,.18,.08))+.22*sin(cross_sea)+.46*band.x;
 float through=smoothstep(.12,.91,crest)*(.24+.76*max(0.,dot(-v,to_sun)))*(1.-rain*.62);
 col=mix(col,vec3(.075,.64,.60),through*.76);
 col*=1.-.17*smoothstep(.08,.88,-crest)*(1.-fresnel);
 float s=max(0.,dot(refl,normalize(to_sun)));
 col+=vec3(1.,.89,.68)*(pow(s,920.)*1.8+.28*pow(s,115.)+.07*pow(s,12.))*(1.-rain);
 vec2 hull=p.xz/size_ratio;
 // Approximate ambient occlusion by the near hull even at zero speed.
 float beam=mix(9.8,0.,pow(smoothstep(30.,78.,hull.x),1.35));
 float edge=length(max(vec2(abs(hull.y)-beam,abs(hull.x)-77.),vec2(0.)));
 float contact=exp(-.29*edge);
 col*=1.-.42*contact;
 float trail=abs(abs(hull.y)-9.-max(0.,-hull.x-38.)*.205);
 float foam=(1.-smoothstep(.0,7.,trail))*smoothstep(.18,.72,b)*smoothstep(10.,65.,-hull.x);
 foam+=smoothstep(61.,85.,-hull.x)*(1.-smoothstep(3.,16.,abs(hull.y)))*c;
 foam+=smoothstep(41.,72.,hull.x)*(1.-smoothstep(0.,5.,abs(abs(hull.y)-max(0.,78.-hull.x)*.38)))*(1.-smoothstep(77.,84.,hull.x));
 foam=underway*foam*exp(-abs(hull.x+36.)*.005);
 if(patrol_wake){
  foam*=smoothstep(-85.,-52.,hull.x);
  foam+=prop_wash(p.xz,a,.55*b+.45*c);
 }
 foam+=.28*contact*smoothstep(.52,.82,c+.16*b)*(.35+underway);
 // Short wind streaks on crests give a fixed scale for judging motion.

 foam+=(.51+.32*rain)*smoothstep(.46-.16*rain,.94,crest+.45*(a-.5))*smoothstep(.42,.88,b+.18*c);
 float behind=75.*size_ratio-p.x;
 float shoulder=abs(abs(p.z)-min(behind*.47,6.*size_ratio+behind*.19)+(a-.5)*4.);
 foam+=underway*(1.-smoothstep(1.,6.,shoulder))*smoothstep(0.,16.,behind)*exp(-max(0.,behind)*.009)*(.13+.87*b);
 for(int i=0;i<6;i++){
  if(i>=nearby) break;
  vec2 diff=p.xz-vessels[i].xy;
  if(dot(diff,diff)>640000.) continue;
  vec2 dir=vessels[i].zw;
  float len=dimensions[i].x;
  float speed=dimensions[i].y;
  float along=dot(diff,dir);
  float across=abs(dot(diff,vec2(-dir.y,dir.x)));
  float aft=-along-.48*len;
  float bow=along-.5*len;
  float beam2=.09*len*(1.-smoothstep(.26,.52,along/len));
  float rim=length(max(vec2(across-beam2,abs(along)-.49*len),vec2(0.)));
  col*=1.-.38*exp(-rim*30./len);
  float wash=(1.-smoothstep(.018*len,.11*len+max(0.,aft)*.08,across))*smoothstep(-.05*len,.04*len,aft);
  float ridge=abs(across+max(bow*.42,-.05*len+bow*.19)+(a-.5)*len*.048);
  float side=(1.-smoothstep(0.,len*.055+max(0.,-bow)*.022,ridge))*smoothstep(0.,len*.12,-bow);
  float power=clamp(speed/14.,0.,1.);
  float history_foam=residual(i,p.xz,vessels[i].xy-dir*len*.48,len,power,a);
  float fade=exp(-max(0.,aft)/max(1.,speed*3.));
  float core=max(history_foam,wash*power*fade);
  foam+=(core+.59*side*power*fade)*(.26+.68*b+.34*c);
 }
 foam+=rain*smoothstep(.68,.89,.45*a+.35*b+.2*c);
 if(mapped) foam+=(1.-smoothstep(.1,1.1,bed))*smoothstep(.24,.74,b)*.66;
 col=mix(col,vec3(.83,.96,.97),clamp(foam,0.,1.));
 float fog=1.-exp(-max(0.,d-320.)*(.00032+.00052*rain));
 ALBEDO=mix(col,mist,fog)*(.22+.78*sunlight);
 ALPHA=1.-transmission*(1.-fresnel)*(1.-fog)*(1.-clamp(foam,0.,1.));
 ALPHA*=(1.-smoothstep(18000.,24500.,d))*smoothstep(.0015,.008,abs(v.y));
}

// Preserve authored sky reflection and depth colour. Only the direct
// fraction is occluded by the shared directional shadow map.
void light(){
 if(LIGHT_IS_DIRECTIONAL){
  float direct=.22*(1.-.78*rain);
  DIFFUSE_LIGHT+=vec3(1.-direct*(1.-ATTENUATION));
 }
}
