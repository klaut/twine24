// The audio is the clock. Each entry in moves.js comes from a 64-sample block
// of the Twine24 render. Only the three variable dials need to be redrawn.
function makePanel(audio, poster) {
  const canvas = document.createElement('canvas');
  canvas.width = 480;
  canvas.height = 170;
  canvas.className = 'screen';
  canvas.setAttribute('role', 'img');
  canvas.style.display = 'none';
  const ctx = canvas.getContext('2d');
  if (!ctx) return null;
  poster.after(canvas);
  const sheet = new Image();
  const reduce = window.matchMedia('(prefers-reduced-motion: reduce)');
  let rows, previous = -1, pending = 0, position = 0, ready = false;

  function draw(time) {
    position = time;
    if (!ready || (reduce.matches && !audio.paused && !audio.seeking)) return;
    const block = Math.floor(time * 44100 / 64);
    let left = 0, right = rows.length / 4;
    while (left + 1 < right) {
      const mid = (left + right) >> 1;
      if (rows[mid * 4] <= block) left = mid;
      else right = mid;
    }
    const at = left * 4;
    if (previous === at && !audio.paused) return;
    previous = at;
    for (let i = 0; i < 3; ++i) {
      const value = rows[at + i + 1];
      const x = (value % 10) * 240 + i * 80;
      const y = Math.floor(value / 10) * 78;
      ctx.drawImage(sheet, x, y, 80, 78, 140 + i * 120, 32, 80, 78);
    }
    if (audio.paused) {
      canvas.setAttribute('aria-label', poster.alt + '. Ochre ' + rows[at+1] +
        ', grey ' + rows[at+2] + ', orange ' + rows[at+3] + '.');
    }
  }
  function prepare() {
    if (!rows || !poster.complete || !poster.naturalWidth || !sheet.naturalWidth) return;
    ctx.drawImage(poster, 0, 0);
    canvas.setAttribute('aria-label', poster.alt);
    ready = true;
    previous = -1;
    draw(position);
    poster.style.display = 'none';
    canvas.style.display = 'block';
  }
  function select(key) {
    ready = false;
    position = 0;
    rows = moves[key];
    canvas.style.display = 'none';
    poster.style.removeProperty('display');
    prepare();
  }
  function stop() {
    cancelAnimationFrame(pending);
    pending = 0;
  }
  function run() {
    stop();
    if (audio.paused || audio.ended || document.hidden || reduce.matches) return;
    draw(audio.currentTime);
    pending = requestAnimationFrame(run);
  }
  audio.addEventListener('playing', run);
  audio.addEventListener('waiting', stop);
  audio.addEventListener('pause', () => { stop(); draw(audio.ended ? 0 : audio.currentTime); });
  audio.addEventListener('seeked', () => draw(audio.currentTime));
  document.addEventListener('visibilitychange', run);
  reduce.addEventListener('change', run);
  poster.addEventListener('load', prepare);
  sheet.onload = prepare;
  sheet.src = 'site/dials.png';
  return {select, draw};
}
