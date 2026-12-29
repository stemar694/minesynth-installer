// Exercise the complete shared controller over the Swift event/method contract.
// This is a mock bridge. No Apple MIDI or iOS runtime is present here.
const assert=require("assert");
const fs=require("fs");
const {CoreMidi}=require("../build/transport.cjs");
const {Controller}=require("../build/protocol.cjs");
const {FakeFM1,FakeDock,logicalImage}=require("../build/mock.cjs");
const raw=new Uint8Array(fs.readFileSync("build/MineSynth-0.10.0.fwsc"));
if (!global.crypto) global.crypto={subtle:{digest:async(_,b)=>require("crypto").createHash("sha256").update(b).digest()}};
const dev=new FakeFM1(logicalImage(raw),"FM-1_921","FM-1_998");
const dock=new FakeDock({banks:[],info:{version:"0.10.0",build:"fixture"}});
const reply=dock.reply;
dock.reply=(cmd,seq,bytes)=>{
  if (cmd===3) bytes[2]=0; // the upstream fixture reports SMK-37 by default
  reply(cmd,seq,bytes);
};
const callbacks={};
const receive=({data})=>{
  for(let i=0;i<data.length;i+=9) callbacks.message({bytes:Array.from(data.slice(i,i+9))});
};
dock.input.addEventListener("midimessage",receive);
const plugin={
  addListener:async(k,f)=>{callbacks[k]=f;return {remove:async()=>delete callbacks[k]};},
  list:async()=>({ports:[{...dev.input,direction:"in",usb:true},{...dev.output,direction:"out",usb:true}]}),
  open:async({input,output})=>{
    assert.strictEqual(input,dev.input.id);
    assert.strictEqual(output,dev.output.id);
    dev.input.onmidimessage=receive;
  },
  send:async({bytes})=>bytes[1]===125 ? dock.output.send(bytes) : dev.output.send(bytes),
  close:async()=>{}
};
(async()=>{
  const steps=new Set();
  const controller=new Controller(new CoreMidi(plugin),raw,k=>steps.add(k));
  await controller.connect();
  assert.strictEqual(dev.upgrades,0);
  assert.strictEqual(await controller.install(async()=>true),"verified");
  assert.deepStrictEqual([...steps],["stage","loader","write","restart"]);
  assert.strictEqual(dev.bad,0);
  assert.strictEqual(dev.upgrades,2);
  assert.strictEqual(controller.info.version,"0.10.0");
  await controller.disconnect();
  console.log("Simulated native bridge and Dock version verification passed");
})().catch(e=>{console.error(e);process.exitCode=1;});
