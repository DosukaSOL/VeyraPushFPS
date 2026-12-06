// VeyraPushFPS website: the frame stream behind the hero, the frame counter and the screenshot tabs.
// The stream is the product in one picture: real frames (white) arrive at the game's rate, pass the logo's
// double chevron, and leave four times as dense, with generated frames (lime) assembling between them.
(function () {
  'use strict';
  var reduced = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  var INK = '#0D0D0F', WHITE = '#FFFFFF', LIME = '#A3F03A';

  // ---------------------------------------------------------------- the frame stream
  var hero = document.querySelector('.hero');
  var canvas = document.getElementById('stream');
  var copy = document.querySelector('.hero-copy');
  if (hero && canvas && canvas.getContext) {
    var ctx = canvas.getContext('2d');
    var dpr = 1, W = 0, H = 0, C = 8, trackY = 0, gate = 0, grid = null;
    var FW = 7, FH = 5, STEP = 9, S = STEP * 4, SPEED = 30; // cells; cells per second
    var running = false, visible = true, start = performance.now();

    function hash(a, b) { var h = (a * 374761393 + b * 668265263) | 0; h = (h ^ (h >>> 13)) * 1274126177; return ((h ^ (h >>> 16)) >>> 0) / 4294967296; }

    function layout() {
      var r = hero.getBoundingClientRect();
      dpr = Math.min(window.devicePixelRatio || 1, 2);
      W = Math.max(1, Math.round(r.width)); H = Math.max(1, Math.round(r.height));
      canvas.width = Math.round(W * dpr); canvas.height = Math.round(H * dpr);
      C = W < 700 ? 6 : 8;
      var c = copy ? copy.getBoundingClientRect() : { bottom: r.top + H * 0.5 };
      var bottom = c.bottom;
      var counter = document.querySelector('.counter');
      // On a phone the counter stands under the words, in the page's flow: the stream runs below it.
      if (counter && getComputedStyle(counter).position === 'static') bottom = Math.max(bottom, counter.getBoundingClientRect().bottom);
      var below = (bottom - r.top) + Math.max(48, 6 * C);
      trackY = Math.round(Math.max(below, H * 0.68) / C);
      if ((trackY + FH + 6) * C > H) trackY = Math.floor(H / C) - FH - 6;
      gate = Math.round((W * (W < 700 ? 0.4 : 0.5)) / C);
      // A faint dot grid, drawn once.
      grid = document.createElement('canvas');
      grid.width = canvas.width; grid.height = canvas.height;
      var g = grid.getContext('2d');
      g.scale(dpr, dpr);
      for (var y = 0; y < H; y += C * 2) for (var x = 0; x < W; x += C * 2) {
        var near = Math.abs(y / C - (trackY + FH / 2)) < 14;
        g.fillStyle = near ? 'rgba(255,255,255,0.07)' : 'rgba(255,255,255,0.035)';
        g.fillRect(x, y, 1.5, 1.5);
      }
    }

    function cell(x, y, color) { ctx.fillStyle = color; ctx.fillRect(x * C, y * C, C, C); }

    // A frame is a tiny screen: a filled block with a dark window and a horizon line.
    function frame(x, y, color, reveal, seed) {
      for (var j = 0; j < FH; j++) for (var i = 0; i < FW; i++) {
        if (reveal < 1 && hash(seed * 31 + i, j * 17 + seed) > reveal) continue;
        var inner = i > 0 && i < FW - 1 && j > 0 && j < FH - 1;
        var c = color;
        if (inner) c = (j === FH - 2 && (i + seed) % 3 !== 0) ? color : INK;
        cell(x + i, y + j, c);
      }
    }

    // The logo's double chevron, in cells.
    function chevrons(cx, cy) {
      var h = 9, half = 4;
      for (var k = 0; k < 2; k++) {
        var ox = cx + k * 4;
        for (var j = 0; j < h; j++) {
          var d = half - Math.abs(j - half);
          for (var t = 0; t < 3; t++) cell(ox + d + t, cy + j, LIME);
        }
      }
    }

    function draw(now) {
      var t = (now - start) / 1000;
      ctx.setTransform(1, 0, 0, 1, 0, 0);
      ctx.fillStyle = INK; ctx.fillRect(0, 0, canvas.width, canvas.height);
      ctx.drawImage(grid, 0, 0);
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      var cols = Math.ceil(W / C);
      var shift = (t * SPEED) % S;
      // Real frames every S cells; past the gate, three generated ones between each two.
      for (var base = -S * 2; base < cols + S; base += S) {
        var xr = Math.round(base + shift);
        var id = Math.round((base - shift) / S) + Math.floor(t * SPEED / S) * 1000;
        if (xr + FW > 0 && xr < cols) frame(xr, trackY, WHITE, 1, (id & 255) + 1);
        for (var k = 1; k < 4; k++) {
          var xg = Math.round(base + shift - k * STEP);
          if (xg < gate + 9 || xg > cols) continue;
          var reveal = Math.min(1, (xg - gate - 9) / (FW * 1.6));
          frame(xg, trackY, LIME, reveal, (id & 255) * 4 + k);
        }
      }
      // The gate sits on top of the track: frames go in behind it.
      ctx.fillStyle = INK;
      ctx.fillRect((gate - 2) * C, (trackY - 3) * C, 14 * C, (FH + 6) * C);
      chevrons(gate, trackY - 2);
    }

    function loop(now) {
      if (!running) return;
      draw(now);
      requestAnimationFrame(loop);
    }
    function play() {
      if (reduced) { draw(start + 1400); return; }
      if (running || !visible || document.hidden) return;
      running = true; requestAnimationFrame(loop);
    }
    function pause() { running = false; }

    layout(); draw(start);
    play();
    var resizeTimer = 0;
    window.addEventListener('resize', function () {
      clearTimeout(resizeTimer);
      resizeTimer = setTimeout(function () { layout(); draw(performance.now()); }, 120);
    });
    document.addEventListener('visibilitychange', function () { document.hidden ? pause() : play(); });
    if ('IntersectionObserver' in window) {
      new IntersectionObserver(function (entries) {
        visible = entries[0].isIntersecting; visible ? play() : pause();
      }).observe(hero);
    }
  }

  // ---------------------------------------------------------------- the counter: 30 in, 120 out
  var out = document.getElementById('fps');
  if (out && !reduced) {
    var t0 = 0;
    out.textContent = '30';
    var tick = function (now) {
      if (!t0) t0 = now;
      var p = Math.min(1, Math.max(0, (now - t0 - 500) / 1500));
      var e = 1 - Math.pow(1 - p, 3);
      out.textContent = String(Math.round(30 + 90 * e));
      if (p < 1) requestAnimationFrame(tick);
    };
    requestAnimationFrame(tick);
  }

  // ---------------------------------------------------------------- screenshot tabs
  var captions = {
    home: ['The home page', 'Sources, the picture and quick setup on one page.'],
    pro: ['Professional mode', 'Every setting, a click away, beside the picture.'],
    native: ['Native mode', 'PC games: it starts with its safety rules, then you add single-player games and set them up here.'],
    live: ['Streaming mode', 'Scenes, the audio mixer, going live and recording on one page.']
  };
  var tabs = Array.prototype.slice.call(document.querySelectorAll('.tabs [role="tab"]'));
  var img = document.getElementById('shot-img'), cap = document.getElementById('shot-caption');
  function select(tab, focus) {
    tabs.forEach(function (b) { var on = b === tab; b.setAttribute('aria-selected', on ? 'true' : 'false'); b.tabIndex = on ? 0 : -1; });
    var key = tab.getAttribute('data-shot');
    if (!img || !captions[key]) return;
    img.classList.add('is-swapping');
    var next = new Image();
    next.onload = function () { img.src = next.src; img.alt = captions[key][0]; cap.textContent = captions[key][1]; img.classList.remove('is-swapping'); };
    next.src = 'assets/shots/' + key + '.webp';
    if (focus) tab.focus();
  }
  tabs.forEach(function (tab, i) {
    tab.tabIndex = i === 0 ? 0 : -1;
    tab.addEventListener('click', function () { select(tab, false); });
    tab.addEventListener('keydown', function (e) {
      var d = e.key === 'ArrowRight' ? 1 : e.key === 'ArrowLeft' ? -1 : 0;
      if (!d) return;
      e.preventDefault();
      select(tabs[(i + d + tabs.length) % tabs.length], true);
    });
  });
})();
