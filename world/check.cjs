const assert=require('node:assert/strict'), path=require('path'), fs=require('fs');
const {pathToFileURL}=require('url');
const dir=path.resolve(process.argv[2]),pw=require(path.join(dir,'node_modules/playwright-core'));
const traffic=require('./traffic.json');
for(const [key,total] of [['annual',13404],['panamax',2204],['neopanamax',827],['suez2024',13213],['suez2023',26434]]){
 assert.equal(Object.values(traffic[key]).reduce((a,b)=>a+b,0),total);
}
const data=JSON.parse(fs.readFileSync(path.join(dir,'base.json')));
assert.equal(data.weather.length,240);
assert.equal(Math.max(...data.weather.map(a=>a[2])),4.76);
for(let k=0;k<72;k++)assert.ok(fs.readFileSync(path.join(__dirname,'tiles',k+'.js'),'utf8').startsWith('window.reliefTile('+k+','));
(async()=>{
 const browser=await pw.chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader']});
 try{
 const page=await browser.newPage({viewport:{width:1440,height:960}});
 const errors=[];
 page.on('pageerror',e=>errors.push(e.message));
 page.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,650))});
 page.setDefaultTimeout(9000);
 const url=pathToFileURL(path.join(__dirname,'Atlas.html')).href;
 async function shot(name){
   await page.waitForTimeout(600);
   await page.screenshot({path:path.join(dir,name+'.png')});
   if(name!=='phone')await page.locator('#ship').screenshot({path:path.join(dir,name+'-ship.png')});
 }
 await page.goto(url);
 await page.waitForTimeout(900);
 assert.deepEqual(errors,[]);
 await page.waitForSelector('#metrics b');
 await shot('earth');
 await page.click('#focus');
 await page.waitForFunction(()=>document.querySelector('#res').textContent.includes('15″'));
 await page.selectOption('#series',{index:1});
 assert.match(await page.innerText('#bars'),/543/);
 await page.selectOption('#series',{index:2});
 assert.match(await page.innerText('#bars'),/472/);
 await page.selectOption('#type','tanker');
 await shot('panama');
 await page.click('#play');await page.waitForTimeout(800);await page.click('#play');
 assert.ok(Number(await page.inputValue('#hour'))>108);
 await page.locator('#hour').press('End');
 await page.waitForFunction(()=>document.querySelector('#stamp').textContent.includes('01-29 23:10'));
 for(const i of [1,2,3,4,5,6,7]){
   await page.selectOption('#region',String(i));
   await page.waitForFunction(()=>document.querySelector('#res').textContent.includes('60″'));
   if(i===5){
     assert.match(await page.innerText('#bars'),/4,954/);
     await page.selectOption('#series',{index:1});
     assert.match(await page.innerText('#bars'),/8,435/);
   }
   if(i===1||i===7)await shot('port'+i);
 }
 await page.selectOption('#mode',{index:1});
 const samples=[];
 for(const n of [0,94,114,239]){
   await page.locator('#hour').evaluate((el,n)=>{el.value=n;el.dispatchEvent(new Event('input'))},n);
   const dl=page.waitForEvent('download');await page.click('#save');
   const draft=JSON.parse(fs.readFileSync(await (await dl).path(),'utf8'));
   assert.equal(draft.center_deg.latitude,-20.31);assert.equal(draft.navigationChecked,false);
   samples.push(draft.snapshot);
 }
 assert.ok(samples[2][1]<samples[1][1] && samples[2][2]>samples[1][2]);
 assert.ok(samples[3][2]>samples[0][2]);
 console.log('Wind and wave checks',samples.map(row=>[row[1],row[2]]));
 await page.click('#locate');await page.fill('#north','94');await page.fill('#east','180');
 await page.click('#jump button[type=submit]');assert.ok(await page.isVisible('#coords'));
 await page.fill('#north','-37.65');await page.click('#jump button[type=submit]');
 assert.match(await page.innerText('#pos'),/37.65°S.*180.00°W/);
 await page.waitForFunction(()=>document.querySelector('#res').textContent.includes('60″'));
 await page.click('#home');await page.click('#grid');await page.click('#ports');
 await page.mouse.move(420,400);await page.mouse.down();await page.mouse.move(180,410,{steps:5});await page.mouse.up();
 await page.mouse.wheel(0,-140);await page.waitForTimeout(450);
 assert.ok(!(await page.innerText('#pos')).includes('1.0×'));
 assert.deepEqual(errors,[]);
 await page.setViewportSize({width:390,height:840});
 await page.click('#home');await shot('phone');
 assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
 const fallback=path.join(dir,'fallback.html');fs.copyFileSync(path.join(__dirname,'Atlas.html'),fallback);
 await page.goto(pathToFileURL(fallback).href);
 await page.selectOption('#region','4');await page.waitForTimeout(800);
 assert.match(await page.innerText('#res'),/fallback/i);
 assert.deepEqual(errors.filter(x=>!x.includes('ERR_FILE_NOT_FOUND')),[]);
 console.log('Passed globe, all ports, lock totals, weather replay, responsive layout and missing tile fallback.');
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
