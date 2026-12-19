// Run after test.sh and tools/make_reader.py. No physical MIDI devices.
import assert from "node:assert/strict";
import fs from "node:fs";
import {pathToFileURL} from "node:url";
import {resolve} from "node:path";
const builder=resolve(process.env.OPEN_FIELD || "vendor/open-field", "builder");
const door=await import(pathToFileURL(resolve(builder, "door.mjs")));
const base=JSON.parse(fs.readFileSync(resolve(builder, "base-pack.json"), "utf8"));
const {chromium}=await import(process.env.PLAYWRIGHT_CORE || "playwright-core");
const encoder=new TextEncoder();
const bytes=s=>encoder.encode(s);
const current=fs.readFileSync("build/diagnostics-fixture.txt","utf8");
const fixture=current.replaceAll("TW18 ","TW17 ").replaceAll("[18]","[17]").replace(/ (?:1|6) 180015 END/g," END");
const [particles,snare]=fixture.trimEnd().split("\n");
const mk=(stamp,text)=>({name:"log_2026-12-13_"+stamp+"_0.txt",data:bytes(text)});
const older=mk("09.00.00",particles.replace("M4456448 TW17 19 ","M65536 TW17 17 ")+"\n");
const begin=mk("10.00.00","unrelated private information\n".repeat(200)+particles+"\n"+snare+"\n");
const next=mk("10.05.00","I disk_log[12]: log file logs/log_2026-12-13_10.05.00_0.txt\n"+
    particles.replace("19 7 2","19 21 3")+"\n");
const files=[next,begin,older];
const zip=door.logsZip(files);
// Clock moved back: 12 archived files have names later than the active start.
const stale=Array.from({length:12},(_,i)=>({name:"log_2026-12-24_05."+String(40-i)+".00_0.txt",data:older.data}));
const directory=[...stale,...files];
let lists=0;
const le=n=>[n&255,n>>>8&255,n>>>16&255,n>>>24&255];
const seen=[];
const browser=await chromium.launch({executablePath:process.env.CHROME,headless:true,args:["--disable-gpu","--disable-brave-update"]});
try{
    const p=await browser.newPage({viewport:{width:1120,height:830},offline:true});
    p.setDefaultTimeout(5500);
    const errors=[];
    p.on("pageerror",e=>{errors.push(e.message);console.error(e.message);});
    await p.exposeFunction("emulate",raw=>{
        const command=raw[4], number=raw[5];
        const data=door.unpack(Uint8Array.from(raw.slice(6,-1))).bytes;
        seen.push(command);
        let payload;
        if(command===door.CMD.hello) {
            const rel=new Uint8Array(16);
            rel.set(bytes(base.release));
            payload=[3,1,base.version&255,base.version>>>8,...rel,...le(0x1AEB34D1),...le(131072),...le(114681),...le(128),...le(16384),8,0,0,0,...le(16384),...le(4194304),...le(8388608),32,0,10,0,32,0,220,5,0,0,0,0,2,0,128,0,...le(16777216),...le(33554432),39,4,0,0];
        }else if(command===door.CMD.logs){
            const start=data[0], entries=directory.slice(start,start+8);
            if(!start) ++lists;
            payload=[directory.length,0,start,entries.length,...entries.flatMap(f=>[...le(f.data.length-(lists===1&&f===next?10:0)),f.name.length,...bytes(f.name)])];
        }else if(command===door.CMD.logread){
            const view=new DataView(data.buffer,data.byteOffset,data.byteLength);
            const offset=view.getUint32(0,true),len=view.getUint16(4,true);
            const name=new TextDecoder().decode(data.slice(6));
            const file=files.find(f=>f.name===name);
            assert(file && file!==older);
            payload=[...le(file.data.length),...le(offset),...file.data.slice(offset,offset+len)];
        }else throw Error("Unexpected USB command "+command);
        return [240,125,79,70,command|64,number,0,...door.pack(Uint8Array.from(payload)),247];
    });
    await p.addInitScript(()=>{
        window.closes=0;
        const input={name:"OP-1 Field",state:"connected",open:async()=>{},close:async()=>{window.closes++}};
        const output={...input,send:m=>window.emulate([...m]).then(r=>input.onmidimessage({data:Uint8Array.from(r)}))};
        Object.defineProperty(navigator,"requestMIDIAccess",{value:async options=>{
            if(!options.sysex)throw Error("SysEx missing");
            return {inputs:new Map([["in",input]]),outputs:new Map([["out",output]])};
        }});
    });
    await p.goto(pathToFileURL(process.cwd()+"/build/v18/Twine24-Report.html").href);
    const save=async (action,version=17)=>{
        const [dl]=await Promise.all([p.waitForEvent("download"),action()]);
        assert.equal(dl.suggestedFilename(),"twine24-v"+version+"-results.txt");
        return fs.readFileSync(await dl.path(),"utf8");
    };
    for(const width of [390,1120]){
        await p.setViewportSize({width,height:830});
        assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
        await p.screenshot({path:"build/reader-"+width+".png",fullPage:true});
    }
    const usb=await save(()=>p.click("#read"));
    assert.equal(await p.evaluate(()=>window.closes),2);
    assert.deepEqual([...new Set(seen)],[0x20,0x2b,0x2c]);
    assert(seen.length>=6 && lists===2);
    assert(usb.includes("19  Particles") && usb.includes("23  Snare drum") && !usb.includes("17  Swarm"));
    assert(usb.includes("Starts 3 / Voice renders 21") && usb.includes("Total peak 180015 / Voices 6 / Attacking 1 / Held 2 / Releasing 3"));
    assert(usb.includes("Tune -24") && usb.includes("Tune 0") && !usb.includes("private") && !usb.includes("log_20"));
    await p.screenshot({path:"build/reader-result.png",fullPage:true});
    const put=(b,name="input.zip")=>p.setInputFiles("#file",{name,mimeType:"application/octet-stream",buffer:Buffer.from(b)});
    assert.equal(await save(()=>put(zip.bytes)),usb);
    const last=await save(()=>put(bytes(fixture.replaceAll("TW17 ","TW12 ").replaceAll("[17]","[12]")),"v12.txt"),12);
    assert(last.includes("v12") && !last.includes("Attention:"));
    // Exercise warning decoding without exhausting Chromium’s automatic
    // download limit. USB, ZIP, file and all four versions use save() above/below.
    const summarize=text=>p.evaluate(raw=>reportText(readSession({
        parts:[new TextEncoder().encode(raw)],source:"file"
    })),text);
    // Whole-unit averages and peaks come from the latest complete
    // usage line only. Never include raw pack names or other log text.
    const sampleUsage="usage: unit 372/716 packs 146 held 25421 free 223100 off 0 of 6; 'private' sound 22/91";
    const logged=await summarize([fixture,sampleUsage,sampleUsage.replace("372/716","212/599"),
        "usage: unit 144/984 packs 123 held 2",sampleUsage.replace("372/716","2222/777")].join("\n"));
    assert(logged.includes("Average 21.2%") && logged.includes("Peak 59.9%") && logged.includes("14.6% for all packs"));
    assert(!logged.includes("private") && !logged.includes("71.6%") && !logged.includes("98.4%"));
    assert(!(await summarize(fixture)).includes("Whole Field audio"));
    assert((await summarize(fixture+"\n"+sampleUsage.replace("/716","/1057"))).includes("Peak 105.7%"));
    await assert.rejects(summarize(sampleUsage));
    const stopped=await summarize(fixture.replaceAll("M4456448 ", "M21233664 "));
    assert(stopped.includes("showed Twine24 switched off") && !stopped.includes("Missing models"));
    const over="engine: 'twine24' is switched off until the next start: the sound ran out of time and it grew or took the most, 250000 cycles a block in the blocks over, 155000 before";
    for (const id of [20,21]) {
        const line=current.split("\n")[0].replace("M4456448 TW18 19 ","M"+(1<<(id-1))+" TW18 "+id+" ")
            .replace("40 40 50 0 0 24 75","40 40 71 0 0 24 75");
        const summary=await summarize(line+"\n");
        assert(summary.includes("Damp 29 (Morph 71)"));
        assert(summary.includes("Damp 50 (Morph 50)"));
    }
    const slots=await summarize(fs.readFileSync("build/diagnostics-slots.txt","utf8"));
    assert(slots.includes("Maximum simultaneous voices 18") && slots.includes("6+v 144000"));
    assert(slots.includes("Voices 18 / Attacking 3 / Held 0 / Releasing 15"));
    const updated = await save(()=>put(bytes(current),"v18.txt"),18);
    assert(updated.includes("Twine24 v18") && updated.includes("all slots in one audio block: 180015 cycles"));
    assert(!(await summarize(fixture)).includes("across all slots"));
    await assert.rejects(summarize(current.replaceAll("180015 END","1 END")));
    await assert.rejects(summarize(fixture.replaceAll("TW17 ","TW18 ")));
    await assert.rejects(summarize(current.replaceAll("TW18 ","TW17 ")));
    const v16=await summarize(fixture.replaceAll("TW17 ","TW16 ").replaceAll("[17]","[16]"));
    assert(v16.includes("Twine24 v16") && v16.includes("23  Snare drum"));
    const v15=await summarize(fixture.replaceAll("TW17 ","TW15 ").replaceAll("[17]","[15]"));
    assert(v15.includes("Twine24 v15") && v15.includes("23  Snare drum"));
    const v14=await summarize(fixture.replaceAll("TW17 ","TW14 ").replaceAll("[17]","[14]"));
    assert(v14.includes("Twine24 v14") && v14.includes("23  Snare drum"));
    const v13=await summarize(fixture.replaceAll("TW17 ","TW13 ").replaceAll("[17]","[13]"));
    assert(v13.includes("Twine24 v13") && v13.includes("23  Snare drum"));
    assert(stopped.includes("PERFS") && !stopped.includes("SOUND BUDGET FULL"));
    const offOnly=await summarize("unrelated private information\n"+over);
    assert(offOnly.includes("shutdown report") && offOnly.includes("250000") &&
           !offOnly.includes("private") && !offOnly.includes("undefined"));
    const usage=await summarize("usage: 'twine24' is off: the sound budget was full (1)");
    assert(usage.includes("SOUND BUDGET FULL") && !usage.includes("TOO SLOW"));
    const slow=await summarize("usage: 'twine24' is off: too slow, until the next start (5)");
    assert(slow.includes("TOO SLOW") && !slow.includes("SOUND BUDGET"));
    const single=await summarize("engine: 'twine24' is switched off until the next start: 121100 cycles in one voice's render, 40000 declared");
    assert(single.includes("121100") && !single.includes("SOUND BUDGET"));
    // A growing file can rotate before the next report. Simulate time,
    // including a split line, a replacement log and a different boot.
    for (const kind of ["split","continued","restart","timeout"]) {
        const result=await p.evaluate(async ({kind,fixture})=>{
            const enc=text=>new TextEncoder().encode(text);
            const name="log_2026-12-13_12.00.00_0.txt", second="log_2026-12-13_12.04.00_0.txt";
            const initial="I disk_log[1]: log file logs/"+name+"\ntwine24 is listed\n";
            const parts=[enc(initial)], list={entries:[{name}],names:new Set([name])};
            let tick=0,reads=[];
            const client={
                async listLogs(){
                    const continuation="I disk_log[1]: log file logs/"+second+"\n";
                    this.data=kind==="split"?{[name]:initial+fixture.slice(0,tick===1?33:undefined)}:
                        kind==="timeout"?{[name]:initial}:{[second]:(kind==="continued"?continuation:"new boot\n")+fixture};
                    return {entries:Object.entries(this.data).map(([name,s])=>({name,size:enc(s).length}))};
                },
                async readLogPiece(name,offset,want){
                    reads.push(offset);
                    return {bytes:enc(this.data[name]).slice(offset,offset+want)};
                }
            };
            await waitForReading(client,list,parts,async()=>{++tick;});
            return {tick,found:parts.some(hasReading),reads};
        },{kind,fixture});
        assert.equal(result.found,["split","continued"].includes(kind));
        if(kind==="split")assert(result.tick===2 && result.reads[0]>0);
        if(kind==="timeout")assert.equal(result.tick,22);
    }
    const limited=await summarize(fixture+over+"\n");
    assert(limited.includes("ran out of audio time") && limited.includes("250000") && limited.includes("155000"));
    const prev=await save(()=>put(bytes(fixture.replaceAll("TW17 ","TW11 ").replaceAll("[17]","[11]")),"prev.txt"),11);
    assert(prev.includes("v11") && prev.includes("Space / Q 50"));
    const legacy=await save(()=>put(bytes(fixture.replaceAll("M4456448 TW17 ","TW10 ").replaceAll("[17]","[10]")),"legacy.txt"),10);
    assert(legacy.includes("v10") && legacy.includes("19  Particles") && legacy.includes("23  Snare"));
    const warning="guard: the sound ran past 90% of its block eight times in a window (the most 587886 cycles of 580498): a part of 'twine24' switched off, 224321 cycles a block in those blocks, 67899 before";
    const original=await save(()=>put(bytes(fixture+warning+"\n"+"TW17 19 2 0\n"),"log.txt"));
    assert(original.includes("Partial log") && original.includes("587886") && original.includes("224321"));
    assert(legacy.includes("Diffusion 50") && usb.includes("Space / Q 50"));
    const partial=await save(()=>put(bytes(snare+"\n"),"recent.txt"));
    assert(partial.includes("Missing models 19.") && !partial.includes("19  Particles"));
    const rolled=door.logsZip([mk("12.00.00","I disk_log[1]: log file logs/log_2026-12-13_12.00.00_0.txt\n"+fixture)]);
    const restored=await save(()=>put(rolled.bytes));
    assert(restored.includes("19  Particles") && restored.includes("23  Snare") && !restored.includes("Attention:"));
    const missing=await save(()=>put(bytes(snare.replace(" 1 END"," 0 END")),"log.txt"));
    assert(missing.includes("unavailable") && !missing.includes("Total peak "));
    const none=door.logsZip([mk("11.00.00","No observations\n"),older]);
    await put(none.bytes);
    await p.waitForFunction(()=>document.querySelector("#status").textContent.includes("No Twine24 entries"));
    assert(await p.isHidden("#results"));
    if(process.env.TWINE_EMPTY_ARCHIVE){
        await put(fs.readFileSync(process.env.TWINE_EMPTY_ARCHIVE));
        await p.waitForFunction(()=>!document.querySelector("#read").disabled);
        assert((await p.textContent("#status")).includes("No Twine24 entries"));
        assert(await p.isHidden("#results"));
    }
    const corrupt=zip.bytes.slice();corrupt[70]^=1;
    await put(corrupt);
    await p.waitForFunction(()=>document.querySelector("#status").textContent.includes("original Open Field ZIP"));
    // Use a fresh document so Chromium's download throttle cannot hide
    // failure of the actual save button in the shutdown-only path.
    await p.reload();
    const [shutdown]=await Promise.all([p.waitForEvent("download"),put(bytes(over),"off.txt")]);
    assert.equal(shutdown.suggestedFilename(),"twine24-shutdown.txt");
    assert.equal(fs.readFileSync(await shutdown.path(),"utf8"),offOnly);
    assert(await p.isHidden("#timings"));
    assert.deepEqual(errors,[]);
    console.log("Browser passed: v10+v11+v12+v13+v14+v15+v16+v17+v18, shutdown flags, mock OP–1 read-only USB, shifted clock, ZIP, TXT, matching download, rollover, privacy, partial data, missing stage, older boot and CRC.");
}finally{await browser.close()}
