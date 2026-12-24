shader_type spatial;
uniform vec4 paint:source_color;
varying vec2 panel;
void vertex(){panel=UV;}
void fragment(){
 vec2 rim=min(panel,1.-panel);
 float aa=fwidth(panel.x);
 float detail=1.-smoothstep(.01,.05,aa);
 float rib=cos(panel.x*6.283185*22.);
 float flange=1.-smoothstep(.01,.055,min(rim.x*3.,rim.y));
 ALBEDO=paint.rgb*(.95+.16*rib*detail-.38*flange);
 ROUGHNESS=.65;
 METALLIC=.09;
}
