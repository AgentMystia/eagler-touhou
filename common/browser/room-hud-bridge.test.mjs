import {test} from 'node:test';
import assert from 'node:assert/strict';
import {createRoomHudBridge} from './room-hud-bridge.mjs';

class Socket extends EventTarget {
  static OPEN = 1;
  readyState = 1;
  sent = [];
  send(data) { this.sent.push(JSON.parse(data)); }
  receive(row) { this.dispatchEvent(new MessageEvent('message',{data:JSON.stringify(row)})); }
}

function roomFixture(t) {
  const original = globalThis.WebSocket;
  globalThis.WebSocket = Socket;
  globalThis.document = {documentElement:{lang:'zh'}};
  t.after(()=>{
    globalThis.WebSocket = original;
    delete globalThis.document;
    delete globalThis.__eaglerPeerTransport;
  });
  const names = [], routes = [], messages = [];
  const heap = new Uint8Array(4096);
  const text = (index,len) => new TextDecoder().decode(heap.subarray(index,index+len));
  const module = {
    FS:{analyzePath:()=>({exists:true})},
    HEAPU8:heap,
    _eagler_room_hud_buffer:()=>0,
    _eagler_room_hud_open:versus=>assert.equal(versus,1),
    _eagler_room_hud_begin:()=>{messages.length=0;},
    _eagler_room_hud_name:(seat,index,len)=>{names[seat]=text(index,len);},
    _eagler_room_hud_peer:(seat,index,len,rtt)=>routes.push([seat,text(index,len),rtt]),
    _eagler_room_hud_message:(a,b,c,d)=>messages.push([text(a,b),text(c,d)]),
    _eagler_room_hud_input:()=>0,
    _eagler_room_hud_return_requested:()=>0,
    _eagler_room_hud_commit(){},
    _eagler_room_hud_favorite(){},
    _eagler_room_hud_close(){},
  };
  const hud = createRoomHudBridge({module,versus:true});
  t.after(()=>hud.close());
  const enter = (serial,seats=[{clientId:'a',name:'本地'},{clientId:'b',name:'对手'},null])=>{
    const socket=hud.openRoomSocket('ws://localhost/?room=ROOM&lobby=a',serial);
    socket.receive({type:'state',room:{startSerial:serial,seats}});
    assert.equal(hud.active,false);
    socket.receive({type:'room-handoff-result',ok:true,serial,owner:'game'});
    assert.equal(hud.active,true);
    return socket;
  };
  return {enter,hud,module,names,routes,messages,text};
}

test('the game observes its own room, drops old actions and discards a late path sample',async t=>{
  const {enter,hud,module,names,routes,messages}=roomFixture(t);
  const first=enter(7);
  assert.deepEqual(names,['本地','对手']);
  const send=module.sendRoomHudChat;
  send(7,1,'未登录');
  assert.deepEqual(first.sent,[]);
  first.receive({type:'chat-status',registered:true,authorId:'local'});
  send(7,1,'  发送测试  ');
  assert.deepEqual(first.sent,[{type:'free-chat',serial:7,text:'发送测试'}]);
  assert.deepEqual(messages,[]);
  first.receive({type:'free-chat',room:'ROOM',serial:7,name:'本地',seat:0,
    clientId:'a',authorId:'local',messageId:1,text:'发送测试'});
  assert.deepEqual(messages,[['本地','发送测试']]);
  let complete;
  const transport=globalThis.__eaglerPeerTransport={
    playerCount:2,localPlayer:0,route:'rtc',peers:new Map([[1,{pc:{}}]]),
    selectedCandidateSummary:()=>new Promise(resolve=>{complete=resolve;}),
  };
  hud.frame();
  const next=enter(8);
  send(7,0,'nice');
  module.sendRoomHudChat(7,0,'nice');
  assert.deepEqual(next.sent,[]);
  assert.equal(first.sent.length,1);
  first.dispatchEvent(new Event('close'));
  complete({path:'direct',rtt:99});
  await new Promise(resolve=>setImmediate(resolve));
  assert.deepEqual(routes,[]);
  transport.selectedCandidateSummary=async()=>({path:'direct',rtt:8});
  hud.frame();
  await new Promise(resolve=>setImmediate(resolve));
  assert.deepEqual(routes,[[1,'direct',8]]);
  next.receive({type:'state',room:{startSerial:9,seats:[]}});
  assert.equal(hud.active,false);
  assert.equal(module.sendRoomHudChat,undefined);
});

test('late RTC stats cannot overwrite a newer sample of the same seat or block another seat', async t=>{
  const {enter,hud,module,names,routes,text}=roomFixture(t);
  module._eagler_room_hud_peer=(seat,index,len,rtt,variation,loss)=>
    routes.push([seat,text(index,len),rtt,variation,loss]);
  enter(9,[{clientId:'b',name:'左'},{clientId:'a',name:'本地'},{clientId:'c',name:'右'}]);
  assert.deepEqual(names,['左','本地','右']);
  let now=0;
  t.mock.method(performance,'now',()=>now);
  const pending=[[],[],[]];
  const transport=globalThis.__eaglerPeerTransport={
    playerCount:3,localPlayer:1,route:'rtc',
    peers:new Map([0,2].map(seat=>[seat,{pc:{seat},adaptive:{
      activeProbeLossPermille:()=>seat*10,activeRelayMode:()=>'turn',
    }}])),
    selectedCandidateSummary:pc=>new Promise(resolve=>pending[pc.seat].push(resolve)),
  };
  const flush=()=>new Promise(resolve=>setImmediate(resolve));
  hud.frame();
  now+=1000;
  hud.frame();
  pending[0][1]({path:'direct',pairId:'new',rtt:16});
  pending[2][0]({path:'direct',pairId:'right',rtt:39});
  await flush();
  pending[0][0]({path:'turn',pairId:'old',rtt:242});
  pending[2][1]({path:'direct',pairId:'right',rtt:45});
  await flush();
  assert.deepEqual(routes,[[0,'direct',16,-1,0],[2,'direct',39,-1,20],[2,'direct',45,-1,20]]);
  now+=1000;
  hud.frame();
  transport.route='relay';
  pending[0][2]({path:'direct',pairId:'new',rtt:17});
  pending[2][2]({path:'direct',pairId:'right',rtt:50});
  await flush();
  assert.equal(routes.length,3);
  transport.route='rtc';
  for (const disconnected of [true,false]) {
    transport.disconnected=disconnected;
    now+=1000;
    hud.frame();
    pending[0].at(-1)({path:'direct',pairId:'new',rtt:17});
    pending[2].at(-1)({path:'direct',pairId:'right',rtt:50});
    await flush();
  }
  assert.deepEqual(routes.slice(3),[
    [0,'重连中',-1,-1,-1],[2,'重连中',-1,-1,-1],
    [0,'direct',17,-1,0],[2,'direct',50,-1,20],
  ]);
});
