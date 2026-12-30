import * as T from 'three';
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
import regions from './regions.json';
import traffic from './traffic.json';
const {earth,detail,weather,models}=ASSETS;
const $=id=>document.getElementById(id), rad=Math.PI/180, clamp=T.MathUtils.clamp;
const wrap=n=>((n+180)%360+360)%360-180;
const globe=$('globe'), lens=new T.WebGLRenderer({canvas:globe,alpha:true});
const camera=new T.OrthographicCamera(-1,1,1,-1,0,2), scene=new T.Scene();
camera.position.z=1;
let lon=-76,lat=13,zoom=1,selected=0,grid=true,ports=true;
const tex=new T.TextureLoader(),uniforms={};
for(const [key,value] of Object.entries({center:new T.Vector2(),scale:new T.Vector2(),gridStep:15,
 baseMap:tex.load(earth,draw),canal:tex.load(detail,draw),keys:new T.Vector4(-1,-1,-1,-1),
 tile0:null,tile1:null,tile2:null,tile3:null})) uniforms[key]={value};
uniforms.baseMap.value.wrapS=T.RepeatWrapping;
scene.add(new T.Mesh(new T.PlaneGeometry(2,2),new T.ShaderMaterial({uniforms,transparent:true,
 vertexShader:'varying vec2 screen; void main(){screen=position.xy;gl_Position=vec4(position.xy,0.,1.);}',
 fragmentShader:`
 varying vec2 screen;
 uniform vec2 center,scale;
 uniform float gridStep;
 uniform sampler2D baseMap,canal,tile0,tile1,tile2,tile3;
 uniform vec4 keys;
 void main(){
   vec2 p=screen*scale;
   float rr=dot(p,p);
   if(rr>1.){gl_FragColor=vec4(.15,.59,.86,.4*exp((1.-rr)*32.));return;}
   float z=sqrt(max(0.,1.-rr)),s=sin(center.y),c=cos(center.y);
   float lon=degrees(atan(p.x,z*c-p.y*s)+center.x);
   float lat=degrees(asin(clamp(p.y*c+z*s,-1.,1.)));
   vec2 uv=vec2(fract(lon/360.+.5),lat/180.+.5);
   vec3 color=texture2D(baseMap,uv).rgb;
   vec2 t=vec2(uv.x,min(.9999999,1.-uv.y))*vec2(12.,6.);
   float key=floor(t.y)*12.+floor(t.x);
   vec2 q=vec2(fract(t.x),1.-fract(t.y));
   if(key==keys.x)color=texture2D(tile0,q).rgb;
   if(key==keys.y)color=texture2D(tile1,q).rgb;
   if(key==keys.z)color=texture2D(tile2,q).rgb;
   if(key==keys.w)color=texture2D(tile3,q).rgb;
   vec2 a=(uv*vec2(360.,180.)-vec2(95.,95.))/vec2(10.,8.);
   if(a.x>0.&&a.y>0.&&a.x<1.&&a.y<1.) {
     float edge=min(min(a.x,1.-a.x),min(a.y,1.-a.y));
     color=mix(color,texture2D(canal,a).rgb,smoothstep(0.,.025,edge));
   }
   if(gridStep>0.){
     vec2 u=vec2(lon,lat)/gridStep;
     vec2 d=abs(fract(u+.5)-.5)/max(fwidth(u),vec2(.00001));
     color=mix(color,vec3(.80,.96,1.),.17*(1.-smoothstep(0.,1.,min(d.x,d.y))));
   }
   color+=vec3(.12,.42,.60)*pow(1.-z,4.);
   gl_FragColor=vec4(color,1.);
 }` })));
const cache=new Map(), pending=new Set(), missing=new Set();
window.reliefTile=(key,data)=>{
 tex.load(data,t=>{
   pending.delete(key);cache.set(key,t);draw();
   while(cache.size>10){
     let k=cache.keys().next().value;
     cache.get(k).dispose(); cache.delete(k);
   }
 });
};
function fetchTile(k){
 if(pending.has(k)||missing.has(k))return;
 pending.add(k);
 const js=document.createElement('script');
 js.src='tiles/'+k+'.js';js.onload=()=>js.remove();
 js.onerror=()=>{pending.delete(k);missing.add(k);js.remove();draw()};
 document.head.append(js);
}
function tiles(){
 const keys=[-1,-1,-1,-1];
 if(zoom>5){
   const x=Math.round((lon+180)/30),y=Math.round((90-lat)/30);
   for(const j of [y-1,y])for(const i of [x-1,x]){
     if(j<0||j>5)continue;
     const k=j*12+(i+12)%12,t=cache.get(k);
     if(!t){fetchTile(k);continue}
     cache.delete(k);cache.set(k,t);
     let slot=keys.indexOf(-1);keys[slot]=k;uniforms['tile'+slot].value=t;
   }
 }
 uniforms.keys.value.fromArray(keys);
 return keys.includes(Math.floor((lon+180)/30)+12*Math.min(5,Math.floor((90-lat)/30)));
}
function resize(r){
 const c=r.domElement,w=c.clientWidth,h=c.clientHeight;
 if(w!==c.width||h!==c.height)r.setSize(w,h,false);
}
const pins=regions.map(([name],i)=>{
 $('region').add(new Option(name,i));
 const pin=document.createElement('button');pin.textContent=name;
 pin.onclick=()=>choose(i);$('labels').append(pin);return pin;
});
const radius=()=>Math.min(globe.clientWidth,globe.clientHeight)*.415*zoom;
function draw(){
 resize(lens);
 const w=globe.width,h=globe.height,r=radius(),s=Math.sin(lat*rad),c=Math.cos(lat*rad);
 uniforms.center.value.set(lon*rad,lat*rad);uniforms.scale.value.set(w/(2*r),h/(2*r));
 uniforms.gridStep.value=grid?(zoom<2?15:zoom<8?5:zoom<36?1:.25):0;
 const ready=tiles();
 lens.render(scene,camera);
 pins.forEach((pin,i)=>{
   const [,x,y]=regions[i],d=(x-lon)*rad,m=Math.sin(y*rad),n=Math.cos(y*rad);
   const vx=w/2+r*n*Math.sin(d),vy=h/2-r*(c*m-s*n*Math.cos(d));
   pin.className='pin'+(i===selected?' active':'');
   pin.hidden=!ports||s*m+c*n*Math.cos(d)<.06||vx<0||vy<0||vx>w||vy>h;
   pin.style.left=vx+'px';pin.style.top=vy+'px';
 });
 $('res').textContent=zoom>5&&lon>-85&&lon<-75&&lat>5&&lat<13?'15″ Panama':ready?'60″ relief':zoom>5?'Overview fallback':'5′ overview';
 $('pos').textContent=Math.abs(lat).toFixed(2)+'°'+(lat<0?'S':'N')+'   '+Math.abs(lon).toFixed(2)+'°'+(lon<0?'W':'E')+'   /   '+zoom.toFixed(1)+'×';
}
function move(x,y,z){
 lon=wrap(x);lat=clamp(y,-90,90);zoom=clamp(z,1,100);draw();
}
function drag(canvas,fn){
 let last;
 canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);last=[e.clientX,e.clientY]};
 canvas.onpointermove=e=>{if(last){fn(e.clientX-last[0],e.clientY-last[1]);last=[e.clientX,e.clientY]}};
 canvas.onlostpointercapture=()=>last=null;
}
drag(globe,(x,y)=>move(lon-x/radius()/rad/Math.max(.08,Math.cos(lat*rad)),lat+y/radius()/rad,zoom));
globe.onwheel=e=>{e.preventDefault();move(lon,lat,zoom*Math.exp(-clamp(e.deltaY,-200,200)*.002))};
globe.ondblclick=e=>{
 const x=(e.offsetX-globe.width/2)/radius(),y=(globe.height/2-e.offsetY)/radius();
 if(x*x+y*y>1)return;
 const z=Math.sqrt(1-x*x-y*y),s=Math.sin(lat*rad),c=Math.cos(lat*rad);
 move(lon+Math.atan2(x,z*c-y*s)/rad,Math.asin(y*c+z*s)/rad,zoom*1.7);
};
$('locate').onclick=()=>{
 $('north').value=lat.toFixed(5);$('east').value=lon.toFixed(5);$('coords').showModal();
};
$('dismiss').onclick=()=>$('coords').close();
$('jump').onsubmit=e=>{
 e.preventDefault();move(+$('east').value,+$('north').value,Math.max(zoom,12));$('coords').close();
};
$('home').onclick=()=>move(-76,13,1);
$('plus').onclick=()=>move(lon,lat,zoom*1.8);
$('minus').onclick=()=>move(lon,lat,zoom/1.8);
$('grid').onclick=()=>{grid=$('grid').classList.toggle('on');draw()};
$('ports').onclick=()=>{ports=$('ports').classList.toggle('on');draw()};
$('focus').onclick=()=>choose(selected);
$('region').onchange=e=>choose(+e.target.value);
$('series').onchange=renderStats;
function renderStats(){
 const [,,,title,desc,,url,label]=regions[selected],i=$('series').selectedIndex;
 $('title').textContent=title;$('desc').textContent=desc;$('bars').replaceChildren();
 $('source').innerHTML='<a target="_blank" rel="noopener" href="'+url+'">'+label+' ↗</a> · Candidate classes only';
 const suez=selected===5;
 $('split').style.display=selected&&!suez?'none':'flex';
 if(selected&&!suez)return;
 const series=suez?[traffic.suez2024,traffic.suez2023]:[traffic.annual,traffic.panamax,traffic.neopanamax];
 const pairs=Object.entries(series[i]).sort((a,b)=>b[1]-a[1]);
 const total=pairs.reduce((s,p)=>s+p[1],0);
 for(const [k,v] of pairs.slice(0,5)){
   $('bars').insertAdjacentHTML('beforeend','<span>'+k+'</span><i style="width:'+100*v/pairs[0][1]+'%"></i><em>'+v.toLocaleString('en-US')+' · '+(100*v/total).toFixed(1)+'%</em>');
 }
 $('source').innerHTML='Top five of '+total.toLocaleString('en-US')+' transits · <a target="_blank" rel="noopener" href="'+(i&&!suez?traffic.lockSource:url)+'">'+(suez?'SCA · Table 3':i?'FY25 through Dec · large commercial':label)+' ↗</a>';
}
function choose(i){
 selected=i;$('region').value=i;const [,x,y,,,type]=regions[i];
 $('series').replaceChildren(...(i===5?['2024','2023']:['FY 2025 · all','Panamax · Dec YTD','Neopanamax · Dec YTD']).map(t=>new Option(t)));
 renderStats();show(type);move(x,y,i===0?24:13);
}


// GLB models are in metres, +X forward and +Y up after Blender's glTF export.
const fleet={
 container:['Container ship',290,32.2,'Panamax envelope','Thirteen rows across the widest bays. Aft bridge and tiered box stacks.'],
 tanker:['Product tanker',228,32.2,'Panamax envelope','Pipe runs, paired manifolds and an unobstructed tank deck.'],
 bulk:['Dry bulker',229,32.26,'Kamsarmax study','Seven hatch covers for grain, coal or ore. Loaded draft affects canal eligibility.'],
 tug:['Harbor tug',27.6,12.9,'Port services','Wide fender belt, towing winches and raised wheelhouse.']
};
for(const [k,v] of Object.entries(fleet))$('type').add(new Option(v[0],k));
const stage=new T.Scene(),eye=new T.PerspectiveCamera(32,1,.3,5000);
const renderer=new T.WebGLRenderer({canvas:$('ship'),alpha:true,antialias:true});
const sun=new T.DirectionalLight(0xffefd4,2.3);sun.position.set(3,6,4);
stage.add(sun,new T.HemisphereLight(0xdcedff,0xc0d1da,1.75));
stage.fog=new T.FogExp2(0xb6d5dc,.0008);
const boats={},loader=new GLTFLoader();
let boat,len,beam,az=.48,el=.29;
function show(id){
 $('type').value=id;
 const [,l,b,name,role]=fleet[id];len=l;beam=b;
 if(boat)stage.remove(boat);boat=boats[id];if(boat)stage.add(boat);
 $('size').textContent=name;$('dims').textContent=l+' × '+b+' m';$('role').textContent=role;
}
$('type').onchange=e=>show(e.target.value);
for(const k of Object.keys(fleet)){
 loader.parse(Uint8Array.from(atob(models[k]),c=>c.charCodeAt(0)).buffer,'',g=>{
   boats[k]=g.scene;if($('type').value===k)show(k);
 },e=>console.error(e));
}
drag($('ship'),(dx,dy)=>{az-=dx*.012;el=clamp(el+dy*.009,.08,1.44)});
const waves=Array.from({length:10},()=>new T.Vector4());
const water=new T.Mesh(new T.PlaneGeometry(1,1,220,160).rotateX(-Math.PI/2),new T.ShaderMaterial({
 uniforms:{wave:{value:waves}},
 vertexShader:`
 uniform vec4 wave[10];varying vec3 normalSea;varying vec3 pos;
 void main(){
   pos=(modelMatrix*vec4(position,1.)).xyz;
   vec2 slope=vec2(0.);
   for(int i=0;i<10;i++){
     vec4 w=wave[i];float a=dot(pos.xz,w.xy)+w.w;
     pos.y+=w.z*sin(a);slope+=w.z*cos(a)*w.xy;
   }
   normalSea=normalize(vec3(-slope.x,1.,-slope.y));
   gl_Position=projectionMatrix*viewMatrix*vec4(pos,1.);
 }`,
 fragmentShader:`
 varying vec3 normalSea;varying vec3 pos;
 void main(){
   vec3 n=normalize(normalSea),v=normalize(cameraPosition-pos);
   float f=pow(1.-max(dot(n,v),0.),4.);
   float shine=pow(max(0.,dot(reflect(-v,n),normalize(vec3(-.6,.35,-.8)))),90.);
   vec3 color=mix(vec3(.035,.235,.30),vec3(.58,.82,.87),min(1.,.12+f*.83+n.x*.4+n.z*.48));
   color+=.33*shine+.16*smoothstep(.17,.38,length(n.xz));
   gl_FragColor=vec4(color,1.);
 }`
}));
water.frustumCulled=false;stage.add(water);
// An invented 24-hour wind event. Step energy at six-minute intervals.
// Limited wind duration keeps the sea below its equilibrium target.
function squall(){
 const rows=[];
 let energy=.45**2;
 for(let i=0;i<240;i++){
   const wind=5+17*Math.exp(-(((i-94)/36)**2));
   const target=Math.min(8,.016*wind**2);
   if(i)energy+=(target**2-energy)*(1-Math.exp(-.1/(target**2>energy?2:6)));
   const windDir=40+95*i/239,background=1.15,period=4+1.6*Math.sqrt(energy);
   rows.push([windDir,wind,Math.sqrt(energy+background**2),period,windDir]);
 }
 return rows;
}
const synthetic=squall(),caption=$('caption').textContent;
let rows=weather;
$('mode').onchange=()=>{
 playback(false);hour=0;lastUi=-1;$('hour').value=0;
 rows=$('mode').selectedIndex?synthetic:weather;
 $('caption').textContent=rows===weather?caption:'Fictional 24 h forcing · Wind sea builds over hours and decays slowly. A separate 1.15 m swell persists from 115°T. Period and direction describe the wind sea.';
};
$('save').onclick=()=>{
 const area={schema:'trident.study-area.1',center_deg:{latitude:lat,longitude:lon},globeZoom:zoom,
 vesselStudy:$('type').value,weather:rows===weather?'NDBC-42058-20240120T0010Z':'synthetic-squall-v1',
 elapsedHours:hour*(rows===weather?1:.1),snapshot:sample(hour),fields:['wind_from_deg','wind_m_s','Hs_m','wave_period_s','wave_from_deg'],navigationChecked:false};
 const link=document.createElement('a');
 link.href=URL.createObjectURL(new Blob([JSON.stringify(area,null,2)],{type:'application/json'}));
 link.download='Trident-area.json';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),2000);
};
const angle=(a,b,t)=>(a+wrap(b-a)*t+360)%360;
function sample(h){
 const a=rows[Math.floor(h)],b=rows[Math.ceil(h)],t=h%1;
 return a.map((v,i)=>i===0||i===4?angle(v,b[i],t):i===2?Math.sqrt(v*v*(1-t)+b[i]*b[i]*t):v*(1-t)+b[i]*t);
}
const weights=[.11,.26,.57,.9,1,.79,.56,.39,.25];
const norm=Math.sqrt(weights.reduce((a,b)=>a+b*b,0));
function elevate(x,z){
 let y=0;
 for(const w of waves)y+=w.z*Math.sin(w.x*x+w.y*z+w.w);
 return y;
}
function sea(row,seconds,clock){
 const [,speed,hs,tp,dir]=row;
 const swell=rows===weather?0:1.15,k0=(2*Math.PI/12)**2/9.81;
 waves[9].set(-k0*Math.sin(115*rad),k0*Math.cos(115*rad),swell/Math.sqrt(8),-clock*2*Math.PI/12);
 const localHeight=Math.sqrt(Math.max(0,hs*hs-swell*swell));
 for(let j=0;j<9;j++){
   const theta=(dir+Math.sin(7*j)*22)*rad,omega=2*Math.PI/tp*(.64+j*.096);
   const k=omega*omega/9.81;
   // From bearing clockwise from north. North is -Z, east is +X.
   waves[j].set(-k*Math.sin(theta),k*Math.cos(theta),localHeight*weights[j]/(Math.sqrt(8)*norm),2.4*j-omega*seconds);
 }
 if(boat){
   const f=elevate(len*.4,0),b=elevate(-len*.4,0),r=elevate(0,.42*beam),l=elevate(0,-.42*beam);
   boat.position.y=(f+b+l+r+elevate(0,0))/5;
   boat.rotation.set(-Math.atan2(r-l,.84*beam)*.66,0,Math.atan2(f-b,len*.8));
 }
}
function plot(h){
 const c=$('plot'),ctx=c.getContext('2d');c.width=c.clientWidth;c.height=44;
 ctx.fillStyle='#183847';ctx.fillRect(0,0,c.width,44);
 ctx.beginPath();rows.forEach((v,i)=>ctx.lineTo(i/239*c.width,44-(rows===weather?8.5:6)*v[2]));
 ctx.strokeStyle='#74dcca';ctx.lineWidth=1.6;ctx.stroke();
 ctx.fillStyle='#ffca72';ctx.fillRect(Math.round(h/239*(c.width-2)),0,2,44);
}
let playing=false,hour=108,prev=0,lastUi=-1,seconds=0,clock=0;
function playback(on){playing=on;$('play').textContent=on?'Ⅱ Pause':'▶ Play'}
$('play').onclick=()=>{if(hour>=239)hour=0;playback(!playing)};
$('hour').oninput=e=>{hour=+e.target.value;playback(false)};
function frame(ms){
 requestAnimationFrame(frame);
 const dt=Math.min(.1,(ms-prev)/1000);
 if(dt<.03)return;prev=ms;
 if(playing){
   hour=Math.min(239,hour+dt*6);$('hour').value=hour;
   if(hour>=239)playback(false);
 }
 const row=sample(hour);
 // Integrate phase continuously even while the replay changes the period.
 seconds=(seconds+dt/row[3])%250;
 clock=(clock+dt)%120;
 sea(row,seconds*row[3],clock);
 if(lastUi!==hour){
   lastUi=hour;
   const stamp=new Date(Date.UTC(2024,0,20,0,10)+hour*3600000);
   $('stamp').textContent=rows===synthetic?'Wind event · +'+(hour/10).toFixed(1)+' h':stamp.toISOString().slice(0,16).replace('T',' ')+' UTC  ·  NOAA 42058';
   $('metrics').innerHTML=['Wind m/s','Hs m','Peak s','From °T'].map((k,i)=>'<div><small>'+k+'</small><b>'+row[i+1].toFixed([1,2,1,0][i])+'</b></div>').join('');
   plot(hour);
 }
 resize(renderer);
 eye.aspect=$('ship').width/$('ship').height;
 const distance=len*Math.max(len<40?1.85:.96,2.14/eye.aspect,2.15*Math.abs(Math.sin(az))*Math.sin(el)+.16);
 eye.position.set(distance*Math.cos(el)*Math.sin(az),(len<40?4.5:len*.061)+distance*Math.sin(el),distance*Math.cos(el)*Math.cos(az));
 eye.lookAt(0,len<40?4.5:len*.061,0);eye.updateProjectionMatrix();
 water.scale.set(6.2*len,1,6.2*len);
 renderer.render(stage,eye);
}
window.addEventListener('resize',()=>{draw();plot(hour)});
renderStats();show('container');draw();requestAnimationFrame(frame);
