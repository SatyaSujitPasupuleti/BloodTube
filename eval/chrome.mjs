// Launch one disposable Chrome profile. The DevTools pipe belongs only to this child.
import {spawn} from 'node:child_process';
import {mkdtempSync, appendFileSync, rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {setTimeout as wait} from 'node:timers/promises';
const [output,...cases]=process.argv.slice(2);
if(!output || !cases.length) throw Error('Specify a new output filename and resolutions');
const profile=mkdtempSync(join(tmpdir(),'bt-chrome-'));
const chrome=spawn('/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
 ['--remote-debugging-pipe','--user-data-dir='+profile,'--no-first-run','--no-default-browser-check','--disable-sync','--mute-audio','--window-size=1210,810','about:blank'],
 {stdio:['ignore','ignore','ignore','pipe','pipe']});
let seq=0, data='', sessionId;
const pending=new Map();
chrome.stdio[4].setEncoding('utf8').on('data',chunk=>{
 data+=chunk;
 while(data.includes('\0')){
  const i=data.indexOf('\0'),msg=JSON.parse(data.slice(0,i));data=data.slice(i+1);
  pending.get(msg.id)?.(msg);pending.delete(msg.id);
 }
});
function call(method,params={}){
 return new Promise((resolve,reject)=>{
  const id=++seq, timer=setTimeout(()=>reject(Error(method+' timed out')),15000);
  pending.set(id,m=>{clearTimeout(timer);m.error?reject(Error(m.error.message)):resolve(m.result)});
  chrome.stdio[3].write(JSON.stringify({id,method,params,sessionId})+'\0');
 });
}
async function read(expression){
 const r=await call('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});
 if(r.exceptionDetails)throw Error(r.exceptionDetails.text);
 return r.result.value;
}
const state=()=>read(`(()=>{const v=document.querySelector('video'),p=document.querySelector('#movie_player');
 if(!v||!p)return {};
 const q=v.getVideoPlaybackQuality(),stats=p.getStatsForNerds?.()||{};
 return {width:v.videoWidth,height:v.videoHeight,time:v.currentTime,paused:v.paused,ad:p.classList.contains('ad-showing'),frames:q.totalVideoFrames,drops:q.droppedVideoFrames,codec:stats.codecs,quality:p.getPlaybackQuality?.(),visible:!document.hidden}})()`);
async function until(test){
 for(let n=0;n<50;n++){if(await test())return;await wait(1000)}
 throw Error('No verified playback '+JSON.stringify(await state()));
}
try {
 const target=(await call('Target.getTargets')).targetInfos.find(t=>t.type==='page');
 sessionId=(await call('Target.attachToTarget',{targetId:target.targetId,flatten:true})).sessionId;
 await call('Page.navigate',{url:'https://www.youtube.com/watch?v=aqz-KE-bpKQ'});
 await wait(4000);
 await until(async()=>{const s=await state();if(s.paused)await read('document.querySelector("video").muted=true;document.querySelector("video").play()');return s.height&&!s.ad});
 for(const label of cases){
  const h=Number(label),quality=h===360?'medium':'hd'+label;
  await read(`(()=>{const p=document.querySelector('#movie_player');p.setPlaybackQualityRange('${quality}','${quality}');p.seekTo(10,true);p.playVideo()})()`);
  await until(async()=>{const s=await state();return s.visible&&s.height===h&&!s.paused&&!s.ad});
  await wait(8000);
  const start=await state();
  console.log('Measuring',start);
  const sampler=spawn('python3',['eval/sample.py','chrome',label,'--pid',String(chrome.pid),'--seconds','15','--top','--output','/dev/null'],{stdio:['ignore','pipe','inherit']});
  let row='';sampler.stdout.on('data',chunk=>row+=chunk);
  let uninterrupted=true;
  const poll=setInterval(async()=>{
   try {
    const s=await state();
    if(s.height!==h || !s.visible || s.ad || s.paused)uninterrupted=false;
   } catch {uninterrupted=false}
  },1000);
  const status=await new Promise(resolve=>sampler.on('close',resolve));
  clearInterval(poll);
  if(status)throw Error('sampler failed');
  const end=await state();
  const passed=uninterrupted&&[start,end].every(s=>s.height===h&&s.visible&&!s.ad&&!s.paused)&&end.time-start.time>=14&&end.frames>start.frames;
  const result={...JSON.parse(row),start,end,uninterrupted,passed};
  console.log(result);appendFileSync(output,JSON.stringify(result)+'\n');
  if(!passed)process.exitCode=1;
 }
} finally {
 chrome.kill('SIGTERM');
 if(chrome.exitCode===null)await Promise.race([new Promise(r=>chrome.once('exit',r)),wait(3000)]);
 if(chrome.exitCode!==null)rmSync(profile,{recursive:true,force:true});
}
