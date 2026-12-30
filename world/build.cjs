// npm dependencies are installed in the external data directory.
const fs=require('fs'),path=require('path');
const dir=path.resolve(process.argv[2]);
const deps=path.join(dir,'node_modules');
const esbuild=require(path.join(deps,'esbuild'));
const assets=JSON.parse(fs.readFileSync(path.join(dir,'base.json'),'utf8'));
assets.models={};
for(const id of ['container','tanker','bulk','tug']){
  assets.models[id]=fs.readFileSync(path.join(__dirname,id+'.glb')).toString('base64');
}
const {outputFiles}=esbuild.buildSync({entryPoints:[path.join(__dirname,'atlas.js')],
 bundle:true,write:false,minify:true,nodePaths:[deps],format:'iife',target:'es2021'});
const license=fs.readFileSync(path.join(deps,'three/LICENSE'),'utf8');
const shell=fs.readFileSync(path.join(__dirname,'shell.html'),'utf8');
const source='/*! '+license+' */\nconst ASSETS='+JSON.stringify(assets)+';\n'+outputFiles[0].text;
fs.writeFileSync(path.join(__dirname,'Atlas.html'),shell.replace('/*BUNDLE*/',()=>source.replaceAll('</script','<\\/script')));
