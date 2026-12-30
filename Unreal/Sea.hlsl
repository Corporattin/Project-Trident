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
 float volume(float3 p) {
  float2 q=p.xy+floor(p.z)*31.7;
  return lerp(n(q),n(q+31.7),smoothstep(0,1,frac(p.z)));
 }
 float fb(float2 p) {
  return .54*n(p)+.26*n(p*2.23)+.14*n(p*4.65)+.06*n(p*9.3);
 }
};
SurfaceNoise sn;
float t=Weather.x, speed=Motion.y, hs=State.x;
float storm=saturate((hs-.45)/5.7);
float3 V=normalize(Observer.xyz-float3(XY,State.y));
float dist=length(XY-Observer.xy);
float3 sunlight=normalize(LightDir.xyz);
float3 horizon=lerp(float3(.68,.84,.93),float3(.24,.30,.36),storm);
float3 sky=lerp(float3(.107,.35,.62),float3(.09,.135,.19),storm);
float clockSec=Weather.y;
if(hs<0) {
 if(hs< -1.5) return float3(.76,.86,.89)*(.85+.15*Slope.x);
 float km=length((XY-Origin.xy)*float2(107,111));
 float3 forest=lerp(float3(.025,.09,.055),float3(.19,.25,.19),saturate(State.y/1800));
 return lerp(forest*(.68+.65*Slope.x),horizon,1-exp(-km*(.014+pow(saturate(Origin.z),3)*.32)));
}
float2 screenRay=float2(dot(V.xy,normalize(float2(-Observer.y,Observer.x))),0);
float2 rainUV=float2(screenRay.x+.18*V.z,V.z)*float2(760,62);
rainUV.y-=frac(clockSec/128)*3072;
float rain=smoothstep(.68,1,storm)*smoothstep(.74,.99,sn.n(rainUV))*.095;
if(State.y>25) {
 float v=max(0.,-V.z);
 // March through a drifting slab of varying density.
 float clouds=0,lit=0;
 [unroll] for(int j=0;j<9;j++){
  float3 s=-V*(1+.085*j)/(v+.08)+float3(clockSec*.006,0,0);
  float d=sn.volume(s*1.4)+.42*sn.volume(s*4)+.16*sn.volume(s*13);
  float alpha=saturate((d-.91+.29*storm-.014*abs(j-4))*1.7);
  lit+=(1-clouds)*alpha*(.55+.08*j);
  clouds+=(1-clouds)*alpha;
 }
 float3 air=lerp(horizon,sky,saturate(pow(v,.6)*1.85));
 air=lerp(air,lerp(float3(1,.97,.91),float3(.26,.30,.36),storm)*lit/max(.01,clouds),clouds*smoothstep(0,.08,v));
 return air+rain+float3(1,.87,.64)*pow(saturate(dot(-V,sunlight)),190)*(1-storm);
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
float x=XY.x,y=abs(XY.y-Motion.x);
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
float breaker=smoothstep(.083,.24,length(Slope))*smoothstep(.24,.6,State.y/max(hs,.1)+.26*ripple);
spray*=1+Weather.z*2;
float foam=saturate(breaker+(wash*1.04+spray*1.55+diverge*.76)*sp+white);
float patch=smoothstep(.35,.79,turbulence+.28*(ripple-.5)+.21*foam);
float contact=(1-smoothstep(14,35,y))*(1-smoothstep(115,156,abs(x)));
col*=1-.62*contact;
col=lerp(col,float3(.11,.43,.45),saturate(wash*sp*.68));
col=lerp(col,float3(.84,.92,.94),foam*patch);
return rain+lerp(col,horizon,smoothstep(670,lerp(16000,3100,storm),dist));
