// Rebuild from the project's verified NDBC archive and the atlas's actual JS.
const fs=require('node:fs'), path=require('node:path'), vm=require('node:vm');
const world=path.join(__dirname,'../world'), name='42058h2024.txt.gz';
const archive=fs.readFileSync(path.join(process.argv[2],name));
const digest=require('node:crypto').createHash('sha256').update(archive).digest('hex');
if(digest!==require('../world/sources.json').files[name][1])throw Error('Unexpected NDBC archive');
const buoy=require('node:zlib').gunzipSync(archive).toString().split('\n')
 .filter(s=>s.startsWith('2024 01 2')).map(s=>s.trim().split(/\s+/)).filter(r=>r[4]==='10')
 .map((r,i)=>{
    if((+r[2]-20)*24+(+r[3])!==i)throw Error('Observation gap');
    return [5,6,8,9,11].map(j=>+r[j]);
 });
const js=fs.readFileSync(path.join(world,'atlas.js'),'utf8');
const cut=(start,end)=>js.slice(js.indexOf(start),js.indexOf(end,js.indexOf(start)));
const api=vm.runInNewContext([cut('const wrap=', '\n'),cut('function squall()', 'const synthetic='),
 cut('const angle=', 'const weights='),'let rows; ({squall, read:(r,h)=>{rows=r;return sample(h)}})'].join('\n'));
const expected=[];
for(const series of [buoy,api.squall()]){
 if(series.length!==240)throw Error('Wrong duration');
 for(let i=0;i<=478;i++)expected.push(api.read(series,i/2));
}
function write(file,rows){
 const data=rows.map(r=>r.map(v=>v.toFixed(9)).join(',')).join('\n')+'\n';
 fs.writeFileSync(path.join(__dirname,'Content',file),data);
 console.log(file,rows.length,require('node:crypto').createHash('sha1').update(data).digest('hex'));
}
write('Buoy42058.csv',buoy);
write('WeatherReference.csv',expected);
