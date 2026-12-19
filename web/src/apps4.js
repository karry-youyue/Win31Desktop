/* ==========================================================================
   Win31Web · apps4.js
   游戏：纸牌（接龙）/ 黑白棋 / 俄罗斯方块 / 贪吃蛇 / 游戏统计
   ========================================================================== */
W.gameStats = (function () {
  function load() { return W.load('game.stats', {}); }
  function add(name, win, score) {
    var s = load();
    if (!s[name]) s[name] = { play: 0, win: 0, best: 0 };
    s[name].play++;
    if (win) s[name].win++;
    if ((score || 0) > (s[name].best || 0)) s[name].best = score;
    W.save('game.stats', s);
  }
  return { load: load, add: add };
})();

W.apps.gamestats = function (opts) {
  var win = W.createWin({
    title: '游戏统计', app: 'gamestats', w: 420, h: 300, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '刷新', fn: function () { render(); } },
        { label: '清空统计', fn: function () { W.confirm('清空', '确定清空所有游戏统计？', function () { W.save('game.stats', {}); render(); }); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'gamestats' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  win.body.appendChild(box);
  var view = W.el('div', 'sunken');
  view.style.background = '#fff';
  view.style.padding = '6px';
  view.style.height = '220px';
  view.style.overflow = 'auto';
  box.appendChild(view);

  function render() {
    var s = W.gameStats.load(), html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0">' +
      '<tr><th align="left">游戏</th><th>局数</th><th>胜</th><th>胜率</th><th>最高分</th></tr>', k, any = false;
    for (k in s) {
      if (!s.hasOwnProperty(k)) continue;
      any = true;
      var p = s[k];
      var rate = p.play ? Math.round(p.win * 100 / p.play) : 0;
      html += '<tr><td>' + W.esc(k) + '</td><td align="center">' + p.play + '</td><td align="center">' + p.win +
        '</td><td align="center">' + rate + '%</td><td align="center">' + (p.best || 0) + '</td></tr>';
    }
    if (!any) html += '<tr><td colspan="5" style="padding:10px;color:#606060">还没有玩过游戏。</td></tr>';
    html += '</table>';
    view.innerHTML = html;
  }
  render();
  return win;
};

/* ==================== 纸牌（Klondike 接龙） ==================== */
W.apps.solitaire = function (opts) {
  var win = W.createWin({
    title: '纸牌', app: 'solitaire', w: 520, h: 560, mem: 96,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '游戏(G)', items: [
        { label: '新一局', key: 'F2', fn: function () { deal(); } },
        { label: '撤销', fn: function () { undo(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '规则', fn: function () { W.alert('纸牌', '目标：把四种花色按 A→K 顺序移到右上角四个基牌堆。\n\n操作：\n· 点牌堆顶一张翻开\n· 点一张牌选中，再点目标位置移动\n· 牌堆（左上）点一下发一张到废牌堆'); } }, { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'solitaire' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  box.style.height = '100%';
  box.style.background = '#008000';
  win.body.appendChild(box);
  var status = W.el('div');
  status.style.color = '#fff';
  status.style.fontSize = '12px';
  status.style.marginTop = '4px';
  box.appendChild(status);

  var SUITS = ['♠', '♥', '♦', '♣'], RED = { '♥': 1, '♦': 1 };
  var RANKS = ['A', '2', '3', '4', '5', '6', '7', '8', '9', '10', 'J', 'Q', 'K'];
  var tab = [], found = [[], [], [], []], stock = [], waste = [], sel = null, moves = 0, hist = [], timer = 0, t0 = 0, done = false;

  function deal() {
    var deck = [], s, r;
    for (s = 0; s < 4; s++) for (r = 0; r < 13; r++) deck.push({ s: SUITS[s], r: r, up: false });
    var i, j, n = deck.length;
    for (i = n - 1; i > 0; i--) { j = Math.floor(Math.random() * (i + 1)); var t = deck[i]; deck[i] = deck[j]; deck[j] = t; }
    tab = [[], [], [], [], [], [], []];
    for (i = 0; i < 7; i++) {
      for (j = 0; j <= i; j++) {
        var c = deck.pop();
        c.up = (j === i);
        tab[i].push(c);
      }
    }
    stock = deck;
    waste = []; found = [[], [], [], []]; sel = null; moves = 0; done = false; hist = [];
    t0 = new Date().getTime();
    render();
  }

  function pushHist() { hist.push({ tab: copy(tab), found: copy(found), stock: copy(stock), waste: copy(waste) }); if (hist.length > 30) hist.shift(); }
  function copy(o) { return W.json.parse(W.json.stringify(o)); }
  function undo() {
    if (!hist.length) return;
    var h = hist.pop();
    tab = h.tab; found = h.found; stock = h.stock; waste = h.waste;
    sel = null; render();
  }

  var CW = 62, CH = 86, GX = 70, TOPY = 108, OFF = 17;

  function cardHTML(c, x, y, extra) {
    var red = RED[c.s] ? '#c00000' : '#101010';
    if (!c.up) return '<div class="card back" style="left:' + x + 'px;top:' + y + 'px" ' + (extra || '') + '></div>';
    return '<div class="card" style="left:' + x + 'px;top:' + y + 'px;color:' + red + '" ' + (extra || '') + '>' +
      '<div class="rk">' + RANKS[c.r] + '</div><div class="st">' + c.s + '</div>' +
      '<div class="big">' + c.s + '</div></div>';
  }
  function slotHTML(x, y, extra) {
    return '<div class="slot" style="left:' + x + 'px;top:' + y + 'px" ' + (extra || '') + '></div>';
  }

  function render() {
    var html = '<div style="position:relative;width:482px;height:452px">';
    var f, i, j;
    /* 牌堆 */
    html += slotHTML(0, 0, 'data-stock="1"');
    if (stock.length) html += cardHTML({ s: '♠', r: 0, up: false }, 0, 0, 'data-stock="1"');
    /* 废牌堆（显示最后一张） */
    html += slotHTML(GX, 0);
    if (waste.length) {
      var wt = waste[waste.length - 1];
      html += cardHTML(wt, GX, 0, 'data-w="' + (waste.length - 1) + '"');
    }
    /* 基牌堆 */
    for (f = 0; f < 4; f++) {
      var fx = GX * (2 + f);
      html += slotHTML(fx, 0, 'data-f="' + f + '"');
      if (found[f].length) html += cardHTML(found[f][found[f].length - 1], fx, 0, 'data-f="' + f + '"');
    }
    /* 七列 */
    for (i = 0; i < 7; i++) {
      var cx = GX * i;
      html += slotHTML(cx, TOPY, 'data-tc="' + i + '"');
      for (j = 0; j < tab[i].length; j++) {
        html += cardHTML(tab[i][j], cx, TOPY + j * OFF, 'data-t="' + i + '" data-i="' + j + '"');
      }
    }
    html += '</div>';
    box.innerHTML = html;
    box.appendChild(status);
    bind();
    var fc = found[0].length + found[1].length + found[2].length + found[3].length;
    status.innerHTML = '步数：' + moves + '　基牌：' + fc + '/52' + (done ? '　<b>完成！</b>' : '');
  }

  function bind() {
    var cards = box.getElementsByTagName('div'), i;
    for (i = 0; i < cards.length; i++) {
      (function (el) {
        var cls = el.className || '';
        if (cls.indexOf('card') < 0 && cls.indexOf('slot') < 0) return;
        var ds = el.getAttribute('data-stock'), df = el.getAttribute('data-f'),
          dw = el.getAttribute('data-w'), dt = el.getAttribute('data-t'),
          di = el.getAttribute('data-i'), dtc = el.getAttribute('data-tc');
        if (ds) { el.onclick = function (e) { W.stop(e); drawStock(); }; return; }
        if (dtc != null) {
          el.onclick = function (e) {
            W.stop(e);
            if (sel) { moveToCol(sel, parseInt(dtc, 10)); sel = null; render(); }
          };
          return;
        }
        if (df != null) { el.onclick = function (e) { W.stop(e); clickCard({ from: 'f', f: parseInt(df, 10) }); }; return; }
        if (dw != null) { el.onclick = function (e) { W.stop(e); clickCard({ from: 'w', i: parseInt(dw, 10) }); }; return; }
        if (dt != null) {
          el.onclick = function (e) { W.stop(e); clickCard({ from: 't', t: parseInt(dt, 10), i: parseInt(di, 10) }); };
        }
      })(cards[i]);
    }
  }

  function drawStock() {
    if (done) return;
    pushHist();
    if (stock.length) {
      var c = stock.pop();
      c.up = true;
      waste.push(c);
    } else if (waste.length) {
      while (waste.length) { var w2 = waste.pop(); w2.up = false; stock.push(w2); }
    }
    moves++;
    render();
  }

  function topOf(src) {
    if (src.from === 'w') return waste[src.i];
    if (src.from === 'f') return found[src.f][found[src.f].length - 1];
    if (src.from === 't') return tab[src.t][src.i];
    return null;
  }

  function clickCard(src) {
    if (done) return;
    var c = topOf(src);
    if (!c || !c.up) { sel = null; render(); return; }
    if (!sel) { sel = src; renderSel(src); return; }

    /* 第二次点击：尝试移动 */
    moveTo(sel, src);
    sel = null;
    render();
  }

  function renderSel(src) {
    var cards = box.getElementsByTagName('div'), i;
    for (i = 0; i < cards.length; i++) if ((cards[i].className || '').indexOf('card') === 0) cards[i].style.outline = '';
    for (i = 0; i < cards.length; i++) {
      var el = cards[i];
      if (src.from === 't' && el.getAttribute('data-t') == src.t && el.getAttribute('data-i') == src.i) el.style.outline = '2px solid #ffff00';
      if (src.from === 'w' && el.getAttribute('data-w') == src.i) el.style.outline = '2px solid #ffff00';
    }
  }

  function canPut(card, onto, isFoundation) {
    if (!onto) return card.r === 0;
    if (isFoundation) return card.s === onto.s && card.r === onto.r + 1;
    return RED[card.s] !== RED[onto.s] && card.r === onto.r - 1;
  }

  function moveTo(src, dst) {
    if (dst.from === 'f') {
      var c0 = topOf(src);
      if (!c0) return;
      var pile0 = found[dst.f];
      if (canPut(c0, pile0[pile0.length - 1], true)) {
        pushHist();
        pile0.push(c0);
        removeSrc(src);
        moves++;
        checkWin();
      }
    } else if (dst.from === 't' || dst.from === 'w') {
      if (dst.from === 't') moveToCol(src, dst.t);
    }
  }

  /* 移到第 tIdx 列（可为空列，只收 K） */
  function moveToCol(src, tIdx) {
    if (src.from === 't' && src.t === tIdx) return;
    var c = topOf(src);
    if (!c) return;
    var pile2 = tab[tIdx];
    var onto = pile2[pile2.length - 1];
    if (onto ? !canPut(c, onto, false) : c.r !== 12) return;
    if (src.from === 't') {
      var run = tab[src.t].slice(src.i), k, okRun = true;
      for (k = 1; k < run.length; k++) if (!run[k].up || !canPut(run[k], run[k - 1], false)) okRun = false;
      if (!okRun) return;
      pushHist();
      for (k = 0; k < run.length; k++) pile2.push(run[k]);
      tab[src.t].length = src.i;
      var nx = tab[src.t][tab[src.t].length - 1];
      if (nx && !nx.up) nx.up = true;
    } else {
      pushHist();
      pile2.push(c);
      removeSrc(src);
    }
    moves++;
    checkWin();
  }

  function removeSrc(src) {
    if (src.from === 'w') { waste.length = src.i; return; }
    if (src.from === 'f') { found[src.f].pop(); return; }
    if (src.from === 't') {
      tab[src.t].length = src.i;
      var nx = tab[src.t][tab[src.t].length - 1];
      if (nx && !nx.up) nx.up = true;
    }
  }

  function checkWin() {
    if (found[0].length === 13 && found[1].length === 13 && found[2].length === 13 && found[3].length === 13) {
      done = true;
      var sec = Math.round((new Date().getTime() - t0) / 1000);
      W.gameStats.add('纸牌', true, Math.max(0, 1000 - moves * 5 - sec));
      W.alert('纸牌', '恭喜，全部收牌完成！\n步数 ' + moves + '，用时 ' + sec + ' 秒。');
    }
  }

  deal();
  return win;
};

/* ==================== 黑白棋 ==================== */
W.apps.reversi = function (opts) {
  var win = W.createWin({
    title: '黑白棋', app: 'reversi', w: 420, h: 470, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '游戏(G)', items: [
        { label: '新一局', fn: function () { reset(); } },
        { label: '悔棋', fn: function () { undo(); } },
        { label: '难度：简单', fn: function () { level = 0; } },
        { label: '难度：普通', fn: function () { level = 1; } },
        { label: '难度：困难', fn: function () { level = 2; } }
      ] },
      { label: '帮助(H)', items: [{ label: '规则', fn: function () { W.alert('黑白棋', '你执黑先行。点空位落子，必须夹住对方至少一子；\n被夹住的子会翻成你的颜色。两边都不能下时结束，\n子多的一方获胜。'); } }, { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'reversi' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  box.style.background = '#c0c0c0';
  win.body.appendChild(box);
  var info = W.el('div');
  info.style.marginBottom = '6px';
  info.style.fontSize = '12px';
  box.appendChild(info);
  var grid = W.el('div');
  grid.style.width = '320px';
  grid.style.height = '320px';
  box.appendChild(grid);

  var b = [], turn = 1, level = 1, over = false, hist = [];
  var DIRS = [[-1, -1], [-1, 0], [-1, 1], [0, -1], [0, 1], [1, -1], [1, 0], [1, 1]];

  function reset() {
    b = [];
    for (var i = 0; i < 64; i++) b.push(0);
    b[27] = 2; b[28] = 1; b[35] = 1; b[36] = 2;
    turn = 1; over = false; hist = [];
    draw();
  }

  function flips(i, p) {
    if (b[i] !== 0) return [];
    var r = Math.floor(i / 8), c = i % 8, out = [], d;
    for (d = 0; d < 8; d++) {
      var rr = r + DIRS[d][0], cc = c + DIRS[d][1], line = [];
      while (rr >= 0 && rr < 8 && cc >= 0 && cc < 8) {
        var j = rr * 8 + cc;
        if (b[j] === 3 - p) { line.push(j); }
        else if (b[j] === p) { out = out.concat(line); break; }
        else break;
        rr += DIRS[d][0]; cc += DIRS[d][1];
      }
    }
    return out;
  }

  function legal(p) {
    var out = [], i;
    for (i = 0; i < 64; i++) if (flips(i, p).length) out.push(i);
    return out;
  }

  function place(i, p) {
    var f = flips(i, p), k;
    if (!f.length) return false;
    hist.push({ b: b.slice(0), turn: turn });
    b[i] = p;
    for (k = 0; k < f.length; k++) b[f[k]] = p;
    turn = 3 - p;
    draw();
    if (!legal(turn).length) {
      if (!legal(3 - turn).length) { finish(); return true; }
      turn = 3 - turn;
      draw();
      if (turn === 2) setTimeout(ai, 260);
    } else if (turn === 2) setTimeout(ai, 260);
    return true;
  }

  function ai() {
    if (over || turn !== 2) return;
    var moves = legal(2);
    if (!moves.length) return;
    var pick = moves[0], i, j;
    /* 权重：角 100，边 8，其余 1；困难时看一步反制 */
    function weight(i2) {
      var r = Math.floor(i2 / 8), c = i2 % 8;
      if ((r === 0 || r === 7) && (c === 0 || c === 7)) return 100;
      if (r === 0 || r === 7 || c === 0 || c === 7) return 8;
      return 1;
    }
    var best = -1e9;
    for (i = 0; i < moves.length; i++) {
      var sc = weight(moves[i]) * 10 + flips(moves[i], 2).length;
      if (level >= 1) {
        var nb = b.slice(0);
        nb[moves[i]] = 2;
        var f = flips(moves[i], 2);
        for (j = 0; j < f.length; j++) nb[f[j]] = 2;
        var danger = 0, mm = [];
        for (j = 0; j < 64; j++) if (nb[j] === 0) {
          var saveB = b; b = nb;
          var ff = flips(j, 1);
          b = saveB;
          if (ff.length) danger += ff.length * weight(j);
        }
        sc -= danger * (level === 2 ? 1 : 0.3);
      }
      if (sc > best) { best = sc; pick = moves[i]; }
    }
    place(pick, 2);
  }

  function finish() {
    over = true;
    var bl = 0, wh = 0, i;
    for (i = 0; i < 64; i++) { if (b[i] === 1) bl++; if (b[i] === 2) wh++; }
    var won = bl > wh;
    W.gameStats.add('黑白棋', won, bl - wh > 0 ? bl : 0);
    draw();
    W.alert('黑白棋', '对局结束。\n你（黑）：' + bl + '　电脑（白）：' + wh + '\n' + (won ? '你赢了！' : (bl === wh ? '平局。' : '电脑赢了。')));
  }

  function undo() {
    if (!hist.length) return;
    var h = hist.pop();
    b = h.b; turn = h.turn; over = false;
    draw();
  }

  function draw() {
    var html = '', i;
    var moves = legal(turn);
    for (i = 0; i < 64; i++) {
      var bg = '#008000', mark = '';
      if (b[i] === 1) mark = '<span style="display:block;width:26px;height:26px;border-radius:13px;background:#000;margin:3px"></span>';
      else if (b[i] === 2) mark = '<span style="display:block;width:26px;height:26px;border-radius:13px;background:#fff;margin:3px"></span>';
      else if (turn === 1 && !over && W.idx(moves, i) >= 0) mark = '<span style="display:block;width:8px;height:8px;background:#ffff00;margin:12px"></span>';
      html += '<div class="rv" data-i="' + i + '" style="float:left;width:38px;height:38px;background:' + bg + ';border:1px solid #004000;cursor:pointer">' + mark + '</div>';
    }
    grid.innerHTML = html;
    var ds = grid.getElementsByTagName('div'), k;
    for (k = 0; k < ds.length; k++) {
      (function (d) {
        d.onclick = function () {
          if (over || turn !== 1) return;
          place(parseInt(d.getAttribute('data-i'), 10), 1);
        };
      })(ds[k]);
    }
    var bl = 0, wh = 0;
    for (i = 0; i < 64; i++) { if (b[i] === 1) bl++; if (b[i] === 2) wh++; }
    info.innerHTML = '你（黑）' + bl + '　:　' + wh + '（白）电脑　' + (over ? '　— 结束' : (turn === 1 ? '　— 该你下' : '　— 电脑思考中…'));
  }

  reset();
  return win;
};

/* ==================== 俄罗斯方块 ==================== */
W.apps.tetris = function (opts) {
  var win = W.createWin({
    title: '俄罗斯方块', app: 'tetris', w: 400, h: 520, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '游戏(G)', items: [
        { label: '新游戏', fn: function () { reset(); } },
        { label: '暂停 / 继续', key: 'P', fn: function () { paused = !paused; } }
      ] },
      { label: '帮助(H)', items: [{ label: '操作说明', fn: function () { W.alert('俄罗斯方块', '← → 左右移动，↑ 旋转，↓ 加速下落，\n空格直接落底，P 暂停。\n\n消一行 100 分、两行 300、三行 600、四行 1000，都乘当前等级；\n每消 10 行升一级。'); } }, { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'tetris' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var info = W.el('div');
  info.style.fontSize = '12px';
  info.style.marginBottom = '4px';
  box.appendChild(info);
  var view = W.el('div');
  view.style.background = '#000';
  view.style.width = '200px';
  view.style.height = '400px';
  view.style.position = 'relative';
  box.appendChild(view);

  var COLS = 10, ROWS = 20, CS = 20;
  var grid = [], cur = null, paused = false, over = false, timer = null;
  var score = 0, lines = 0, level = 1, nextPiece = 0;
  var SHAPES = [
    [[1, 1, 1, 1]],
    [[1, 1], [1, 1]],
    [[0, 1, 0], [1, 1, 1]],
    [[1, 0, 0], [1, 1, 1]],
    [[0, 0, 1], [1, 1, 1]],
    [[1, 1, 0], [0, 1, 1]],
    [[0, 1, 1], [1, 1, 0]]
  ];
  var COLORS = ['#00ffff', '#ffff00', '#ff00ff', '#0000ff', '#ff8000', '#00ff00', '#ff0000'];

  function newPiece() {
    var k = nextPiece;
    nextPiece = Math.floor(Math.random() * 7);
    var sh = SHAPES[k], rows = [], i, j;
    for (i = 0; i < sh.length; i++) rows.push(sh[i].slice(0));
    return { cells: rows, x: Math.floor((COLS - rows[0].length) / 2), y: 0, c: COLORS[k] };
  }

  function reset() {
    grid = [];
    for (var i = 0; i < ROWS * COLS; i++) grid.push(0);
    score = 0; lines = 0; level = 1; over = false; paused = false;
    nextPiece = Math.floor(Math.random() * 7);
    cur = newPiece();
    startTimer();
    draw();
  }

  function startTimer() {
    if (timer) clearInterval(timer);
    var iv = Math.max(90, 500 - (level - 1) * 40);
    timer = setInterval(tick, iv);
  }

  function collide(pc, nx, ny, cells) {
    var cells2 = cells || pc.cells, i, j;
    for (i = 0; i < cells2.length; i++) {
      for (j = 0; j < cells2[i].length; j++) {
        if (!cells2[i][j]) continue;
        var x = nx + j, y = ny + i;
        if (x < 0 || x >= COLS || y >= ROWS) return true;
        if (y >= 0 && grid[y * COLS + x]) return true;
      }
    }
    return false;
  }

  function tick() {
    if (paused || over || !cur) return;
    if (!collide(cur, cur.x, cur.y + 1)) cur.y++;
    else { lock(); }
    draw();
  }

  function lock() {
    var i, j;
    for (i = 0; i < cur.cells.length; i++) for (j = 0; j < cur.cells[i].length; j++) {
      if (!cur.cells[i][j]) continue;
      var x = cur.x + j, y = cur.y + i;
      if (y < 0) continue;
      grid[y * COLS + x] = cur.c;
    }
    /* 消行 */
    var cleared = 0, r, c;
    for (r = ROWS - 1; r >= 0; r--) {
      var full = true;
      for (c = 0; c < COLS; c++) if (!grid[r * COLS + c]) full = false;
      if (full) {
        cleared++;
        for (var k = r; k > 0; k--) for (c = 0; c < COLS; c++) grid[k * COLS + c] = grid[(k - 1) * COLS + c];
        for (c = 0; c < COLS; c++) grid[c] = 0;
        r++;
      }
    }
    if (cleared) {
      var pts = [0, 100, 300, 600, 1000][cleared] * level;
      score += pts;
      lines += cleared;
      var nl = Math.floor(lines / 10) + 1;
      if (nl !== level) { level = nl; startTimer(); }
    }
    cur = newPiece();
    if (collide(cur, cur.x, cur.y)) {
      over = true;
      W.gameStats.add('俄罗斯方块', false, score);
      W.alert('俄罗斯方块', '游戏结束！得分 ' + score + '，消行 ' + lines + '，等级 ' + level + '。');
    }
  }

  function rotate() {
    var sh = cur.cells, rows = sh.length, cols = sh[0].length, out = [], i, j;
    for (i = 0; i < cols; i++) { out.push([]); for (j = 0; j < rows; j++) out[i].push(sh[rows - 1 - j][i]); }
    /* 贴边自动挪 */
    var tries = [0, -1, 1, -2, 2], t;
    for (t = 0; t < tries.length; t++) {
      if (!collide(cur, cur.x + tries[t], cur.y, out)) { cur.cells = out; cur.x += tries[t]; return; }
    }
  }

  function draw() {
    var html = '', r, c, i, j;
    var cellsHTML = [];
    for (r = 0; r < ROWS; r++) for (c = 0; c < COLS; c++) cellsHTML.push(grid[r * COLS + c]);
    if (cur) {
      for (i = 0; i < cur.cells.length; i++) for (j = 0; j < cur.cells[i].length; j++) {
        if (cur.cells[i][j]) {
          var y = cur.y + i, x = cur.x + j;
          if (y >= 0 && y < ROWS) cellsHTML[y * COLS + x] = cur.c;
        }
      }
    }
    for (r = 0; r < ROWS; r++) {
      for (c = 0; c < COLS; c++) {
        var col = cellsHTML[r * COLS + c];
        html += '<div style="position:absolute;left:' + (c * CS) + 'px;top:' + (r * CS) + 'px;width:' + (CS - 1) + 'px;height:' + (CS - 1) + 'px;background:' + (col || '#101010') + ';border:1px solid ' + (col ? '#fff' : '#202020') + '"></div>';
      }
    }
    view.innerHTML = html;
    info.innerHTML = '得分 ' + score + '　消行 ' + lines + '　等级 ' + level + (paused ? '　<b>已暂停</b>' : '');
  }

  W.on(document, 'keydown', function (e) {
    e = e || window.event;
    if (W.activeWin !== win || over) return;
    var k = e.keyCode;
    if (k === 37) { if (!collide(cur, cur.x - 1, cur.y)) cur.x--; draw(); }
    if (k === 39) { if (!collide(cur, cur.x + 1, cur.y)) cur.x++; draw(); }
    if (k === 38) { rotate(); draw(); }
    if (k === 40) { if (!collide(cur, cur.x, cur.y + 1)) cur.y++; draw(); }
    if (k === 32) { while (!collide(cur, cur.x, cur.y + 1)) cur.y++; lock(); draw(); }
    if (k === 80) { paused = !paused; draw(); }
    if (k >= 37 && k <= 40) { if (e.preventDefault) e.preventDefault(); }
  });

  win.onClose = function () { if (timer) clearInterval(timer); return true; };
  reset();
  return win;
};

/* ==================== 贪吃蛇 ==================== */
W.apps.snake = function (opts) {
  var win = W.createWin({
    title: '贪吃蛇', app: 'snake', w: 630, h: 470, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '游戏(G)', items: [
        { label: '新游戏', fn: function () { reset(); } },
        { label: '暂停 / 继续', key: 'P', fn: function () { paused = !paused; } }
      ] },
      { label: '帮助(H)', items: [{ label: '操作说明', fn: function () { W.alert('贪吃蛇', '30×20 方格。←→↑↓ 转向（不能原地掉头），P 暂停。\n撞墙或撞自己就结束。吃一个食物加 10 分、身子长一格。'); } }, { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'snake' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var info = W.el('div');
  info.style.fontSize = '12px';
  info.style.marginBottom = '4px';
  box.appendChild(info);
  var view = W.el('div');
  view.style.background = '#000';
  view.style.position = 'relative';
  view.style.width = '600px';
  view.style.height = '400px';
  box.appendChild(view);

  var COLS = 30, ROWS = 20, CS = 20;
  var snake = [], dir = { x: 1, y: 0 }, food = { x: 5, y: 5 }, timer = null, paused = false, started = false, over = false, score = 0;

  function reset() {
    snake = [{ x: 5, y: 10 }, { x: 4, y: 10 }, { x: 3, y: 10 }];
    dir = { x: 1, y: 0 };
    score = 0; over = false; paused = false; started = false;
    placeFood();
    if (timer) clearInterval(timer);
    timer = setInterval(tick, 150);
    draw();
  }
  function placeFood() {
    var ok = false;
    while (!ok) {
      food = { x: Math.floor(Math.random() * COLS), y: Math.floor(Math.random() * ROWS) };
      ok = true;
      for (var i = 0; i < snake.length; i++) if (snake[i].x === food.x && snake[i].y === food.y) ok = false;
    }
  }
  function tick() {
    if (!started || paused || over) return;
    var head = { x: snake[0].x + dir.x, y: snake[0].y + dir.y };
    if (head.x < 0 || head.x >= COLS || head.y < 0 || head.y >= ROWS) return end();
    for (var i = 0; i < snake.length; i++) if (snake[i].x === head.x && snake[i].y === head.y) return end();
    snake.unshift(head);
    if (head.x === food.x && head.y === food.y) { score += 10; placeFood(); }
    else snake.pop();
    draw();
  }
  function end() {
    over = true;
    clearInterval(timer);
    W.gameStats.add('贪吃蛇', false, score);
    W.alert('贪吃蛇', '游戏结束！得分 ' + score + '。');
    draw();
  }
  function draw() {
    var html = '<div style="position:absolute;left:' + (food.x * CS) + 'px;top:' + (food.y * CS) + 'px;width:18px;height:18px;background:#ff0000"></div>', i;
    for (i = 0; i < snake.length; i++) {
      html += '<div style="position:absolute;left:' + (snake[i].x * CS) + 'px;top:' + (snake[i].y * CS) + 'px;width:18px;height:18px;background:' + (i === 0 ? '#ffffff' : '#00c000') + '"></div>';
    }
    view.innerHTML = html;
    info.innerHTML = '得分 ' + score + '　长度 ' + snake.length +
      (!started ? '　<b>按方向键开始</b>' : '') + (paused ? '　<b>已暂停</b>' : '') + (over ? '　<b>已结束</b>' : '');
  }

  W.on(document, 'keydown', function (e) {
    e = e || window.event;
    if (W.activeWin !== win) return;
    var k = e.keyCode;
    if (k >= 37 && k <= 40 && !over) { started = true; paused = false; }
    if (k === 37 && dir.x !== 1) dir = { x: -1, y: 0 };
    if (k === 39 && dir.x !== -1) dir = { x: 1, y: 0 };
    if (k === 38 && dir.y !== 1) dir = { x: 0, y: -1 };
    if (k === 40 && dir.y !== -1) dir = { x: 0, y: 1 };
    if (k === 80) paused = !paused;
    if (k >= 37 && k <= 40) { if (e.preventDefault) e.preventDefault(); }
  });
  win.onClose = function () { if (timer) clearInterval(timer); return true; };
  reset();
  return win;
};