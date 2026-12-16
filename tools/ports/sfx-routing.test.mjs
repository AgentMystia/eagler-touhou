import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {resolve} from 'node:path';
import {execFileSync} from 'node:child_process';
import {pathToFileURL} from 'node:url';
import {targets,inspectInputs,root} from './inputs.mjs';

function runSoundTests(cwd, file) {
 // A parent node --test sets this for its own workers. Inheriting it makes
 // the child runner skip every test while still exiting successfully.
 const env={...process.env};
 delete env.NODE_TEST_CONTEXT;
 const report=execFileSync(process.execPath,['--test','--test-reporter=tap',file],
  {cwd,env,windowsHide:true,encoding:'utf8'});
 assert.match(report,/^# pass [1-9]\d*$/m,`${file} did not run any sound tests`);
}

// Source/build wiring complements the shared service's rendered PCM tests.
const selected=process.env.EAGLER_PORT_CHECK_GAMES?JSON.parse(process.env.EAGLER_PORT_CHECK_GAMES):null;
for(const target of targets().filter(target=>(!selected||selected.includes(target.game))&&! ["th01","th02","th03","th04"].includes(target.game)))test(`${target.game} ${target.variant} compiles its SFX output route`,async()=>{
 const inputs=inspectInputs(target),owner=resolve(root,target.directory);
 if(target.game==='thsss'){
  // NativeAOT uses the SlimDX import bridge, not Emscripten.
  const source=name=>{
   const file=resolve(owner,'THSSS.Browser',name);
   assert(inputs.inputFiles.includes(file),`missing host input: ${name}`);
   return readFileSync(file,'utf8');
  };
  for(const name of ['GameHost.cs','JsAudioApi.cs','ThsssJs.cs'])
   assert(inputs.translationUnits.includes('THSSS.Browser/'+name));
  assert.match(source('GameHost.cs'),/AudioHost\.Api\s*=\s*new JsAudioApi\(/);
  assert.match(source('JsAudioApi.cs'),/ThsssJs\.AudioStart\(voice\)/);
  assert.match(source('ThsssJs.cs'),/thsss_audio_start\(voice\)/);
  assert.match(source('native/thsss-lib.js'),/thsss_audio_start:[^}]*\.audioStart\(voice\)/);
  assert.match(source('wwwroot/main.js'),/audioStart:\s*audioApi\.start/);
  assert.match(source('wwwroot/audio.js'),/start\(id\)\s*\{[^]*?arm\(voice\)/);
  runSoundTests(owner,'THSSS.Browser/tests/audio/background-bgm.test.mjs');
  return;
 }
 if(target.game==='th143'){
  const unit='cpp/core/BootRuntime.cpp';
  assert(inputs.translationUnits.includes(unit));
  const native=readFileSync(resolve(owner,unit),'utf8');
  for(const api of ['count','buffer','consume'])
   assert.match(native,new RegExp(`EMSCRIPTEN_KEEPALIVE [^\\n;{}]+ boot_sound_${api}\\(`));
  const main=readFileSync(resolve(owner,'web/main.js'),'utf8');
  assert.match(main,/new OriginalSoundEffects\(/);
  assert.match(main,/soundEffects\.consumeRuntime\(runtime\)/);
  const {OriginalSoundEffects,nativeSoundTable}=await import(pathToFileURL(resolve(owner,'web/sound-effects.mjs')));
  const events=[];
  const node=()=>({connect(){},disconnect(){},gain:{}});
  const context={state:'running',currentTime:0,destination:node(),createChannelMerger:node,createGain:node,
   createBuffer:()=>({duration:1,numberOfChannels:1,copyToChannel(){}}),
   createBufferSource:()=>({...node(),start(){events.push('play')},stop(){events.push('stop')}})};
  const wave={channelCount:1,frameCount:1,sampleRate:44100,channels:[new Float32Array([1])]};
  const effects=new OriginalSoundEffects(context,[[nativeSoundTable[0].file,wave]]);
  effects.consumeRuntime({_boot_sound_count:()=>2,_boot_sound_buffer:()=>4,
   HEAP32:Int32Array.of(0,1,0,0,100,2,0,0,100),_boot_sound_consume(){events.push('consume')}});
  assert.deepEqual(events,['play','stop','consume']);
  effects.dispose();
  return;
 }
 if(target.game==='th128' && target.variant==='multiplayer'){
  assert(inputs.translationUnits.includes('../th128/src/runtime/WorldExports.cpp'));
  const hooks=resolve(owner,'native/CoopSeats.inc');
  assert(inputs.inputFiles.includes(hooks));
  const native=readFileSync(hooks,'utf8'), stage=readFileSync(resolve(owner,'runtime/coop-stage.mjs'),'utf8');
  for(const endpoint of ['th128_coop_sound_count','th128_coop_sound_data']){
   assert(native.includes(endpoint));assert(stage.includes('_'+endpoint));
  }
  runSoundTests(owner,'tests/coop-sound.test.mjs');return;
 }
 if(target.game==='th128'){
  const native='src/runtime/WorldExports.cpp';
  assert(inputs.translationUnits.includes(native));
  const world=readFileSync(resolve(owner,native),'utf8'),play=readFileSync(resolve(owner,'site/play.mjs'),'utf8');
  for(const endpoint of ['th128_world_sound_begin_window','th128_world_sound_ack_window']){
   assert(world.includes(endpoint));assert(play.includes('_'+endpoint));
  }
  runSoundTests(owner,'tests/sound.test.mjs');return;
 }
 if(target.game==='th05'){
  assert(inputs.translationUnits.includes('portable/Platform.cpp'));
  const platform=readFileSync(resolve(owner,'portable/Platform.cpp'),'utf8');
  if(target.variant==='multiplayer'){
   assert(inputs.translationUnits.includes('portable/Netplay.cpp'));
   assert.match(platform,/void PlaySound\(int index\)\{if\(coop::QueueSound\(index\)\)return;EM_ASM\(\{Module\.eaglerAudio\?\.sound\(\$0\)/);
   const netplay=readFileSync(resolve(owner,'portable/Netplay.cpp'),'utf8');
   assert.match(netplay,/through=std::min\(Confirmed\(\),int\(nextFrame\)-1\)/);
   assert.match(netplay,/int\(it->first\)<=through/);
   assert.match(netplay,/if\(event.kind==0\)web::PlaySound\(event.index\)/);
   assert.match(netplay,/it=audio.erase\(it\)/);
  }else assert.match(platform,/void PlaySound\(int index\)\{EM_ASM\(\{Module\.eaglerAudio\?\.sound\(\$0\)/);
  const audio=readFileSync(resolve(owner,'web/audio.mjs'),'utf8');
  assert.match(audio,/sfx=createSfx\(ctx\(\),files\)/);assert.match(audio,/sound\(index\).*sfx\?\.trigger\(index\)/);
  assert.match(audio,/pump\(\)\{sfx\?\.pump\(\)/);return;
 }
 const routes=inputs.translationUnits.map(path=>resolve(owner,path))
  .map(path=>({path,source:readFileSync(path,'utf8')}))
  .filter(({source})=>source.includes('#include <eagler/audio/WebSfx.hpp>'));
 assert(routes.length,`${target.directory}: no shared SFX output in compiled sources`);
 assert(routes.some(({source})=>source.includes('web_sfx::upload(')&&source.includes('web_sfx::play(')),
  `${target.directory}: sound upload and playback must reach shared output`);
 if(target.recipe.kind==='node')for(const header of new Set(routes.flatMap(({source})=>[...source.matchAll(/#include <(eagler\/audio\/[^>]+)>/g)].map(match=>match[1]))))
  assert(inputs.inputFiles.includes(resolve(root,'common/include',header)),
   `${target.directory}: ${header} must participate in build identity`);
 else assert.match(readFileSync(resolve(owner,'CMakeLists.txt'),'utf8'),/EAGLER_COMMON_ROOT.*\/cmake\/EaglerCommon\.cmake/);
});
