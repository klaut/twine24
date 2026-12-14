import {pathToFileURL} from "node:url";
import assert from "node:assert/strict";
const {chromium}=await import(process.env.PLAYWRIGHT_CORE||"playwright-core");
const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME});
try{
 const page=await browser.newPage({viewport:{width:1280,height:950}});
 const err=[];
 page.on("pageerror",e=>err.push(e.message));
 await page.goto(pathToFileURL(process.cwd()+"/Twine24-Sounds.html").href);
 assert.equal(await page.locator("aside button").count(),24);
 await page.locator("aside button").nth(18).click();
 await page.screenshot({path:"build/guide-desktop.png",fullPage:true});
 await page.setViewportSize({width:375,height:850});
 await page.screenshot({path:"build/guide-mobile.png",fullPage:true});
 for(let k=0;k<24;k++){
   await page.selectOption("#pick",String(k));
   for(let id of ['shift','t1','demo']){
    await page.click('#'+id);
    assert.equal(await page.locator('#'+id).getAttribute("aria-pressed"),"true");
    await page.locator('#screen').evaluate(img=>img.decode());
    assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth));
   }
 }
 await page.click('#preset');
 await page.waitForFunction(()=>voice.currentTime>0);
 await page.click('#variation');
 await page.waitForFunction(()=>voice.currentTime>0 && document.querySelector('#variation').classList.contains('active'));
 await page.keyboard.press("Escape");
 assert(await page.evaluate(()=>voice.paused));
 let count=await page.evaluate(async()=>{
     const ctx=new OfflineAudioContext(1,44100,44100);
     let count=0;
     for(let d of data)for(let key of ['preset','variation']){
        let pcm=await ctx.decodeAudioData(await (await fetch(d[key])).arrayBuffer());
        if(pcm.duration>2 && pcm.duration<2.3 && pcm.getChannelData(0).some(x=>Math.abs(x)>.002))count++;
     }
     return count;
 });
 assert.equal(count,48);assert.deepEqual(err,[]);
 console.log("24 models × 3 views, desktop and mobile, 48 decoded clips and play/stop passed");
}finally{await browser.close()}
