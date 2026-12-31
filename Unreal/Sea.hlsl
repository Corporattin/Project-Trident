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
float t=Weather.x, speed=SeaMotion.x, hs=State.x;
bool localSea=Climate.z>0;
float storm=saturate((hs-.45)/5.7);
float overcast=localSea?Climate.x:storm;
float light=localSea?.115+.885*Airflow.z:1;
float fog=localSea?saturate(1-Climate.z/5500.)*(1-.79*saturate(Climate.y/12)):0;
float3 V=normalize(Observer.xyz-float3(XY,State.y));
float dist=length(XY-Observer.xy);
float3 sunlight=normalize(LightDir.xyz);
float3 horizon=lerp(float3(.45,.59,.69),float3(.14,.18,.22),storm);
float3 sky=lerp(float3(.042,.17,.38),float3(.032,.052,.082),storm);
if(localSea){
 horizon=lerp(lerp(float3(.52,.69,.84),float3(.105,.14,.18),overcast),float3(.46,.51,.54),fog);
 sky=lerp(lerp(float3(.035,.15,.36),float3(.02,.034,.06),overcast),horizon,fog*.96);
}
float clockSec=Weather.y;
if(hs<0) {
 if(hs< -1.5) return float3(.76,.86,.89)*(1-.38*State.y);
 float km=length((XY-Origin.xy)*float2(107,111));
 float3 forest=lerp(float3(.025,.09,.055),float3(.19,.25,.19),saturate(State.y/1800));
 return light*lerp(forest*(.32+1.14*Slope.x)*(.68+.55*sn.fb(XY*180)),horizon,1-exp(-km*(localSea?3912/Climate.z:.009+pow(saturate(Origin.z),3)*.32)));
}
float2 screenRay=float2(dot(V.xy,normalize(float2(-Observer.y,Observer.x))),0);
float2 rainUV=float2(screenRay.x+(localSea?clamp(dot(Airflow.xy,normalize(float2(-Observer.y,Observer.x)))*.032,-.75,.75):.18)*V.z,V.z)*float2(760,62);
rainUV.y-=frac(clockSec/128)*3072;
float rain=(localSea?saturate(pow(Climate.y/19,.65)):smoothstep(.68,1,storm))*smoothstep(.74,.99,sn.n(rainUV))*(localSea?.105:.048);
if(State.y>25) {
 float v=max(0.,-V.z);
 // March through a drifting slab of varying density.
 float clouds=0,lit=0;
 [unroll] for(int j=0;j<9;j++){
  float3 s=-V*(1+.085*j)/(v+.08)+float3(clockSec*.006,0,0);
  if(localSea)s=-V*(1+.085*j)/(v+.08)-float3(Airflow.xy*clockSec*.00055,0);
  float d=sn.volume(s*1.4)+.42*sn.volume(s*4)+.16*sn.volume(s*13);
  float alpha=saturate((d-.96+.33*overcast-.025*abs(j-4))*1.7);
  lit+=(1-clouds)*alpha*(.27+.12*j+.18*sn.volume(s*5+sunlight));
  clouds+=(1-clouds)*alpha;
 }
 float3 air=lerp(horizon,sky,saturate(pow(v,.6)*1.85));
 air=lerp(air,lerp(float3(1,.97,.91),float3(.135,.17,.20),overcast)*lit/max(.01,clouds),clouds*smoothstep(0,.08,v));
 return light*(lerp(air,horizon,fog)+rain+float3(1,.87,.64)*pow(saturate(dot(-V,sunlight)),190)*(1-overcast)*(1-fog));
}
// Advect toward the stern. Blend between repeating strips to conceal wrap.
float2 p=XY+float2(t,0);
float fade=smoothstep(1730.,2048.,t);
// Wind ripples travel independently of the ship.
float cs=cos(SeaFrame.z),ss=sin(SeaFrame.z);
float2 east=float2(cs,-ss),south=float2(ss,cs);
float2 m=SeaFrame.xy+float2(dot(XY,east),dot(XY,south));
float2 uv=float2(dot(m,float2(.82,-.57)),dot(m,float2(.57,.82)));
float2 a=uv*float2(.19,.057)-clockSec*float2(.39,.013);
float2 b=uv.yx*float2(.24,.48)+clockSec*float2(.09,-.53);
float ripple=sn.fb(a*.42);
float2 cap=float2(sn.fb(a+ripple),sn.fb(b+3*ripple))-.5;
float2 chop=float2(sn.n(a*2.7+cap),sn.n(b*1.9+cap))-.5;
float2 micro=(cap+.36*chop)*(.155+.14*storm)*rsqrt(1+dist*.0018);
if(localSea)micro*=clamp(.26+length(Airflow.xy)*.067,.25,1.55);
float2 slope=Slope+east*micro.x+south*micro.y;
float3 N=normalize(float3(-slope,1));
float3 R=reflect(-V,N);
float fr=.022+.978*pow(1-saturate(dot(V,N)),5);
float cloud=sn.fb(R.xy*3.6/(abs(R.z)+.23)+clockSec*.006);
float3 reflection=lerp(horizon,sky,saturate(abs(R.z)*2.5));
reflection=lerp(reflection,horizon*1.26,smoothstep(.42,.72,cloud)*.7);
float3 water=lerp(float3(.0018,.026,.055),float3(.002,.015,.022),storm);
float crest=saturate(.13+State.y/max(.4,hs)+slope.y);
water+=float3(.001,.052,.061)*crest*crest*(.6+.7*ripple);
water+=float3(.002,.070,.064)*smoothstep(.025,.30,Motion.y)*crest;
float3 col=lerp(water,reflection,fr)*(.62+.65*sn.fb(m*.0017+clockSec*.006));
float shine=saturate(dot(R,sunlight));
col+=float3(1,.83,.60)*(6*pow(shine,980)+.12*pow(shine,68))*(1-.96*overcast)*(1-fog);
// Approximate hull reflection along each reflected ray.
float hit=(sign(XY.y)*15-XY.y)/(abs(R.y)<.001?.001:R.y);
float hullX=XY.x+hit*R.x;
float hullZ=State.y+hit*R.z;
float shade=(1-smoothstep(100,145,abs(hullX)))*(1-smoothstep(7,24,hullZ))*step(0,hit)*step(-1,hullZ);
col=lerp(col,float3(.004,.013,.021),shade*.76*step(0,speed));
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
float white=smoothstep(.61,.94,State.y/max(.3,hs)+.55*(ripple-.5))*storm;
float breaker=smoothstep(.105,.235,length(Slope))*smoothstep(.33,.65,State.y/max(hs,.1)+.26*ripple);
spray*=1+Weather.z*2;
// Orbital displacements converge on sharp crests. Tear foam into streaks.
float compression=smoothstep(.17,.43,Motion.y+.12*(ripple-.5));
float lace=smoothstep(.32,.66,sn.fb(uv*float2(.29,.12)+cap*1.6));
float foam=saturate(compression*lace+.64*breaker+(wash*1.04+spray*1.55+diverge*.76)*sp+white);
float patch=smoothstep(.35,.79,turbulence+.28*(ripple-.5)+.21*foam);
float contact=(1-smoothstep(14,35,y))*(1-smoothstep(115,156,abs(x)));
col*=1-.62*contact*step(0,speed);
// Closest moving merchant. Align the wash with the water track and stretch the
// foam pattern using distance from the stern instead of screen coordinates.
if(CivilSize.x>0){
 float2 axis=float2(cos(Civil.z),sin(Civil.z));
 float2 local=XY-Civil.xy;
 float fore=dot(local,axis),side=dot(local,float2(-axis.y,axis.x));
 float halfL=CivilSize.x*.48,halfB=CivilSize.y*.5;
 float stern=-fore-halfL;
 float run=halfL-fore;
 float mag=saturate(CivilSize.z*.145);
 float edge=abs(side)-halfB*sqrt(saturate(run/(halfL*.42)));
 float washLen=max(0,stern);
 float crestLine=abs(edge-.26*washLen);
 float track=exp(-washLen/(halfL*2.8))*smoothstep(0,5,stern);
 float churn=exp(-pow(abs(side)/(halfB*.75+sqrt(washLen)+.1),2))*track;
 float fan=exp(-crestLine/(1.3+.028*washLen))*track;
 float rail=exp(-abs(edge-.061*run)/(1.3+.01*max(0,run)))*exp(-max(run,0)/(1.8*halfL))*smoothstep(0,3,run);
 float froth=sn.fb(float2(side*.53,fore*.13+clockSec*CivilSize.z*.12)+cap*2.4);
 col*=1-.48*(1-smoothstep(.9*halfB,1.55*halfB,abs(side)))*(1-smoothstep(.8*halfL,halfL,abs(fore)));
 col=lerp(col,float3(.04,.3,.31),saturate(churn*mag*.8));
 foam=saturate(foam+mag*(churn+fan+rail*1.75));
 patch=max(patch,smoothstep(.28,.68,froth)*saturate(churn+fan+rail));
}
col=lerp(col,float3(.032,.21,.22),saturate(wash*sp*.68));
col=lerp(col,float3(.84,.92,.94),foam*patch);
return light*(rain+lerp(col,horizon,1-exp(-dist*(localSea?3.912/Climate.z:lerp(.000051,.00036,storm)))));
