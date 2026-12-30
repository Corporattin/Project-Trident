// Coordinates are metres in the vessel frame. Interpolated normals come from the buoyancy field.
struct SurfaceNoise {
 float hash(float2 p) {
  float3 h=frac(p.xyx*float3(.1031,.1030,.0973));
  h+=dot(h,h.yzx+33.33);
  return frac((h.x+h.y)*h.z);
 }
 float n(float2 p) {
  float2 i=floor(p),a=frac(p); a=a*a*(3-2*a);
  return lerp(lerp(hash(i),hash(i+float2(1,0)),a.x),lerp(hash(i+float2(0,1)),hash(i+1),a.x),a.y);
 }
 float fb(float2 p) {
  return .54*n(p)+.26*n(p*2.23)+.14*n(p*4.65)+.06*n(p*9.3);
 }
};
SurfaceNoise sn;
float t=Motion.x, speed=Motion.y, hs=State.x;
float storm=saturate((hs-.45)/5.7);
float3 V=normalize(float3(-240,316,128)-float3(XY,State.y));
float dist=length(XY-float2(-240,316));
float3 sunlight=normalize(float3(.65,-.69,.32));
float3 horizon=lerp(float3(.68,.84,.93),float3(.34,.41,.45),storm);
float3 sky=lerp(float3(.107,.35,.62),float3(.09,.135,.19),storm);
if(State.y>25) {
 float v=max(0.,-V.z);
 float clouds=sn.fb(V.xy*4/(v+.25));
 float3 air=lerp(horizon,sky,saturate(pow(v,.6)*1.85));
 air=lerp(air,lerp(float3(1,.97,.91),float3(.38,.42,.46),storm),smoothstep(.46-storm*.12,.72,clouds)*smoothstep(0,.22,v));
 return air+float3(1,.87,.64)*pow(saturate(dot(-V,sunlight)),190)*(1-storm);
}
// Advect toward the stern. Blend between repeating strips to conceal wrap.
float2 p=XY+float2(t,0);
float fade=smoothstep(1730.,2048.,t);
float2 q=p*float2(.28,.53);
float2 cap=float2(sn.fb(q),sn.fb(q.yx+13))-.5;
float ripple=sn.fb(p*.075);
if(fade>0) {
 float2 alt=q-float2(2048*.28,0);
 cap=lerp(cap,float2(sn.fb(alt),sn.fb(alt.yx+13))-.5,fade);
 ripple=lerp(ripple,sn.fb((p-float2(2048,0))*.075),fade);
}
float2 slope=Slope+cap*(.19+.27*storm)*saturate(520/dist);
float3 N=normalize(float3(-slope,1));
float3 R=reflect(-V,N);
float fr=.023+.977*pow(1-saturate(dot(V,N)),5);
float3 reflection=lerp(horizon,sky,saturate(R.z*1.85));
float3 water=lerp(float3(.004,.087,.125),float3(.006,.036,.055),storm);
water+=float3(.001,.065,.068)*saturate(.32+State.y/max(.5,hs)+slope.y);
float3 col=lerp(water,reflection,fr);
float shine=saturate(dot(R,sunlight));
col+=float3(1,.88,.65)*(4*pow(shine,550)+.14*pow(shine,48))*(1-.8*storm);
float x=XY.x,y=abs(XY.y);
float aft=max(0,-x-138),bow=max(0,143-x);
float sp=saturate(speed/10.);
float wakeWidth=10+sqrt(aft)*1.18;
float turbulence=sn.fb(p*.26+cap*2);
if(fade>0)turbulence=lerp(turbulence,sn.fb((p-float2(2048,0))*.26+cap*2),fade);
float wash=exp(-aft/211)*smoothstep(0,14,aft)*(1-smoothstep(.35,1.25,abs(y-6)/wakeWidth));
float bank=16*saturate(sqrt(bow/43.))+.092*bow;
float spray=exp(-abs(y-bank)/(2+bow*.021))*exp(-bow/248)*smoothstep(0,5,bow);
float diverge=exp(-abs(y-15-aft*.34)/(2+aft*.036))*exp(-aft/390)*smoothstep(0,26,aft);
float white=smoothstep(.49,.85,State.y/max(.3,hs)+.55*(ripple-.5))*storm;
float foam=saturate((wash*1.04+spray*1.55+diverge*.76)*sp+white);
float patch=smoothstep(.35,.79,turbulence+.28*(ripple-.5)+.21*foam);
float contact=(1-smoothstep(14,35,y))*(1-smoothstep(115,156,abs(x)));
col*=1-.62*contact;
col=lerp(col,float3(.11,.43,.45),saturate(wash*sp*.68));
col=lerp(col,float3(.84,.92,.94),foam*patch);
return lerp(col,horizon,smoothstep(630,3800,dist));
