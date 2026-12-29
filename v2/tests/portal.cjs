// Run the actual embedded browser script with a mock local web server.
const fs=require('node:fs'), vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(__dirname+'/../Deluxe/Portal.h','utf8');
const elements={};
for(const [,id] of html.matchAll(/ id=(\w+)/g))elements[id]={value:'1'};
let readings=[[0,0],[2000,2100],[3000,3100]],last;
const context={document:{getElementById:id=>elements[id]},URLSearchParams,FormData,
 confirm:()=>true,setInterval:()=>{},fetch:async(url,args)=>{
   last={url,args};return {ok:true,text:async()=>'ok',json:async()=>readings.shift()||[1,2,3,4,0,88]};
 }};
const code=html.split('<script>')[1].split('</script>')[0].replaceAll('@PATH@','/key/').replaceAll('@MODE@','0');
async function test(){
 vm.runInNewContext(code,{...context});
 await new Promise(r=>setImmediate(r));
 elements.mode.value='1';await elements.mode.onchange();
 assert.equal(last.url,'/key/mode');assert.equal(last.args.body.toString(),'jr=1');
 readings=[[0,0],[2000,2100],[3000,3100]];
 for(let i=0;i<3;i++)await elements.take.onclick();
 assert.equal(elements.save.disabled,false);
 await elements.save.onclick();
 assert.equal(last.url,'/key/save');
 assert.equal(last.args.body.toString(),'0=0&1=2000&2=3000&3=0&4=2100&5=3100&6=1');
 elements.image.files=[{name:'wrong.bin',size:1966081}];elements.upload.onclick();
 assert.equal(last.url,'/key/save');
 // Saving initiates a reboot. Simulate the next portal session.
 vm.runInNewContext(code,{...context});
 await new Promise(r=>setImmediate(r));
 await elements.detect.onclick();await new Promise(r=>setImmediate(r));
 assert.equal(last.url,'/key/detect');
 console.log('Portal preview, sample order, save payload and oversized file guard passed');
}
test().catch(e=>{console.error(e);process.exitCode=1});
