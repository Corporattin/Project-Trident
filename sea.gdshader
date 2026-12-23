shader_type spatial;
render_mode unshaded,cull_disabled;
uniform sampler2D seabed : filter_linear,repeat_disable;
uniform bool mapped=false;
uniform vec2 origin_nm;
uniform vec2 east=vec2(1.,0.);
uniform float clock;
uniform float rain=0.;
uniform float size_ratio=1.;
uniform float sunlight=1.;
uniform float underway=1.;
uniform vec3 to_sun = vec3(.4,.35,-.8);
uniform vec3 mist = vec3(.76,.86,.91);
varying vec3 p;
float hash(vec2 u){vec3 q=fract(u.xyx*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float n(vec2 u){
 vec2 i=floor(u),f=fract(u); f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void vertex(){
 vec2 a=VERTEX.xz/900.;
 VERTEX.xz*=1.+28.*a*a*a*a;
 p=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
 float h=(1.+1.4*rain)*(.44*sin(p.x*.057+p.z*.044+clock*1.02)+.22*sin(p.z*.136-p.x*.022-clock*1.35));
 VERTEX.y+=h;p.y+=h;
}
void fragment(){
 vec3 ray=CAMERA_POSITION_WORLD-p;
 float d=length(ray);
 vec3 v=normalize(ray);
 vec2 uv=(origin_nm+mat2(east,vec2(-east.y,east.x))*p.xz/1852.)/vec2(72.,48.);
 float bed=640.;
 if(mapped && all(greaterThanEqual(uv,vec2(0.))) && all(lessThanEqual(uv,vec2(1.)))) bed=max(.1,texture(seabed,uv).r);
 vec2 u=p.xz+vec2(clock*1.3,0.);
 float a=n(u*vec2(.052,.15)+clock*.12);
 float b=n(u*vec2(.16,.51)-clock*.22);
 float c=n(u*vec2(.64,1.32)+a*1.7);
 float ripple=(b*.55+c*.45-.5)*(1.-smoothstep(180.,1100.,d));
 vec3 normal=normalize(vec3(.075*cos(p.x*.057+p.z*.044+clock*1.02)+ripple*.27,1.,(a-.5)*.24+ripple*.39));
 float incidence=clamp(dot(v,normal),0.,1.);
 float fresnel=.035+.89*pow(1.-incidence,4.);
 float path=bed/max(.24,abs(v.y));
 float transmission=exp(-path*(.088+.28*rain));
 vec3 deep=mix(vec3(.025,.17,.265),vec3(.068,.32,.43),a*.55+b*.45);
 vec3 turquoise=mix(vec3(.06,.62,.56),vec3(.04,.395,.49),smoothstep(1.,45.,bed));
 vec3 col=mix(turquoise,deep,smoothstep(12.,110.,bed));
 col=mix(col,vec3(.12,.22,.29),.69*rain);
 vec3 refl=reflect(-v,normal);
 col=mix(col,mix(mist,vec3(.19,.47,.72),smoothstep(0.,.86,refl.y)),fresnel);
 float s=max(0.,dot(refl,normalize(to_sun)));
 col+=vec3(1.,.89,.68)*(pow(s,180.)*1.6+.11*pow(s,14.))*(1.-rain);
 vec2 hull=p.xz/size_ratio;
 float trail=abs(abs(hull.y)-9.-max(0.,-hull.x-38.)*.205);
 float foam=(1.-smoothstep(.0,7.,trail))*smoothstep(.18,.72,b)*smoothstep(10.,65.,-hull.x);
 foam+=smoothstep(61.,85.,-hull.x)*(1.-smoothstep(3.,16.,abs(hull.y)))*c;
 foam+=smoothstep(41.,72.,hull.x)*(1.-smoothstep(0.,5.,abs(abs(hull.y)-max(0.,78.-hull.x)*.38)))*(1.-smoothstep(77.,84.,hull.x));
 foam=underway*foam*exp(-abs(hull.x+36.)*.005);
 foam+=rain*smoothstep(.68,.89,.45*a+.35*b+.2*c);
 if(mapped) foam+=(1.-smoothstep(.1,1.1,bed))*smoothstep(.24,.74,b)*.66;
 col=mix(col,vec3(.83,.96,.97),clamp(foam,0.,1.));
 float fog=smoothstep(450.,16000.-rain*12200.,d);
 ALBEDO=mix(col,mist,fog)*(.22+.78*sunlight);
 ALPHA=1.-transmission*(1.-fresnel)*(1.-fog)*(1.-clamp(foam,0.,1.));
}
