import assert from 'node:assert/strict';
import {test} from 'node:test';
import {createManagedTransport} from '../../../common/browser/managed-transport.mjs';

test('TH02 queues ICE recovery across signaling loss without replacing gameplay or retrying a revoked seat',t=>{
    t.mock.timers.enable({apis:['setTimeout']});
    const sockets=[],errors=[],inputs=[];
    class Socket {
        constructor(){this.readyState=1;this.sent=[];sockets.push(this);}
        receive(message){this.onmessage({data:JSON.stringify(message)});}
        send(text){this.sent.push(JSON.parse(text));}
        close(){this.readyState=3;}
    }
    class Peer {
        connectionState='connected';
        close(){this.connectionState='closed';this.onconnectionstatechange();}
    }
    const transport=createManagedTransport({
        netplayPlayer:1,netplayPlayerCount:2,netplayUrl:'ws://localhost/?run=1&member=guest',
    },['host','guest'],e=>errors.push(e.message),'TH02',{WebSocket:Socket,RTCPeerConnection:Peer});
    t.after(()=>transport.close());
    transport.connect();
    const signal=sockets[1],channel=transport.channelFor('host');
    signal.receive({type:'peers',peers:[]});
    const peer=transport.status.peers.get(0),pc=peer.pc;
    peer.rtc={readyState:'open',send:text=>inputs.push(text),close(){}};
    signal.receive({type:'route',mode:'rtc'});
    signal.onclose({code:1006});
    channel.send('before');
    pc.connectionState='failed';
    pc.onconnectionstatechange();
    pc.oniceconnectionstatechange();
    t.mock.timers.tick(1000);
    const next=sockets[2];
    next.onopen();
    next.receive({type:'peers',peers:[0]});
    assert.deepEqual(next.sent,[{type:'ice-restart-request',to:0}]);
    assert.equal(peer.pc,pc);
    pc.connectionState='connected';
    pc.onconnectionstatechange();
    t.mock.timers.tick(7000);
    channel.send('after');
    assert.deepEqual(inputs,['before','after']);
    assert.deepEqual(errors,[]);
    next.onclose({code:1008,reason:'seat revoked'});
    t.mock.timers.tick(7000);
    assert.deepEqual(errors,['seat revoked']);
    assert.equal(channel.readyState,'closed');
    assert.equal(sockets.length,3);
});
