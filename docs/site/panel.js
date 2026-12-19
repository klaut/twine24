// Match each recorded knob movement to the corresponding T1 picture.
// If WebAssembly is unavailable, leave the first native frame on screen.
function makePanel(audio, poster) {
  if (typeof twineDisplay === 'undefined' || typeof WebAssembly === 'undefined') return null;
  const canvas = document.createElement('canvas');
  canvas.width = 480;
  canvas.height = 224;
  canvas.className = 'screen';
  canvas.setAttribute('role', 'img');
  canvas.style.display = 'none';
  const ctx = canvas.getContext('2d', {alpha: false});
  if (!ctx) return null;
  const image = ctx.createImageData(480, 224);
  const reduced = window.matchMedia('(prefers-reduced-motion: reduce)');
  let panel, settings, model, rows, previous = -1, pending = 0, position = 0;
  poster.after(canvas);

  function draw(time) {
    position = time;
    if (!panel || !rows || (reduced.matches && !audio.paused && !audio.seeking)) return;
    const block = Math.floor(time * 44100 / 64);
    let left = 0, right = rows.length / 4;
    while (left + 1 < right) {
      const mid = (left + right) >> 1;
      if (rows[mid * 4] <= block) left = mid;
      else right = mid;
    }
    if (previous === left) return;
    previous = left;
    const at = left * 4;
    settings.set([model, rows[at+1], rows[at+2], rows[at+3], 0, 0, 24, 95]);
    const pixels = new Uint16Array(panel.memory.buffer, panel.paint(3000, 0, -2, 1), 480 * 256);
    const dest = image.data;
    let k = 0;
    for (let y = 0; y < 224; ++y) {
      for (let x = 479; x >= 0; --x) {
        const value = pixels[x * 256 + y];
        dest[k++] = (value >> 11) * 255 / 31;
        dest[k++] = ((value >> 5) & 63) * 255 / 63;
        dest[k++] = (value & 31) * 255 / 31;
        dest[k++] = 255;
      }
    }
    ctx.putImageData(image, 0, 0);
    const names = ['Ochre', 'Grey', 'Orange'].map((name, i) =>
      name + ' ' + (panel.selection(model, i + 1, settings[i + 1], settings[1]) & 255));
    canvas.setAttribute('aria-label', poster.alt + '. ' + names.join(', '));
    poster.style.display = 'none';
    canvas.style.display = 'block';
  }
  function select(key) {
    previous = -1;
    rows = moves[key];
    model = parseInt(key, 10);
    canvas.style.display = 'none';
    poster.style.removeProperty('display');
    draw(0);
  }
  function stop() { cancelAnimationFrame(pending); }
  function run() {
    stop();
    if (audio.paused || audio.ended || document.hidden || reduced.matches) return;
    draw(audio.currentTime);
    pending = requestAnimationFrame(run);
  }
  audio.addEventListener('playing', run);
  audio.addEventListener('waiting', stop);
  audio.addEventListener('pause', () => { stop(); draw(audio.ended ? 0 : audio.currentTime); });
  audio.addEventListener('seeked', () => draw(audio.currentTime));
  document.addEventListener('visibilitychange', run);
  reduced.addEventListener('change', run);
  WebAssembly.instantiate(Uint8Array.from(atob(twineDisplay), c => c.charCodeAt(0)))
    .then(({instance}) => {
      panel = instance.exports;
      settings = new Int32Array(panel.memory.buffer, panel.settings(), 8);
      draw(position);
    }).catch(() => { panel = null; });
  return {select, draw};
}
