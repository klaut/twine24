// Exercise the same pack and manual parsers as the install page.
import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
import * as of from "../vendor/open-field/builder/catalog.mjs";
const entry=JSON.parse(readFileSync('docs/twine24.json'));
const level=JSON.parse(readFileSync('vendor/open-field/catalog/packs/base.json')).offers_level;
const pack=readFileSync(entry.path);
const selected=await of.checkPickedFile(pack,entry.firmware,level);
const facts=of.checkFollowed(entry,pack,level);
assert.equal(facts.version,entry.version);
assert.equal(facts.level,10);
assert.equal(facts.places,0);
const get=async url=>{
    const path=decodeURI(new URL(url).pathname.split('/main/').pop());
    assert.match(path,/^(?:pictures\/[\w-]+\.png|manual\.md|changes\.json)$/);
    const file=readFileSync(path);
    if(process.argv.includes('--live')) {
        const resp=await fetch(url);
        assert.equal(resp.status,200);
        assert(file.equals(Buffer.from(await resp.arrayBuffer())),path);
    }
    return new Response(file);
};
const manual=await of.downloadManual(entry,get);
assert.equal(manual.pictures.length,12);
for(const pic of manual.pictures)await of.downloadManualPicture(entry,pic,get);
const blocks=manual.cards.flatMap(x=>x.blocks);
assert.equal(blocks.filter(x=>x.kind==="knobs").length,26);
assert.equal(manual.cards.length,16);
// Open Field moves knob lists into their own column. Each set needs
// its own model number and title even when viewed without the text.
const labels=blocks.filter(b=>b.kind==="sub").map(b=>b.text);
const groups=blocks.filter(b=>b.kind==="knobs").slice(2);
assert.equal(labels.length,24);
groups.forEach(({rows},i)=>{
    assert.deepEqual(rows.map(r=>r.knob),["blue","ochre","grey","orange"]);
    assert.equal(rows[0].runs[0].text,labels[i]);
    assert(labels[i].startsWith(String(i+1).padStart(2,"0")+" "));
});
assert(blocks.length<400);
await of.downloadPicture(entry,get);
const changes=await of.downloadChanges(entry,get);
assert.equal(changes[0].version,entry.version);
console.log('Twine24',facts.version,selected.size,selected.sha256,manual.cards.length,'cards,',blocks.length,'blocks,',manual.pictures.length,'plates. Changes and transparent thumbnail accepted.');
