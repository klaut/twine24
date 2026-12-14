// Accept only complete v10 through v13 summary lines. Never put unfiltered log text into
// the page or the downloaded file. All output labels come from the build.
const el = id => document.getElementById(id);
const fmt = n => n.toLocaleString("en-US");
const maximum = a => Math.max(...a);
const show = (msg, warn=false) => {
    el("status").textContent = msg;
    el("status").classList.toggle("warn", warn);
};
const decode = bytes => new TextDecoder().decode(bytes);
const badArchive = "Choose the original Open Field ZIP or the newest extracted log .txt file.";
function missingLog(incomplete,mentioned,source) {
    if(incomplete) return "Found Twine24 data, but no complete reading. Wait for the log to finish and collect again without restarting.";
    if(mentioned) return "Twine24 appears in this session without a timing report. Check T1 for LOG next to the version number, then collect over USB.";
    if(source==="file") return "No Twine24 entries in the last session in this file. Saved ZIPs can contain older sessions if the Field clock changed. Try Read OP–1 & save report over USB while the Field is still on.";
    if(source==="active") return "The growing log has no Twine24 entries. Check the version on T1 and wait for LOG before collecting.";
    return "No growing log detected and no Twine24 entries in the newest listed session. Keep the Field on and collect again. Check the Field date if older files sort first.";
}
function parseRecord(line) {
    const match = /\bTW(10|11|12|13)\s+((?:\d{1,10}[ \t]+){30})END\s*$/.exec(line);
    if (!match) return null;
    const f = match[2].trim().split(/\s+/).map(Number);
    if (f.some(n => n > 0xffffffff)) return null;
    const [id,calls,starts,attack,held,release] = f;
    const one = Math.max(attack, held, release), by = f.slice(13,19);
    const [voices,onsets,tails] = f.slice(19,22);
    const complete = f[29];
    const single = f.slice(6,13), group = f.slice(22,29);
    if (!id || id>24 || !calls || starts>calls || !one || complete>1) return null;
    if ([single,group].some(c => c.some((v,i) => v > (i===5?48:100)))) return null;
    if (complete && (!voices || voices>6 || onsets+tails>voices ||
        by[voices-1]!==maximum(by) || !maximum(by))) return null;
    const flags=match[1]!=="10"?Number(/\bM(\d{1,8}) $/.exec(line.slice(0,match.index))?.[1]||0):0;
    if(flags>(match[1]==="13"?0x1ffffff:0xffffff))return null;
    const mask=flags & 0xffffff, off=!!(flags & 0x1000000);
    if(flags && !(mask & (1<<(id-1))))return null;
    return {mask,off,version:match[1],id,calls,starts,attack,held,release,one,single,group,by,
        voices,onsets,tails,complete,maxVoices:by.reduce((n,v,i)=>v?i+1:n,0)};
}
function readSession({parts,source,limited=false}) {
    const current = new Map(), warnings = new Set();
    let incomplete = 0, mentioned = false, version, expected=0, found=0;
    for (const data of parts) {
        for (const line of decode(data).split(/\r?\n/)) {
            if (/twine24/i.test(line)) mentioned=true;
            if (/\bTW1[0123]\s/.test(line)) {
                const row = parseRecord(line);
                if (row) {
                    if(version && version!==row.version) throw Error("This log contains two Twine24 versions. Choose a single session.");
                    version=row.version;
                    if(row.off) warnings.add("The Field showed Twine24 switched off during this session.");
                    expected|=row.mask;
                    found|=1<<(row.id-1);
                    current.set(row.id,row);
                }
                else ++incomplete;
            }
            const trip = /guard: the sound ran past 90%.*?the most (\d+) cycles of (\d+)\): a part of 'twine24' switched off, (\d+) cycles a block in those blocks, (\d+) before/i.exec(line);
            if (trip) warnings.add("Sound budget exceeded. Unit peak "+trip[1]+" of "+trip[2]+" cycles. Twine24 part averaged "+trip[3]+" in those blocks and "+trip[4]+" before.");
            const exhausted = /engine: 'twine24' is switched off until the next start: the sound ran out of time and it grew or took the most, (\d+) cycles a block in the blocks over, (\d+) before/i.exec(line);
            const slow = /engine: 'twine24' is switched off until the next start: (\d+) cycles in one voice/i.exec(line);
            if (slow) warnings.add("One render exceeded the limit at "+slow[1]+" cycles.");
            else if (exhausted) warnings.add("The Field ran out of audio time. Twine24 averaged "+exhausted[1]+" cycles in those blocks and "+exhausted[2]+" before.");
            else if (/engine: 'twine24' is switched off|usage: 'twine24' is off/i.test(line)) warnings.add("Open Field reported Twine24 switched off.");
        }
    }
    const rows = [...current.values()].sort((a,b)=>a.id-b.id);
    if (!rows.length) throw Error(missingLog(incomplete,mentioned,source));
    if (source==="unconfirmed") warnings.add("Log activity was not detected. This is the newest session by filename and could be older.");
    if (expected && (expected & ~found)) {
        const missing=titles.map((_,i)=>i+1).filter(id=>(expected & ~found) & (1<<(id-1)));
        warnings.add("Missing models "+missing.join(", ")+". The pack repeats summaries every minute. Collect again without replaying.");
    } else if (limited && !expected) warnings.add("Only the last part of this session was available. Earlier models may be missing.");
    if (incomplete) warnings.add("Partial log lines ignored. Recollect after the tails fade for the latest readings.");
    if (rows.some(r=>!r.complete)) warnings.add("Some block boundaries were unavailable. Only single-voice times are shown for those models.");
    return {rows,warnings:[...warnings],version};
}
const legacyLabels={7:["Chord","Ensemble","Register"],10:["Shaper","Fold","Slope"],14:["Bank","X","Y"],
    19:["Spread","Density","Diffusion"],21:["Structure","Bright","Damping"],22:["Drive","Tone","Decay"],24:["Noise","Tone","Decay"]};
function settings(id,p,version) {
    const names = [...(version==="10"&&legacyLabels[id]||macros.slice((id-1)*3,id*3)),"AUX","Width","Tune","Level"];
    return names.map((name,i)=>name+" "+(p[i]-(i===5?24:0))).join(" / ");
}
function reportText({rows,warnings,version}) {
    const lines = ["Twine24 v"+version+" | OP-1 Field | one session",
        "Model peaks are independent. Times in cycles for Twine24 synthesis only.",
        "Attack = note-on block. Held = subsequent gated blocks. Release = key-up and tails.",
        "A dash means no observation. Total = sum for that model in one audio block.",
        "No conclusion about whole-unit headroom or audible quality follows from these readings.",
        ...warnings.map(w=>"Attention: "+w)];
    for (const r of rows) {
        lines.push("",r.id+"  "+titles[r.id-1],
            "Starts "+r.starts+" / Voice renders "+r.calls,
            "One voice peak "+r.one+" / Attack "+(r.attack||"-")+" / Held "+(r.held||"-")+" / Release "+(r.release||"-"),
            "At one-voice peak  "+settings(r.id,r.single,version));
        if (r.complete) lines.push(
            "Maximum simultaneous voices "+r.maxVoices,
            "Peak by voice count  "+r.by.map((x,i)=>(i+1)+"v "+(x||"-")).join(" / "),
            "Total peak "+maximum(r.by)+" / Voices "+r.voices+" / Attacking "+r.onsets+" / Held "+(r.voices-r.onsets-r.tails)+" / Releasing "+r.tails,
            "Controls of costliest voice at total peak  "+settings(r.id,r.group,version));
        else lines.push("Block totals and voice counts unavailable.");
    }
    return lines.join("\n")+"\n";
}
// Official ZIPs store the logs oldest first. Follow continuation files
// back only to the start of this boot. Never carry old maxima across boots.
function fromFile(data,name) {
    if (/\.txt$/i.test(name)) return {parts:[data],source:"file"};
    const v=new DataView(data.buffer,data.byteOffset,data.byteLength), files=[];
    const u16=i=>v.getUint16(i,true), u32=i=>v.getUint32(i,true);
    let pos=0;
    while (pos+30<=data.length && u32(pos)===0x04034b50) {
        const size=u32(pos+18), start=pos+30+u16(pos+26)+u16(pos+28), end=start+size;
        if (u16(pos+6)!==0 || u16(pos+8)!==0 || size!==u32(pos+22) || end>data.length ||
            files.length>=D.LOG_MAX_FILES || size>D.LOG_MAX_SIZE) throw Error(badArchive);
        const filename=decode(data.subarray(pos+30,pos+30+u16(pos+26)));
        const piece=data.subarray(start,end);
        if (D.checkLogName(filename) || D.crc32(piece)!==u32(pos+14)) throw Error(badArchive);
        files.push(piece);
        pos=end;
    }
    if (!files.length || pos+4>data.length || u32(pos)!==0x02014b50) throw Error(badArchive);
    let start=files.length-1;
    while (start>0 && D.logContinues(files[start].subarray(0,128))) --start;
    return {parts:files.slice(start),source:"file",limited:D.logContinues(files[start].subarray(0,128))};
}
// The Field sorts names by its own calendar. An old file can sort
// ahead of today's session after a clock correction. Compare two or
// more directory snapshots, including pages beyond the ZIP's 12 files.
// Read contents only for the selected session. Never mix boots.
async function locateSession(client) {
    show("Finding the active log…");
    const list = async()=> (await client.listLogs(255)).entries;
    let entries=await list();
    if(!entries.length) throw Error("The Field hasn’t listed any logs yet. Keep it on and try again in a few seconds.");
    const sizes=new Map(entries.map(e=>[e.name,e.size]));
    for(const wait of [1200,1800,2400]){
        await new Promise(resolve=>setTimeout(resolve,wait));
        const next=await list();
        if(!next.length) continue;
        entries=next;
        const grown=entries.filter(e=>e.size<=D.LOG_MAX_SIZE && e.size>(sizes.get(e.name)??0));
        // At rollover, both the sealed file and the new log may change.
        const live=grown.filter(e=>!sizes.has(e.name));
        const selected=live.length===1 ? live[0] : grown.length===1 ? grown[0] : null;
        if(selected) return {entries:entries.slice(entries.indexOf(selected)),source:"active"};
    }
    return {entries,source:"unconfirmed"};
}
async function usb() {
    if (!navigator.requestMIDIAccess) throw Error("Web MIDI is unavailable here. Open this file in Chrome or use saved logs.");
    const access=await navigator.requestMIDIAccess({sysex:true});
    const ports = all=>[...all.values()].filter(p=>D.isOp1PortName(p.name) && p.state==="connected");
    const ins=ports(access.inputs), outs=ports(access.outputs);
    if (ins.length!==1 || outs.length!==1) throw Error("Connect exactly one OP–1 Field with a USB data cable in normal play mode.");
    const input=ins[0], output=outs[0];
    const clock={now:()=>performance.now(),setTimer:(f,t)=>setTimeout(f,t),clearTimer:t=>clearTimeout(t)};
    const q=new D.MessageQueue(clock);
    const allowed=new Set([D.CMD.hello,D.CMD.status,D.CMD.logs,D.CMD.logread]);
    const client=new D.DoorClient({
        now:clock.now,sleep:ms=>new Promise(r=>setTimeout(r,ms)),next:t=>q.next(t),
        stopped:()=>input.state!=="connected" || output.state!=="connected",
        send(bytes) {
            if (!allowed.has(bytes[4]) || D.checkMessage(bytes,client.context()) ||
                !D.isOp1PortName(output.name)) throw Error("Unexpected request blocked.");
            output.send(bytes);
        },
        release:()=>q.abort()
    });
    try {
        await input.open();
        await output.open();
        input.onmidimessage=e=>{ if(e.data[0]===0xf0 && e.data[1]===0x7d && e.data[2]===0x4f && e.data[3]===0x46) q.push(e.data); };
        const h=await client.sayHello();
        if (!h.hello || h.status!==D.STATUS.done || !client.canLogs()) throw Error("Wait until Open Field finishes starting or updating, then try again.");
        const list=await locateSession(client);
        const parts=[];
        let expected=0, found=0, size=0;
        for(const e of list.entries.slice(0,32)) {
            if(size+e.size>16*1024*1024)break;
            if (D.checkLogName(e.name)) throw Error("Unexpected log file name.");
            const f=await client.readLog(e.name,({got,size})=>show("Reading one session · "+Math.ceil(got/1024)+" of "+Math.ceil(size/1024)+" KB"));
            if(f.cut)throw Error("The log changed during the read. Please collect again.");
            parts.unshift(f.data);
            size+=f.data.length;
            if(!D.logContinues(f.data.subarray(0,128)))break;
            // With a v11 or newer checkpoint, stop once every model is accounted
            // for. v10 requires following the continuation chain.
            for(const line of decode(f.data).split(/\r?\n/)){
                if(!/\bTW1[123] /.test(line))continue;
                const row=parseRecord(line);
                if(row){expected|=row.mask;found|=1<<(row.id-1);}
            }
            if(expected && expected===found)break;
        }
        if(!parts.length) throw Error("No log files available.");
        return {parts,source:list.source,limited:D.logContinues(parts[0].subarray(0,128))};
    } finally {
        input.onmidimessage=null;
        q.abort();
        await Promise.allSettled([input.close(),output.close()]);
    }
}
function save() {
    const link=document.createElement("a");
    link.download=el("preview").dataset.filename;
    link.href=URL.createObjectURL(new Blob([el("preview").textContent],{type:"text/plain;charset=utf-8"}));
    document.body.appendChild(link); link.click(); link.remove();
    setTimeout(()=>URL.revokeObjectURL(link.href),30000);
}
async function collect(file) {
    if (el("read").disabled) return;
    el("read").disabled=el("pick").disabled=true;
    el("results").hidden=true;
    el("preview").textContent="";
    el("rows").replaceChildren();
    show(file?"Reading saved log…":"Looking for the OP–1 Field…");
    try {
        if (file && file.size>64*1024*1024) throw Error(badArchive);
        const data=readSession(file?fromFile(new Uint8Array(await file.arrayBuffer()),file.name):await usb());
        for (const r of data.rows) {
            const tr=el("rows").insertRow();
            for (const label of [r.id+" · "+titles[r.id-1],fmt(r.starts),r.complete?r.maxVoices:"—",fmt(r.one),r.complete?fmt(maximum(r.by)):"—"])
                tr.insertCell().textContent=label;
        }
        const n=data.rows.length;
        el("count").textContent=n+" model"+(n===1?"":"s")+" played";
        const filename="twine24-v"+data.version+"-results.txt";
        el("preview").dataset.filename=filename;
        el("preview").textContent=reportText(data);
        el("results").hidden=false;
        show("Report ready. Share "+filename+". "+data.warnings.join(" "),!!data.warnings.length);
        save();
    } catch(e) {
        const msg=e.name==="NotAllowedError"||e.name==="SecurityError" ? "MIDI permission is unavailable. Use Open Field’s save logs button and drop the ZIP here." : e.message;
        show(msg || "No reading. Try a saved Open Field ZIP.",true);
    } finally {
        el("read").disabled=el("pick").disabled=false;
    }
}
el("read").onclick=()=>collect();
el("pick").onclick=()=>el("file").click();
el("file").onchange=e=>{const f=e.target.files[0];if(f)collect(f);e.target.value="";};
el("save").onclick=save;
document.ondragover=e=>{e.preventDefault();el("drop").classList.add("drag");};
document.ondragleave=()=>el("drop").classList.remove("drag");
document.ondrop=e=>{e.preventDefault();el("drop").classList.remove("drag");if(e.dataTransfer.files.length)collect(e.dataTransfer.files[0]);};
