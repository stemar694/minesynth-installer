const assert=require("assert");
const {assemble,CoreMidi}=require("../build/transport.cjs");
const frames=[];
const feed=assemble(f=>frames.push([...f]));
feed([0x90,0xf0,1,0xf8]); feed([2,0xf7,0xf0,3,0xf7]);
feed([0xf0,1,0x90,0xf7]); feed([0xf0,...new Array(17000).fill(0),0xf7]);
assert.deepStrictEqual(frames,[[240,1,2,247],[240,3,247]]);
(async()=>{
  const callbacks={};
  const midi=new CoreMidi({
    list:async()=>({ports:[{usb:true},{usb:false}]}),
    addListener:async(k,f)=>{callbacks[k]=f;return {remove:async()=>delete callbacks[k]};},
    open:async()=>{},close:async()=>{},send:async({bytes})=>callbacks.message({bytes})
  });
  await midi.requestAccess();
  assert.strictEqual((await midi.enumerate()).length,1);
  let updates=0;
  const off=midi.onChange(()=>updates++);
  callbacks.ports();off();callbacks.ports();
  assert.strictEqual(updates,1);
  await midi.open("1","2",feed);
  await midi.send(Uint8Array.of(240,9,247));
  assert.deepStrictEqual(frames.pop(),[240,9,247]);
  await midi.close();
  assert(!callbacks.message);
  console.log("SysEx framing and native bridge contract passed");
})().catch(e=>{console.error(e);process.exitCode=1;});
