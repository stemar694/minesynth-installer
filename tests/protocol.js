const assert=require("assert");
const fs=require("fs");
const {FakeFM1,FakeDock,logicalImage}=require("../build/mock.cjs");
const {Controller,release,transfer}=require("../build/protocol.cjs");
const raw=new Uint8Array(fs.readFileSync("build/MineSynth-0.10.0.fwsc"));
const digest=require("crypto").createHash("sha256").update(raw).digest("hex");
assert.strictEqual(release.sha256,digest);
if (!global.crypto) global.crypto={subtle:{digest:async(_,b)=>require("crypto").createHash("sha256").update(b).digest()}};
const dev=new FakeFM1(logicalImage(raw),"FM-1_921","FM-1_998");
const dock=new FakeDock({banks:[{name:"CS-1",idx:0,data:new Uint8Array([5,1,2])}]});
let deliver;
dock.input.addEventListener("midimessage",evt=>deliver(evt.data));
const ports=[{name:"FM-1",id:"a",direction:"in"},{name:"FM-1",id:"b",direction:"out"}];
const midi={
  requestAccess:async()=>{},enumerate:async()=>ports,
  onChange:f=>{midi.changed=f;return ()=>{};},
  open:async(i,o,f)=>{deliver=f;dev.input.onmidimessage=e=>f(e.data);},
  send:async bytes=>bytes[1]===125 ? dock.output.send(bytes) : dev.output.send(bytes),
  close:async()=>{}
};
(async()=>{
  const ctl=new Controller(midi,raw,()=>{});
  ports.push(ports[0]);
  await assert.rejects(ctl.connect(),/Multiple/);
  ports.pop();
  dock.info={version:"0.10.0",build:"mock"};
  await assert.rejects(ctl.connect(),/board/);
  dock.info=null;
  await ctl.connect();
  ctl.banks={slots:9};
  const exportFile=await ctl.backup();
  const bad=exportFile.slice();bad[bad.length-1]^=1;
  await assert.rejects(ctl.restore(bad,async()=>true),/damaged/);
  dock.banks[0].data[0]=6;
  assert.strictEqual(await ctl.restore(exportFile,async()=>false),false);
  assert.strictEqual(dock.banks[0].data[0],6);
  assert(await ctl.restore(exportFile,async()=>true));
  assert.strictEqual(dock.banks[0].data[0],5);
  await assert.rejects(ctl.install(async()=>{dev.identity="FM-1_015";return true;}),/changed/);
  assert.strictEqual(dev.upgrades,0);
  ports.pop();midi.changed();
  await assert.rejects(ctl.recheck(),/changed/);
  await ctl.disconnect();
  ports.push({name:"FM-1",id:"b",direction:"out"});
  dev.identity="ota-FM-1_015";
  await assert.rejects(ctl.connect(),/Unsupported/);
  dev.identity="ota-FM-1_900";
  await ctl.connect();
  assert.strictEqual(await ctl.install(async()=>false),false);
  assert.strictEqual(dev.upgrades,0);
  await ctl.disconnect();
  // Force a request past the image and ensure the host never sends its bytes.
  const tiny=new FakeFM1(new Uint8Array(32),"FM-1_921","FM-1_998");
  const inbox=[];
  tiny.input.onmidimessage=e=>inbox.push(e.data);
  const channel={send:b=>tiny.output.send(b),read:async()=>{
    for (let i=0;i<100 && !inbox.length;i++) await new Promise(r=>setTimeout(r,5));
    return inbox.shift();
  }};
  await assert.rejects(transfer(channel,tiny.image,false,()=>{}),/Invalid firmware request/);
  assert.strictEqual(tiny.served,0);
  console.log("Loader rejection, cancelled recovery and invalid request passed");
  console.log("Ambiguity, board, device swap, disconnect and preset round trip passed");
})().catch(e=>{console.error(e);process.exitCode=1;});
