// Exercise the same pack and manual parsers as the install page.
import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
import {resolve} from "node:path";
import {pathToFileURL} from "node:url";
const sdk=resolve(process.env.OPEN_FIELD || "vendor/open-field");
const of=await import(pathToFileURL(resolve(sdk,"builder/catalog.mjs")));
const entry=JSON.parse(readFileSync('docs/twine24.json'));
const base=JSON.parse(readFileSync(resolve(sdk,"catalog/packs/base.json")));
const level=base.offers_level;
const pack=readFileSync(entry.path);
const selected=await of.checkPickedFile(pack,entry.firmware,level);
const facts=of.checkFollowed(entry,pack,level);
// Open Field follows main. The catalog version is the minimum it accepts.
assert(facts.version >= entry.version);
assert.equal(facts.version,18);
assert.equal(facts.level,10);
assert.equal(facts.places,0);
const get=async url=>{
    const path=decodeURI(new URL(url).pathname.split('/main/').pop());
    assert.match(path,/^(?:pictures\/[\w-]+\.png|manual\.md|changes\.json|twine24\.pack)$/);
    const file=readFileSync(path);
    if(process.argv.includes('--live')) {
        const resp=await fetch(url);
        assert.equal(resp.status,200);
        assert(file.equals(Buffer.from(await resp.arrayBuffer())),path);
    }
    return new Response(file);
};
const manual=await of.downloadManual(entry,get);
// Keep the display preference out of the playing instructions.
const viewNote = card => JSON.stringify(card).includes("Classic view");
assert(viewNote(manual.cards.at(-1)));
assert(!manual.cards.slice(0,-1).some(viewNote));

assert.equal(manual.pictures.length,2);
for(const pic of manual.pictures)await of.downloadManualPicture(entry,pic,get);
const blocks=manual.cards.flatMap(x=>x.blocks);
const legends=blocks.filter(b=>b.kind==="knobs");
assert.equal(legends.length,2);
for(const {rows} of legends) assert.deepEqual(rows.map(r=>r.knob),["blue","ochre","grey","orange"]);
// The installer drops columns after the fourth. Check each rendered cell,
// including Orange, against the model definitions used by the pack.
const tables=blocks.filter(b=>b.kind==="table");
const reference=readFileSync("docs/sounds.md","utf8").split("\n## ").slice(1);
const readme=readFileSync("README.md","utf8").split("\n")
    .filter(line=>/^\| (Yellow|Green|Red) /.test(line))
    .map(line=>line.split("|").slice(1,-1).map(cell=>cell.trim()));
const models=readFileSync("plaits_data.py","utf8").match(/MODELS = """([^"]+)"""/)[1]
    .split("\n").map(line=>line.split("|").slice(1));
const words=cell=>cell.map(r=>r.text).join("")
    .replace(/[\u00ad\u200b]/g,"").replaceAll("\u00a0"," ");
assert.equal(models.length,24);
assert.equal(reference.length,24);
assert.equal(readme.length,24);
assert.equal(tables.length,3);
for(const [bank,{head,rows}] of tables.entries()){
    assert.deepEqual(head.map(words),["Twine24","Ochre","Grey","Orange"]);
    assert.equal(rows.length,8);
    rows.forEach((row,i)=>{
        const index=bank*8+i;
        const led=["Yellow","Green","Red"][bank]+" "+(i+1);
        const [name,...labels]=models[index];
        const title=String(index+1).padStart(2,"0")+" "+name;
        const anchor=title.toLowerCase().replaceAll(" ","-");
        assert.deepEqual(row.map(words),[title+" ("+led+")",...labels]);
        assert.deepEqual(readme[index],[led,`[${title}](docs/sounds.md#${anchor})`,...labels]);
        assert(reference[index].startsWith(title+"\n"));
        assert(reference[index].includes("| Ochre | Grey | Orange |"));
        assert(reference[index].includes("| **"+labels.join("** | **")+"** |"));
    });
}
assert.equal(manual.cards.at(-1).title,"Presets and volume");
assert(blocks.length<400);
await of.downloadPicture(entry,get);
// Stable entries fetch the notes on demand. The beta tab preloads them.
assert.ok(!entry.stage && !entry.beta && !entry.report);
const {data,problems}=await of.resolveFollowed({packs:[base,entry]},entry.firmware,get);
assert.deepEqual(problems,[]);
const followed=data.packs.find(e=>e.id===entry.id);
assert.equal(followed.followed,true);
assert.equal(followed.version,facts.version);
assert.equal(followed.sha256,selected.sha256);
const notes=await of.downloadChanges(followed,get);
assert.equal(notes[0].version,facts.version);
assert.equal(notes[1].version,17);
assert.deepEqual(of.changesSince(notes,15,facts.version).map(n=>n.version),[18,17,16]);
console.log('Twine24',facts.version,selected.size,selected.sha256,manual.cards.length,'cards,',blocks.length,'blocks,',manual.pictures.length,'plates. Changes and transparent thumbnail accepted.');
