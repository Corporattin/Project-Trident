shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
uniform float clock;
uniform float scale_m;
uniform float intensity;
uniform float light;
varying float strength;

float rnd(float i){return fract(sin(i*34.271+3.5)*7721.61);}
void vertex(){
 float i=float(INSTANCE_ID);
 float side=mod(i,2.)*2.-1.;
 float seed=rnd(i);
 float age=fract(clock*(.77+.52*rnd(i+71.))+seed);
 float spread=rnd(i+111.);
 float rise=4.*age*(1.-age)*(.8+2.4*spread)*intensity;
 float back=seed*7.+age*(8.+11.*intensity);
 vec3 offset=vec3(-back,rise,side*(1.8+.31*back+age*(2.+4.*spread)));
 vec3 at=(MODEL_MATRIX*vec4(offset*scale_m,1.)).xyz;
 float diameter=(.45+2.7*rnd(i+46.))*(.65+age)*scale_m;
 vec3 billboard=INV_VIEW_MATRIX[0].xyz*VERTEX.x+INV_VIEW_MATRIX[1].xyz*VERTEX.y;
 POSITION=PROJECTION_MATRIX*VIEW_MATRIX*vec4(at+billboard*diameter,1.);
 strength=intensity*smoothstep(0.,.15,age)*(1.-smoothstep(.35,1.,age));
}
void fragment(){
 vec2 delta=UV*2.-1.;
 ALBEDO=vec3(.84,.96,1.)*light;
 ALPHA=.49*strength*(1.-smoothstep(.04,1.,dot(delta,delta)));
}
