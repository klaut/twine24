// Exercise the same pack and manual parsers as the install page.
import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
import * as of from "../vendor/open-field/builder/catalog.mjs";
const entry=JSON.parse(readFileSync('docs/twine24.json'));
const base=JSON.parse(readFileSync('vendor/open-field/catalog/packs/base.json'));
const level=base.offers_level;
const pack=readFileSync(entry.path);
const selected=await of.checkPickedFile(pack,entry.firmware,level);
const facts=of.checkFollowed(entry,pack,level);
// Open Field follows main. The catalog version is the minimum it accepts.
assert(facts.version >= entry.version);
assert.equal(facts.version,15);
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
assert.equal(manual.pictures.length,2);
for(const pic of manual.pictures)await of.downloadManualPicture(entry,pic,get);
const blocks=manual.cards.flatMap(x=>x.blocks);
const legends=blocks.filter(b=>b.kind==="knobs");
assert.equal(legends.length,2);
for(const {rows} of legends) assert.deepEqual(rows.map(r=>r.knob),["blue","ochre","grey","orange"]);
// A model map is a table, not a separate control legend. Check the
// exact rows after parsing, since oversize manuals can be truncated.
const tables=manual.cards.filter(c=>c.blocks.some(b=>b.kind==="table"));
const names=readFileSync("docs/sounds.md","utf8").split("\n")
    .filter(line=>line.startsWith("## ")).map(line=>line.slice(3));
const map=readFileSync("README.md","utf8").split("\n")
    .filter(line=>/^\| (Yellow|Green|Red) /.test(line))
    .map(line=>line.split("|").slice(1,-1).map(cell=>cell.trim()));
assert.equal(names.length,24);
assert.equal(map.length,24);
assert.equal(tables.length,3);
tables.forEach((card,bank)=>{
    assert(card.title.startsWith(["Yellow","Green","Red"][bank]));
    const {head,rows}=card.blocks.find(b=>b.kind==="table");
    assert.equal(head.length,3);
    assert.equal(rows.length,8);
    rows.forEach(([light,model,controls],i)=>{
        assert.equal(light[0].text,String(i+1));
        assert.equal(model[0].text,names[bank*8+i]);
        const [led,original,,...labels]=map[bank*8+i];
        assert.equal(led,card.title.split(" ")[0]+" "+(i+1));
        assert.equal(light.slice(1).map(r=>r.text).join("")," · "+original);
        assert.equal(controls.map(r=>r.text).join(""),labels.join(" · "));
    });
});
assert.equal(manual.cards.at(-1).title,"Presets and volume");
assert(blocks.length<400);
await of.downloadPicture(entry,get);
// Resolve the minimum version and release notes together, as the Beta tab does.
const {data,problems}=await of.resolveFollowed({packs:[base,entry]},entry.firmware,get);
assert.deepEqual(problems,[]);
const followed=data.packs.find(e=>e.id===entry.id);
assert.equal(followed.followed,true);
assert.equal(followed.version,facts.version);
assert.equal(followed.sha256,selected.sha256);
assert.equal(followed.notes[0].version,facts.version);
console.log('Twine24',facts.version,selected.size,selected.sha256,manual.cards.length,'cards,',blocks.length,'blocks,',manual.pictures.length,'plates. Changes and transparent thumbnail accepted.');
