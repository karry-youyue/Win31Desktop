/* ==========================================================================
   Win31Web · apps7.js
   web.8 批次：麻将（配对消除）、斗地主、辅助功能（高对比配色 / 粘滞键）
   纯前端，无外部请求；对局数据只在本浏览器里。
   ========================================================================== */

/* --------------------------------------------------------------- 麻将配对 */
W.apps.mahjong = function (opts) {
  var win = W.createWin({
    title: '麻将', app: 'mahjong', w: 640, h: 560, mem: 120,
    x: opts && opts.x, y: opts && opts.y, resizable: true,
    menu: [
      { label: '游戏(G)', items: [
        { label: '新一局', key: 'F2', fn: function () { newGame(); } },
        { label: '提示', key: 'H', fn: function () { hint(); } },
        { label: '重洗剩余牌', fn: function () { reshuffle(); } },
        { label: '关闭', key: 'Alt+F4', fn: function () { win.close(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '玩法', fn: function () { rules(); } },
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'mahjong' }); } }
      ] }
    ]
  });

  var box = W.el('div');
  box.style.cssText = 'position:relative;height:100%;background:#0a5c36;overflow:hidden;';
  win.body.appendChild(box);
  var stage = W.el('div');
  stage.style.cssText = 'position:absolute;left:0;top:0;right:0;bottom:20px;overflow:auto;';
  box.appendChild(stage);
  var bar = W.el('div');
  bar.style.cssText = 'position:absolute;left:6px;right:6px;bottom:3px;color:#fff;font-size:11px;';
  box.appendChild(bar);

  var KINDS = [], i, j;
  for (i = 1; i <= 9; i++) KINDS.push(i + '万');
  for (i = 1; i <= 9; i++) KINDS.push(i + '条');
  for (i = 1; i <= 9; i++) KINDS.push(i + '筒');
  var HONOR = ['东', '南', '西', '北', '中', '发', '白'];
  for (i = 0; i < HONOR.length; i++) KINDS.push(HONOR[i]);
  KINDS.push('梅');
  KINDS.push('兰');              /* 36 种 × 4 张 = 144 */

  var layout = [], tiles = [], order = [], plan = [], left = 0, sel = [], t0 = 0, hintPair = null, won = false;
  var TW = 44, TH = 54, DZ = 6;
  function metrics() {
    var avail = (win.w || 640) - 26;
    var tw = Math.floor(avail / 12.6);
    if (tw > 44) tw = 44;
    if (tw < 24) tw = 24;
    TW = tw; TH = Math.round(tw * 1.24); DZ = tw > 36 ? 6 : 4;
  }

  function key(x, y, z) { return x + ',' + y + ',' + z; }

  function buildLayout() {
    var a = [], x, y;
    for (y = 0; y < 7; y++) for (x = 0; x < 12; x++) a.push({ x: x, y: y, z: 0 });
    for (y = 1; y <= 4; y++) for (x = 1; x <= 10; x++) a.push({ x: x, y: y, z: 1 });
    for (y = 2; y <= 3; y++) for (x = 2; x <= 9; x++) a.push({ x: x, y: y, z: 2 });
    for (x = 4; x <= 7; x++) a.push({ x: x, y: 2, z: 3 });
    return a;
  }

  function isFree(p, occ) {
    if (occ[key(p.x, p.y, p.z + 1)]) return false;
    var l = occ[key(p.x - 1, p.y, p.z)], r = occ[key(p.x + 1, p.y, p.z)];
    return !l || !r;
  }

  /* 反向生成：先随机找出一个“能全部消掉”的顺序，再按这个顺序发牌 → 保证有解 */
  function generate() {
    var attempt, occ, remain, seq, ok;
    for (attempt = 0; attempt < 80; attempt++) {
      occ = {}; remain = []; seq = []; ok = true;
      for (i = 0; i < layout.length; i++) { occ[key(layout[i].x, layout[i].y, layout[i].z)] = 1; remain.push(layout[i]); }
      while (remain.length) {
        var freeList = [];
        for (i = 0; i < remain.length; i++) if (isFree(remain[i], occ)) freeList.push(i);
        if (freeList.length < 2) { ok = false; break; }
        var a = freeList[Math.floor(Math.random() * freeList.length)], pa = remain[a];
        remain.splice(a, 1);
        var freeList2 = [];
        for (i = 0; i < remain.length; i++) if (isFree(remain[i], occ)) freeList2.push(i);
        if (!freeList2.length) { ok = false; break; }
        var b = freeList2[Math.floor(Math.random() * freeList2.length)], pb = remain[b];
        remain.splice(b, 1);
        delete occ[key(pa.x, pa.y, pa.z)];
        delete occ[key(pb.x, pb.y, pb.z)];
        seq.push([pa, pb]);
      }
      if (ok && !remain.length) { order = seq; return true; }
    }
    return false;
  }

  function newGame() {
    layout = buildLayout();
    if (!generate()) { W.alert('麻将', '布局生成失败，请再点一次新一局。'); return; }
    /* 分配牌面：按消牌顺序依次给一对同种牌 */
    var pool = [], k;
    for (k = 0; k < KINDS.length; k++) { pool.push(k); pool.push(k); }   /* 每种两对 */
    for (i = pool.length - 1; i > 0; i--) { j = Math.floor(Math.random() * (i + 1)); var t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
    tiles = [];
    for (i = 0; i < order.length; i++) {
      var kind = pool.pop();
      order[i][0].kind = kind; order[i][1].kind = kind;
    }
    for (i = 0; i < layout.length; i++) { layout[i].alive = 1; layout[i].el = null; }
    plan = [];
    for (i = 0; i < order.length; i++) plan.push([order[i][0], order[i][1]]);
    left = layout.length; sel = []; hintPair = null; won = false;
    t0 = new Date().getTime();
    render();
  }

  function occMap() {
    var occ = {}, n;
    for (n = 0; n < layout.length; n++) if (layout[n].alive) occ[key(layout[n].x, layout[n].y, layout[n].z)] = 1;
    return occ;
  }

  function render() {
    metrics();
    var occ = occMap(), html = '', maxX = 12, maxY = 7, n, p;
    for (n = 0; n < layout.length; n++) {
      p = layout[n];
      if (!p.alive) continue;
      var l = p.x * (TW - 2) - p.z * DZ, t = p.y * (TH - 2) - p.z * DZ;
      var f = isFree(p, occ), isSel = (sel.length === 1 && sel[0] === p);
      var cls = 'mj' + (f ? ' free' : '') + (isSel ? ' sel' : '') + (hintPair && (hintPair[0] === p || hintPair[1] === p) ? ' hint' : '');
      html += '<div class="' + cls + '" data-i="' + n + '" style="left:' + l + 'px;top:' + t + 'px;width:' + TW +
        'px;height:' + TH + 'px;line-height:' + TH + 'px;font-size:' + Math.max(10, Math.round(TW * 0.35)) +
        'px;z-index:' + (p.z * 100 + p.y * 10) + '">' +
        '<span style="line-height:' + TH + 'px">' + KINDS[p.kind] + '</span></div>';
    }
    stage.innerHTML = '<div style="position:relative;width:' + (maxX * (TW - 2) + 20) + 'px;height:' +
      (maxY * (TH - 2) + 20) + 'px">' + html + '</div>';

    var els = stage.getElementsByTagName('div'), k;
    for (k = 0; k < els.length; k++) {
      (function (el) {
        var idx = el.getAttribute && el.getAttribute('data-i');
        if (idx === null || idx === undefined || idx === '') return;
        el.onclick = function () { clickTile(parseInt(idx, 10)); };
      })(els[k]);
    }
    var sec = Math.floor((new Date().getTime() - t0) / 1000);
    bar.innerHTML = '剩余 ' + left + ' 张　用时 ' + Math.floor(sec / 60) + ':' + (sec % 60 < 10 ? '0' : '') + (sec % 60) +
      '　（灰暗的牌被压住或左右都堵住，不能点）';
  }

  function clickTile(i) {
    var p = layout[i];
    if (!p || !p.alive) return;
    var occ = occMap();
    if (!isFree(p, occ)) { W.toast('麻将：这张牌被压住或左右都堵住了'); return; }
    hintPair = null;
    if (sel.length === 1 && sel[0] === p) { sel = []; render(); return; }
    if (!sel.length) { sel = [p]; render(); return; }
    var q = sel[0];
    if (q.kind !== p.kind) {
      W.toast('麻将：要选两张一模一样的牌');
      sel = [p]; render(); return;
    }
    q.alive = 0; p.alive = 0; left -= 2; sel = [];
    render();
    if (left === 0) {
      won = true;
      var sec = Math.floor((new Date().getTime() - t0) / 1000);
      W.alert('麻将', '全部消完，恭喜！\n用时 ' + Math.floor(sec / 60) + ' 分 ' + (sec % 60) + ' 秒。');
    }
  }

  function findPair() {
    var occ = occMap(), n, m, list = [], q;
    /* 先按生成解法找：跟着它走一定能消完 */
    for (q = 0; q < plan.length; q++) {
      var a = plan[q][0], b = plan[q][1];
      if (a.alive && b.alive && isFree(a, occ) && isFree(b, occ)) return [a, b];
    }
    for (n = 0; n < layout.length; n++) {
      if (!layout[n].alive || !isFree(layout[n], occ)) continue;
      list.push(layout[n]);
    }
    for (n = 0; n < list.length; n++) for (m = n + 1; m < list.length; m++) {
      if (list[n].kind === list[m].kind) return [list[n], list[m]];
    }
    return null;
  }

  function hint() {
    var pr = findPair();
    if (!pr) { W.alert('麻将', '现在没有可消的对子，试试「游戏 → 重洗剩余牌」。'); return; }
    hintPair = pr; sel = []; render();
  }

  function reshuffle() {
    if (left <= 0) return;
    var alive = [], pool = [], n;
    for (n = 0; n < layout.length; n++) if (layout[n].alive) { alive.push(layout[n]); pool.push(layout[n].kind); }
    for (n = pool.length - 1; n > 0; n--) { var k2 = Math.floor(Math.random() * (n + 1)), t = pool[n]; pool[n] = pool[k2]; pool[k2] = t; }
    for (n = 0; n < alive.length; n++) alive[n].kind = pool[n];
    sel = []; hintPair = null; render();
    W.toast('麻将：剩余牌已重洗');
  }

  function rules() {
    W.alert('麻将 - 玩法',
      '目标：把 144 张牌两两配对全部消掉。\n\n' +
      '· 只能消“一模一样”的两张（同一种牌）。\n' +
      '· 牌要“能动”：上面没有压着别的牌，且左右至少有一边是空的。\n' +
      '· 灰色、颜色发暗的牌暂时不能点。\n' +
      '· 卡住了用「游戏 → 提示」找一对，或用「重洗剩余牌」换排列。\n' +
      '· 每一局都是先算好解法再发牌，理论上一定能消完。');
  }

  newGame();
  win.data.mjApi = {
    state: function () { return { left: left, total: layout.length, sel: sel.length }; },
    freeCount: function () { var occ = occMap(), n, c = 0; for (n = 0; n < layout.length; n++) if (layout[n].alive && isFree(layout[n], occ)) c++; return c; },
    findPair: function () { var p = findPair(); return p ? 1 : 0; },
    click: function (i) { clickTile(i); },
    planSolve: function () {
      var n = 0, q;
      for (q = 0; q < plan.length && left > 0; q++) {
        var a = plan[q][0], b = plan[q][1];
        if (!a.alive || !b.alive) continue;
        clickTile(layout.indexOf(a));
        clickTile(layout.indexOf(b));
        n++;
      }
      return { left: left, steps: n };
    },
    autoSolve: function (limit) {
      var n = 0, pr;
      while ((pr = findPair()) && n < (limit || 200)) {
        clickTile(layout.indexOf(pr[0]));
        clickTile(layout.indexOf(pr[1]));
        n++;
      }
      return { left: left, steps: n };
    },
    newGame: newGame
  };
  return win;
};

/* ------------------------------------------------------------------ 斗地主 */
W.apps.doudizhu = function (opts) {
  var win = W.createWin({
    title: '斗地主', app: 'doudizhu', w: 780, h: 600, mem: 140,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '游戏(G)', items: [
        { label: '新一局', key: 'F2', fn: function () { newGame(); } },
        { label: '提示', fn: function () { hint(); } },
        { label: '关闭', key: 'Alt+F4', fn: function () { win.close(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '规则', fn: function () { rules(); } },
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'doudizhu' }); } }
      ] }
    ]
  });

  var box = W.el('div');
  box.style.cssText = 'position:relative;height:100%;background:#0a5c36;overflow:hidden;';
  win.body.appendChild(box);
  var tableEl = W.el('div');
  tableEl.style.cssText = 'position:absolute;left:0;top:0;right:0;bottom:96px;';
  box.appendChild(tableEl);
  var myHandEl = W.el('div');
  myHandEl.style.cssText = 'position:absolute;left:0;right:0;bottom:32px;height:64px;';
  box.appendChild(myHandEl);
  var btnBar = W.el('div');
  btnBar.style.cssText = 'position:absolute;right:8px;bottom:4px;';
  box.appendChild(btnBar);
  var msgEl = W.el('div');
  msgEl.style.cssText = 'position:absolute;left:8px;bottom:6px;color:#fff;font-size:12px;max-width:420px;';
  box.appendChild(msgEl);

  var RANKS = ['3', '4', '5', '6', '7', '8', '9', '10', 'J', 'Q', 'K', 'A', '2', '小王', '大王'];
  var SUITS = ['♠', '♥', '♦', '♣'];

  var hands = [[], [], []], bottom = [], landlord = -1, turn = 0, lastPlay = null, lastPlayer = -1;
  var phase = 'bid', bidCount = 0, bidder = 0, started = false, over = false;
  var sel = [], passCount = 0, msg = '';

  function rankOf(c) { return c.v; }
  function txt(v) { return v <= 15 ? RANKS[v - 3] : (v === 16 ? '小王' : '大王'); }

  function makeDeck() {
    var d = [], s, r;
    for (r = 3; r <= 15; r++) for (s = 0; s < 4; s++) d.push({ v: r, s: s, id: r * 10 + s });
    d.push({ v: 16, s: 4, id: 200 });
    d.push({ v: 17, s: 4, id: 201 });
    return d;
  }
  function shuffle(a) {
    var i, j, t;
    for (i = a.length - 1; i > 0; i--) { j = Math.floor(Math.random() * (i + 1)); t = a[i]; a[i] = a[j]; a[j] = t; }
  }
  function sortHand(h) { h.sort(function (a, b) { return b.v - a.v || a.s - b.s; }); }

  function newGame() {
    var deck = makeDeck(), i;
    shuffle(deck);
    hands = [[], [], []]; 
    for (i = 0; i < 51; i++) hands[i % 3].push(deck[i]);
    bottom = deck.slice(51);
    for (i = 0; i < 3; i++) sortHand(hands[i]);
    landlord = -1; phase = 'bid'; bidCount = 0; bidder = 0; turn = 0;
    lastPlay = null; lastPlayer = -1; sel = []; passCount = 0; over = false; started = false;
    msg = '轮到你叫地主，要不要？';
    render();
  }

  /* ---- 牌型识别 ---- */
  function counts(cs) {
    var m = {}, i, v;
    for (i = 0; i < cs.length; i++) { v = cs[i].v; m[v] = (m[v] || 0) + 1; }
    return m;
  }
  function sortedVals(m) {
    var a = [], k;
    for (k in m) if (m.hasOwnProperty(k)) a.push(parseInt(k, 10));
    a.sort(function (x, y) { return x - y; });
    return a;
  }
  function consecutive(vs) {
    var i;
    for (i = 1; i < vs.length; i++) if (vs[i] !== vs[i - 1] + 1) return false;
    return true;
  }
  function allEq(m, vs, n) {
    var i;
    for (i = 0; i < vs.length; i++) if (m[vs[i]] !== n) return false;
    return true;
  }

  function parse(cs) {
    var n = cs.length, m = counts(cs), vs = sortedVals(m), i, k, runs, r, extra, j;
    if (!n) return null;
    if (n === 1) return { t: 'single', n: 1, v: vs[0] };
    if (n === 2) {
      if (vs.length === 2 && m[16] === 1 && m[17] === 1) return { t: 'rocket', n: 2, v: 99 };
      if (vs.length === 1 && m[vs[0]] === 2) return { t: 'pair', n: 2, v: vs[0] };
      return null;
    }
    if (n === 3 && vs.length === 1) return { t: 'trio', n: 3, v: vs[0] };
    if (n === 4 && vs.length === 1) return { t: 'bomb', n: 4, v: vs[0] };
    if (n === 4 && vs.length === 2) {
      if (m[vs[0]] === 3) return { t: 'trio1', n: 4, v: vs[0] };
      if (m[vs[1]] === 3) return { t: 'trio1', n: 4, v: vs[1] };
      return null;
    }
    if (n === 5 && vs.length === 2) {
      if (m[vs[0]] === 3 && m[vs[1]] === 2) return { t: 'trio2', n: 5, v: vs[0] };
      if (m[vs[1]] === 3 && m[vs[0]] === 2) return { t: 'trio2', n: 5, v: vs[1] };
      return null;
    }
    /* 顺子：5 张以上连续单牌，2 和王不能进 */
    if (n >= 5 && vs.length === n && consecutive(vs) && vs[n - 1] <= 14) {
      return { t: 'straight', n: n, v: vs[n - 1], k: n };
    }
    /* 连对：3 对以上连续 */
    if (n >= 6 && n % 2 === 0 && vs.length === n / 2 && allEq(m, vs, 2) && consecutive(vs) && vs[vs.length - 1] <= 14) {
      return { t: 'pairs', n: n, v: vs[vs.length - 1], k: vs.length };
    }
    /* 飞机：连续三张 */
    runs = [];
    for (i = 0; i < vs.length; i++) {
      if (m[vs[i]] < 3 || vs[i] > 14) continue;
      if (runs.length && vs[i] === runs[runs.length - 1][runs[runs.length - 1].length - 1] + 1) runs[runs.length - 1].push(vs[i]);
      else runs.push([vs[i]]);
    }
    for (r = 0; r < runs.length; r++) {
      var run = runs[r];
      for (k = run.length; k >= 2; k--) {
        var tail = run.slice(run.length - k);
        extra = n - 3 * k;
        if (extra === 0 && n === 3 * k) return { t: 'plane', n: n, v: tail[k - 1], k: k };
        if (extra === k && n === 4 * k) return { t: 'plane1', n: n, v: tail[k - 1], k: k };
        if (extra === 2 * k && n === 5 * k) return { t: 'plane2', n: n, v: tail[k - 1], k: k };
      }
    }
    return null;
  }

  function canBeat(a, b) {
    if (!a) return false;
    if (!b) return true;
    if (a.t === 'rocket') return true;
    if (b.t === 'rocket') return false;
    if (a.t === 'bomb' && b.t !== 'bomb') return true;
    if (b.t === 'bomb' && a.t !== 'bomb') return false;
    if (a.t !== b.t) return false;
    if (a.n !== b.n) return false;
    return a.v > b.v;
  }

  /* ---- 走法生成 ---- */
  function genPlays(hand, last) {
    var out = [], m = counts(hand), vs = sortedVals(m), i, j, k, n;
    var byV = {};
    for (i = 0; i < vs.length; i++) {
      byV[vs[i]] = [];
      for (j = 0; j < hand.length; j++) if (hand[j].v === vs[i]) byV[vs[i]].push(hand[j]);
    }
    function push(cs) {
      var p = parse(cs);
      if (p && canBeat(p, last)) out.push({ cards: cs, p: p });
    }
    /* 单、对、三 */
    for (i = 0; i < vs.length; i++) {
      push([byV[vs[i]][0]]);
      if (byV[vs[i]].length >= 2) push([byV[vs[i]][0], byV[vs[i]][1]]);
      if (byV[vs[i]].length >= 3) {
        push([byV[vs[i]][0], byV[vs[i]][1], byV[vs[i]][2]]);
        /* 三带一 / 三带二 */
        for (j = 0; j < vs.length; j++) {
          if (j === i) continue;
          push([byV[vs[i]][0], byV[vs[i]][1], byV[vs[i]][2], byV[vs[j]][0]]);
          if (byV[vs[j]].length >= 2) push([byV[vs[i]][0], byV[vs[i]][1], byV[vs[i]][2], byV[vs[j]][0], byV[vs[j]][1]]);
        }
      }
      if (byV[vs[i]].length === 4) push([byV[vs[i]][0], byV[vs[i]][1], byV[vs[i]][2], byV[vs[i]][3]]);
    }
    /* 火箭 */
    if (m[16] && m[17]) push([byV[16][0], byV[17][0]]);
    /* 顺子 */
    for (i = 0; i < vs.length; i++) {
      if (vs[i] > 14) continue;
      for (n = 5; i + n - 1 < vs.length; n++) {
        var ok = true, cs = [];
        for (k = 0; k < n; k++) {
          if (vs[i + k] !== vs[i] + k || vs[i + k] > 14) { ok = false; break; }
          cs.push(byV[vs[i + k]][0]);
        }
        if (!ok) break;
        push(cs);
      }
    }
    /* 连对 */
    for (i = 0; i < vs.length; i++) {
      if (vs[i] > 14 || byV[vs[i]].length < 2) continue;
      for (n = 3; i + n - 1 < vs.length; n++) {
        var ok2 = true, cs2 = [];
        for (k = 0; k < n; k++) {
          if (vs[i + k] !== vs[i] + k || vs[i + k] > 14 || byV[vs[i + k]].length < 2) { ok2 = false; break; }
          cs2.push(byV[vs[i + k]][0]); cs2.push(byV[vs[i + k]][1]);
        }
        if (!ok2) break;
        push(cs2);
      }
    }
    /* 飞机（不带牌 / 带单 / 带对） */
    for (i = 0; i < vs.length; i++) {
      if (vs[i] > 14 || byV[vs[i]].length < 3) continue;
      for (n = 2; i + n - 1 < vs.length; n++) {
        var ok3 = true, base = [];
        for (k = 0; k < n; k++) {
          if (vs[i + k] !== vs[i] + k || vs[i + k] > 14 || byV[vs[i + k]].length < 3) { ok3 = false; break; }
          base.push(byV[vs[i + k]][0]); base.push(byV[vs[i + k]][1]); base.push(byV[vs[i + k]][2]);
        }
        if (!ok3) break;
        push(base);
        /* 带 n 张单牌：取最小的几张 */
        var rest = [], si;
        for (si = 0; si < hand.length; si++) if (hand[si].v < vs[i] || hand[si].v > vs[i + n - 1]) rest.push(hand[si]);
        rest.sort(function (a, b) { return a.v - b.v; });
        if (rest.length >= n) push(base.concat(rest.slice(0, n)));
        /* 带 n 对 */
        var pairs = [], seen = {};
        for (si = 0; si < rest.length; si++) {
          if (seen[rest[si].v]) continue;
          var cnt = 0, w;
          for (w = 0; w < rest.length; w++) if (rest[w].v === rest[si].v) cnt++;
          if (cnt >= 2) { pairs.push(rest[si]); seen[rest[si].v] = 1; }
        }
        if (pairs.length >= n) {
          var pairCards = [], pc;
          for (pc = 0; pc < n; pc++) {
            var pv = pairs[pc].v, got = 0, w2;
            for (w2 = 0; w2 < rest.length; w2++) if (rest[w2].v === pv && got < 2) { pairCards.push(rest[w2]); got++; }
          }
          if (pairCards.length === 2 * n) push(base.concat(pairCards));
        }
      }
    }
    /* 排序：同类型取最小，炸弹留到最后 */
    out.sort(function (a, b) {
      var wa = (a.p.t === 'rocket' ? 3 : (a.p.t === 'bomb' ? 2 : 1));
      var wb = (b.p.t === 'rocket' ? 3 : (b.p.t === 'bomb' ? 2 : 1));
      if (wa !== wb) return wa - wb;
      return a.p.v - b.p.v || a.cards.length - b.cards.length;
    });
    return out;
  }

  /* ---- 流程 ---- */
  function isFarmerPartner(a, b) { return landlord >= 0 && a !== landlord && b !== landlord; }

  function aiTurn(pi) {
    if (over) return;
    var hand = hands[pi], last = (lastPlayer === pi || lastPlayer < 0) ? null : lastPlay;
    var plays = genPlays(hand, last);
    if (!plays.length) {
      /* 要不起 */
      msg = ['你', '右家', '左家'][pi] + '：不要';
      if (pi === 0) render();
      passCount++;
      if (passCount >= 2) { lastPlay = null; lastPlayer = -1; passCount = 0; }
      nextTurn();
      return;
    }
    var pick = plays[0];
    /* 农民配合：队友出牌且他牌不多时，不抢 */
    if (lastPlayer >= 0 && isFarmerPartner(pi, lastPlayer) && hands[lastPlayer].length <= 3 && pick.p.t !== 'bomb' && pick.p.t !== 'rocket') {
      var finish = null, q;
      for (q = 0; q < plays.length; q++) if (plays[q].cards.length === hand.length) { finish = plays[q]; break; }
      if (!finish) {
        msg = ['你', '右家', '左家'][pi] + '：不要（让队友走）';
        if (pi === 0) render();
        passCount++;
        if (passCount >= 2) { lastPlay = null; lastPlayer = -1; passCount = 0; }
        nextTurn();
        return;
      }
      pick = finish;
    }
    doPlay(pi, pick.cards, pick.p);
  }

  function doPlay(pi, cards, p) {
    var i, j;
    for (i = 0; i < cards.length; i++) {
      for (j = 0; j < hands[pi].length; j++) if (hands[pi][j].id === cards[i].id) { hands[pi].splice(j, 1); break; }
    }
    lastPlay = p; lastPlayer = pi; passCount = 0;
    msg = ['你', '右家', '左家'][pi] + ' 出：' + describe(p, cards);
    if (hands[pi].length === 0) {
      over = true;
      var winSide = (pi === landlord) ? '地主' : '农民';
      W.alert('斗地主', '本局结束：' + winSide + '获胜！\n' + (pi === 0 ? '你赢了！' : '你输了，再来一局？'));
      render();
      return;
    }
    if (pi === 0) sel = [];
    render();
    nextTurn();
  }

  function nextTurn() {
    if (over) return;
    turn = (turn + 1) % 3;
    render();
    if (turn !== 0) setTimeout(function () { aiTurn(turn); }, 420);
  }

  function describe(p, cards) {
    var names = { single: '单张', pair: '对子', trio: '三张', trio1: '三带一', trio2: '三带二', straight: '顺子',
      pairs: '连对', plane: '飞机', plane1: '飞机带单', plane2: '飞机带对', bomb: '炸弹', rocket: '王炸' };
    return (names[p.t] || p.t) + '（' + cards.length + ' 张）';
  }

  /* ---- 界面 ---- */
  var CW = 46, CH = 64, CSP = 30;
  function metrics() {
    var avail = (win.w || 780) - 44;
    CSP = Math.floor(avail / 20);
    if (CSP > 30) CSP = 30;
    if (CSP < 15) CSP = 15;
    CW = CSP + Math.round(CSP * 0.5);
    if (CW > 46) CW = 46;
    if (CW < 22) CW = 22;
    CH = Math.round(CW * 1.38);
  }

  function cardHTML(c, x, y, small, selOn, clickable) {
    var w = small ? Math.round(CW * 0.58) : CW, h = small ? Math.round(CH * 0.6) : CH;
    var red = (c.s === 1 || c.s === 2);
    var col = c.v >= 16 ? '#a00000' : (red ? '#c00000' : '#101010');
    var label = txt(c.v);
    var suit = c.s < 4 ? SUITS[c.s] : '';
    return '<div class="pcard' + (selOn ? ' sel' : '') + '" data-id="' + c.id + '" style="left:' + x + 'px;top:' + y +
      'px;width:' + w + 'px;height:' + h + 'px;color:' + col + ';' + (clickable ? 'cursor:pointer;' : '') + '">' +
      '<div style="font-size:' + Math.max(9, Math.round(w * 0.34)) + 'px;font-weight:bold;line-height:1.1">' + label + '</div>' +
      '<div style="font-size:' + Math.max(9, Math.round(w * 0.34)) + 'px">' + suit + '</div></div>';
  }

  function bottomText() {
    var s = '', i;
    for (i = 0; i < bottom.length; i++) s += (i ? ' ' : '') + txt(bottom[i].v);
    return s;
  }

  function render() {
    metrics();
    var html = '', i, c, x;
    /* 对手：右上、左上，只显示张数与最近出牌 */
    var oppo = [[1, 8, 6], [2, 8, 6]];
    html += '<div style="position:absolute;left:8px;top:8px;color:#fff;font-size:12px">左家（' + hands[2].length + ' 张）' +
      (landlord === 2 ? ' 地主' : '') + '</div>';
    html += '<div style="position:absolute;right:8px;top:8px;color:#fff;font-size:12px">右家（' + hands[1].length + ' 张）' +
      (landlord === 1 ? ' 地主' : '') + '</div>';
    for (i = 0; i < 5; i++) {
      if (i < hands[2].length) html += '<div class="pback" style="left:' + (10 + i * 6) + 'px;top:' + (30 + i * 4) + 'px"></div>';
      if (i < hands[1].length) html += '<div class="pback" style="right:' + (10 + i * 6) + 'px;top:' + (30 + i * 4) + 'px"></div>';
    }
    /* 桌面中央：上一手牌 */
    if (lastPlay) {
      var total = lastPlay.n, cw = Math.round(CW * 0.68), startX = Math.round((win.w || 780) / 2 - (total * cw) / 2) - 10;
      if (lastCards) {
        for (i = 0; i < lastCards.length; i++) {
          html += cardHTML(lastCards[i], startX + i * cw, 150, true, false, false);
        }
      }
    }
    /* 底牌 */
    html += '<div style="position:absolute;right:8px;bottom:6px;color:#ffe080;font-size:11px">底牌：' +
      (landlord >= 0 ? bottomText() : '未知') + '</div>';
    tableEl.innerHTML = html;

    /* 我的手牌 */
    var handHTML = '', hx = 8;
    for (i = 0; i < hands[0].length; i++) {
      c = hands[0][i];
      var on = false, j;
      for (j = 0; j < sel.length; j++) if (sel[j].id === c.id) on = true;
      handHTML += cardHTML(c, hx, on ? -6 : 0, false, on, true);
      hx += CSP;
    }
    myHandEl.innerHTML = '<div style="position:relative;height:' + (CH + 8) + 'px">' + handHTML + '</div>';
    var els = myHandEl.getElementsByTagName('div'), k2;
    for (k2 = 0; k2 < els.length; k2++) {
      (function (el) {
        var id = el.getAttribute && el.getAttribute('data-id');
        if (id === null || id === undefined) return;
        el.onclick = function () { toggleCard(parseInt(id, 10)); };
      })(els[k2]);
    }

    /* 按钮 */
    btnBar.innerHTML = '';
    if (phase === 'bid' && turn === 0 && !started) {
      mkBtn('叫地主', function () { playerBid(true); }, true);
      mkBtn('不叫', function () { playerBid(false); });
    } else if (phase === 'play' && turn === 0 && !over) {
      mkBtn('出牌', function () { playerPlay(); }, true);
      mkBtn('不要', function () { playerPass(); });
      mkBtn('提示', function () { hint(); });
    } else if (over) {
      mkBtn('再来一局', function () { newGame(); }, true);
    }
    msgEl.innerHTML = W.esc(msg);
  }

  var lastCards = null;

  function mkBtn(label, fn, pri) {
    var b = W.el('button', 'btn' + (pri ? ' pri' : ''));
    b.innerHTML = label;
    b.style.marginLeft = '6px';
    b.onclick = fn;
    btnBar.appendChild(b);
  }

  function toggleCard(id) {
    if (phase !== 'play' || turn !== 0 || over) return;
    var i;
    for (i = 0; i < hands[0].length; i++) {
      if (hands[0][i].id === id) {
        var j, found = -1;
        for (j = 0; j < sel.length; j++) if (sel[j].id === id) found = j;
        if (found >= 0) sel.splice(found, 1); else sel.push(hands[0][i]);
        render();
        return;
      }
    }
  }

  function playerBid(yes) {
    if (yes) {
      landlord = 0; hands[0] = hands[0].concat(bottom); sortHand(hands[0]);
      phase = 'play'; turn = 0; started = true; msg = '你是地主，请出牌'; render(); return;
    }
    bidCount++;
    if (bidCount >= 3) {
      /* 都不叫，随机给一家（这里固定给右家） */
      landlord = 1;
      hands[1] = hands[1].concat(bottom); sortHand(hands[1]);
      phase = 'play'; turn = 1; started = true; msg = '三家都不叫，右家当地主'; render();
      setTimeout(function () { aiTurn(1); }, 500);
      return;
    }
    bidder = bidCount;
    /* 简化：有人不叫后依次询问，AI 用启发式决定 */
    var sc = 0, k, hh = hands[bidder];
    for (k = 0; k < hh.length; k++) { if (hh[k].v >= 16) sc += 3; else if (hh[k].v === 15) sc += 2; else if (hh[k].v === 14) sc += 1; }
    if (sc >= 5) {
      landlord = bidder;
      hands[bidder] = hands[bidder].concat(bottom); sortHand(hands[bidder]);
      phase = 'play'; turn = 0; started = true;
      msg = ['你', '右家', '左家'][bidder] + ' 叫了地主，你先出牌';
      render(); return;
    }
    msg = ['你', '右家', '左家'][bidder] + ' 不叫，轮到你决定';
    render();
  }

  function playerPlay() {
    if (!sel.length) { W.toast('斗地主：先点牌选要出的牌'); return; }
    var p = parse(sel);
    if (!p) { W.toast('斗地主：这不是合法的牌型'); return; }
    var need = (lastPlayer === 0 || lastPlayer < 0) ? null : lastPlay;
    if (!canBeat(p, need)) { W.toast('斗地主：管不上上家的牌'); return; }
    var cards = sel.slice(0);
    lastCards = cards;
    doPlay(0, cards, p);
  }

  function playerPass() {
    if (lastPlayer < 0) { W.toast('斗地主：你是先手，必须出牌'); return; }
    passCount++;
    msg = '你：不要';
    sel = [];
    if (passCount >= 2) { lastPlay = null; lastPlayer = -1; passCount = 0; }
    render();
    nextTurn();
  }

  function hint() {
    if (phase !== 'play' || turn !== 0) return;
    var need = (lastPlayer === 0 || lastPlayer < 0) ? null : lastPlay;
    var plays = genPlays(hands[0], need);
    if (!plays.length) { W.toast('斗地主：这手牌管不上，只能不要'); return; }
    sel = plays[0].cards.slice(0);
    render();
  }

  function rules() {
    W.alert('斗地主 - 规则',
      '三个人玩一副牌（含大小王共 54 张），地主 20 张、农民各 17 张，谁先出完谁那一边赢。\n\n' +
      '牌型：单张、对子、三张、三带一、三带二、顺子（5 张以上连续，2 和王不能进）、连对（3 对以上）、' +
      '飞机（连续三张，可带单或带对）、四张炸弹、双王（王炸）。\n\n' +
      '比大小：同牌型同张数比点数；炸弹大过一切普通牌型，王炸最大。\n\n' +
      '操作：点牌选中再点「出牌」；管不上就「不要」；「提示」会自动选一手能管上的最小牌。\n' +
      '电脑农民会互相让牌，地主则由电脑全力压制。');
  }

  newGame();
  win.data.dzApi = {
    state: function () {
      return { phase: phase, turn: turn, landlord: landlord, over: over,
        hands: [hands[0].length, hands[1].length, hands[2].length], sel: sel.length };
    },
    bid: function (yes) { playerBid(!!yes); },
    hint: hint,
    play: playerPlay,
    pass: playerPass,
    gen: function () { return genPlays(hands[0], null).length; },
    parseIds: function (ids) {
      var cs = [], i, j, h = hands[0];
      for (i = 0; i < ids.length; i++) for (j = 0; j < h.length; j++) if (h[j].id === ids[i]) cs.push(h[j]);
      var pp = parse(cs);
      return pp ? pp.t + ':' + pp.n + ':' + pp.v : 'null';
    },
    handIds: function () { var a = [], i; for (i = 0; i < hands[0].length; i++) a.push(hands[0][i].id); return a; },
    forceLandlord: function (i) {
      landlord = i; hands[i] = hands[i].concat(bottom); sortHand(hands[i]);
      phase = 'play'; turn = 0; started = true; render();
    },
    step: function (n) {
      var c = 0;
      while (c < (n || 60) && !over) {
        if (phase !== 'play') break;
        if (turn === 0) {
          var plays = genPlays(hands[0], (lastPlayer === 0 || lastPlayer < 0) ? null : lastPlay);
          if (!plays.length) playerPass();
          else { lastCards = plays[0].cards.slice(0); doPlay(0, plays[0].cards.slice(0), plays[0].p); }
        } else {
          aiTurn(turn);
        }
        c++;
      }
      return c;
    }
  };
  return win;
};


/* ------------------------------------------------------------- F1 帮助主题 */
(function () {
  function add(k, t, h) {
    if (W.HELP[k]) return;
    W.HELP[k] = { t: t, h: h };
    W.HELP_KEYS.push(k);
  }
  add('mahjong', '麻将（配对消除）',
    '<h3>麻将 · 配对消除</h3><p>144 张牌叠成四层，两两配对全部消掉即通关。</p>' +
    '<ul><li>只能消“同一种牌”的两张，例如两张“三万”。</li>' +
    '<li>牌要能动：上面没有牌压着，并且左右至少一边是空的；发暗的牌表示暂时不能点。</li>' +
    '<li>「游戏 → 提示」会高亮一对可消的牌，「重洗剩余牌」会重新打乱还没消掉的牌。</li>' +
    '<li>每局都是先算出一条完整解法再发牌，所以一定有解，但走错顺序也可能卡住。</li></ul>');

  add('doudizhu', '斗地主',
    '<h3>斗地主</h3><p>一副 54 张，你与两个电脑对局，一个地主对两个农民。</p>' +
    '<ul><li>开局先叫地主：叫了就多拿 3 张底牌，一个人打两家。</li>' +
    '<li>牌型：单张、对子、三张、三带一、三带二、顺子（5 张以上连续）、连对（3 对以上）、飞机、炸弹、王炸。</li>' +
    '<li>操作：点牌选中（再点取消），按「出牌」；管不上按「不要」；「提示」自动挑一手能管上的最小牌。</li>' +
    '<li>电脑农民会互相让牌（队友快走完时不抢），地主则全力压制。</li></ul>');
})();


/* ------------------------------------------------------- 辅助功能（第 41 项） */
W.a11y = {
  apply: function () {
    var hc = W.get('a11y.hc', '0') === '1';
    var b = document.body;
    if (hc) { if ((' ' + b.className + ' ').indexOf(' hc ') < 0) b.className = W.trim(b.className + ' hc'); }
    else b.className = W.trim((' ' + b.className + ' ').replace(/ hc /g, ' '));
    W.sticky = W.get('a11y.sticky', '0') === '1';
  }
};

W.apps.a11y = function (opts) {
  var win = W.createWin({
    title: '辅助功能', app: 'a11y', w: 460, h: 330, mem: 36, resizable: false,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'a11y' }); } }
      ] }
    ]
  });
  var box = W.el('div');
  box.style.cssText = 'padding:10px;font-size:12px;';
  win.body.appendChild(box);

  var h1 = W.el('div');
  h1.style.cssText = 'font-weight:bold;margin-bottom:6px;';
  h1.innerHTML = '显示与键盘';
  box.appendChild(h1);

  var hcWrap = W.el('div');
  hcWrap.style.cssText = 'border:1px solid #808080;background:#fff;padding:6px;margin-bottom:8px;';
  box.appendChild(hcWrap);
  var hcCb = W.el('input');
  hcCb.type = 'checkbox';
  hcCb.id = 'a11y_hc';
  hcWrap.appendChild(hcCb);
  var hcLb = W.el('label');
  hcLb.innerHTML = ' <b>高对比配色</b>：窗口改成黑底黄字、边框加亮，弱视或强光环境下更容易看清。';
  hcLb.setAttribute('for', 'a11y_hc');
  hcWrap.appendChild(hcLb);

  var skWrap = W.el('div');
  skWrap.style.cssText = 'border:1px solid #808080;background:#fff;padding:6px;margin-bottom:8px;';
  box.appendChild(skWrap);
  var skCb = W.el('input');
  skCb.type = 'checkbox';
  skCb.id = 'a11y_sk';
  skWrap.appendChild(skCb);
  var skLb = W.el('label');
  skLb.innerHTML = ' <b>粘滞键</b>：按一下 Shift / Ctrl / Alt 就“锁住”，再按下一个键即生效，不用同时按住。';
  skLb.setAttribute('for', 'a11y_sk');
  skWrap.appendChild(skLb);

  var tip = W.el('div');
  tip.style.cssText = 'color:#000080;line-height:1.5;';
  tip.innerHTML = '粘滞键打开后：按一下 Alt（角标会闪一下）再按 F4 就等于 Alt+F4。' +
    '已经锁住的键在下一个按键后自动释放。';
  box.appendChild(tip);

  var btns = W.el('div');
  btns.style.cssText = 'margin-top:10px;';
  box.appendChild(btns);

  var msg = W.el('div');
  msg.style.cssText = 'margin-top:8px;color:#006000;';
  box.appendChild(msg);

  function sync() {
    hcCb.checked = W.get('a11y.hc', '0') === '1';
    skCb.checked = W.get('a11y.sticky', '0') === '1';
  }
  hcCb.onclick = function () {
    W.set('a11y.hc', hcCb.checked ? '1' : '0');
    W.a11y.apply();
    msg.innerHTML = hcCb.checked ? '高对比配色已打开。' : '已恢复标准配色。';
  };
  skCb.onclick = function () {
    W.set('a11y.sticky', skCb.checked ? '1' : '0');
    W.a11y.apply();
    msg.innerHTML = skCb.checked ? '粘滞键已打开：按 Shift/Ctrl/Alt 会锁定。' : '粘滞键已关闭。';
  };

  var b1 = W.el('button', 'btn pri');
  b1.innerHTML = '确定';
  b1.style.marginRight = '6px';
  b1.onclick = function () { win.close(); };
  btns.appendChild(b1);

  var b2 = W.el('button', 'btn');
  b2.innerHTML = '恢复默认';
  b2.onclick = function () {
    W.set('a11y.hc', '0'); W.set('a11y.sticky', '0');
    W.a11y.apply(); sync();
    msg.innerHTML = '已恢复默认（标准配色、粘滞键关闭）。';
  };
  btns.appendChild(b2);

  sync();
  win.data.a11yApi = { sync: sync };
  return win;
};

(function () {
  if (W.HELP['a11y']) return;
  W.HELP['a11y'] = { t: '辅助功能', h:
    '<h3>辅助功能</h3><p>偏显示与键盘的两个开关，设置会记住。</p>' +
    '<ul><li><b>高对比配色</b>：桌面与窗口改为黑底黄字、亮边框，适合弱视或屏幕反光的环境；随时可以切回标准配色。</li>' +
    '<li><b>粘滞键</b>：打开后按一下 Shift / Ctrl / Alt 就锁定这个修饰键，再按下一个普通键即等效于组合键（例如 Alt 再 F4）。按完后自动释放。</li>' +
    '<li>窗口内所有可点元素都能用 Tab 巡览、Enter 触发，桌面图标同样可以 Tab 到。</li></ul>' };
  W.HELP_KEYS.push('a11y');
})();
