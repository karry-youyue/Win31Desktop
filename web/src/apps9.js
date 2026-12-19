/* ===================================================== apps9.js · 编辑器三件
   资源编辑器（49）/ 对话框编辑器（50）/ DDE 会话管理器（53）
   资源与对话框的产物都是文本（.RC），落在虚拟盘里；DDE 是本地会话模拟。 */

/* ------------------------------------------------------------ 通用：取调色板 */
W.PAL16 = ['#000000', '#808080', '#800000', '#808000', '#008000', '#008080', '#000080', '#800080',
           '#ffffff', '#c0c0c0', '#ff0000', '#ffff00', '#00ff00', '#00ffff', '#0000ff', '#ff00ff'];

/* ======================================================== 49 资源编辑器 */
W.apps.resedit = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '资源编辑器', app: 'resedit', w: 720, h: 540, mem: 210,
    x: opts.x, y: opts.y, resizable: true,
    menu: [
      { label: '文件(F)', items: [
        { label: '导出 .RC 到虚拟盘', fn: function () { exportRC(); } },
        { label: '查看 .RC 文本', fn: function () { showRC(); } },
        '-', { label: '退出', fn: function () { win.close(); } }
      ] },
      { label: '编辑(E)', items: [
        { label: '清空当前位图', fn: function () { clearBmp(); } },
        { label: '反色', fn: function () { invertBmp(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'resedit' }); } }
      ] }
    ]
  });

  var st = W.load('res.state', null) || {
    size: 16, color: '#000000',
    icon: null, cursor: null, bmp: null,
    strings: [{ id: 1, text: 'IDS_APP_TITLE' }, { id: 2, text: 'Win31 Desktop' }],
    ver: { company: 'karry', product: 'Win31 Desktop 网页版', ver: '3.1.0.117', copyright: '(c) 2026', desc: '单文件网页移植版' }
  };
  var kind = 'icon', tool = 1; /* 1=画 0=擦 */

  function grid(size) {
    var a = [], i, n = size * size;
    for (i = 0; i < n; i++) a.push(0); /* 0 = 透明/空，1 = 用当前色 */
    return { size: size, px: a, pal: [] };
  }
  function curGrid() {
    var g = st[kind];
    if (!g || g.size !== st.size) { g = grid(st.size); st[kind] = g; }
    return g;
  }

  var top = W.el('div');
  top.style.cssText = 'position:absolute;left:0;top:0;right:0;height:34px;padding:5px 6px;background:#c0c0c0;border-bottom:1px solid #808080;font-size:12px;';
  win.body.appendChild(top);

  var bodyEl = W.el('div');
  bodyEl.style.cssText = 'position:absolute;left:0;top:34px;bottom:0;right:0;overflow:auto;padding:8px;font-size:12px;';
  win.body.appendChild(bodyEl);

  var kindSel = W.el('select');
  kindSel.style.fontSize = '12px';
  var kinds = [['icon', '图标'], ['cursor', '光标'], ['bmp', '位图'], ['str', '字符串表'], ['ver', '版本信息']];
  var i;
  for (i = 0; i < kinds.length; i++) {
    var o = W.el('option'); o.value = kinds[i][0]; o.innerHTML = kinds[i][1]; kindSel.appendChild(o);
  }
  kindSel.onchange = function () { kind = kindSel.value; render(); };
  top.appendChild(document.createTextNode('资源类型 '));
  top.appendChild(kindSel);

  var sizeSel = W.el('select');
  sizeSel.style.cssText = 'font-size:12px;margin-left:8px;';
  var s1 = W.el('option'); s1.value = '16'; s1.innerHTML = '16×16';
  var s2 = W.el('option'); s2.value = '32'; s2.innerHTML = '32×32';
  sizeSel.appendChild(s1); sizeSel.appendChild(s2);
  sizeSel.onchange = function () { st.size = parseInt(sizeSel.value, 10); render(); };
  top.appendChild(document.createTextNode(' 尺寸 '));
  top.appendChild(sizeSel);

  var palBox = W.el('div');
  palBox.style.cssText = 'display:inline-block;margin-left:10px;vertical-align:middle;';
  top.appendChild(palBox);

  function renderPalette() {
    var h = '', j;
    for (j = 0; j < W.PAL16.length; j++) {
      h += '<span data-c="' + W.PAL16[j] + '" style="display:inline-block;width:14px;height:14px;margin-right:2px;' +
        'border:1px solid ' + (st.color === W.PAL16[j] ? '#000' : '#808080') + ';background:' + W.PAL16[j] +
        ';cursor:pointer;vertical-align:middle"></span>';
    }
    palBox.innerHTML = h;
    var els = palBox.getElementsByTagName('span'), k;
    for (k = 0; k < els.length; k++) {
      (function (el) {
        el.onclick = function () { st.color = el.getAttribute('data-c'); render(); };
      })(els[k]);
    }
  }

  function render() {
    sizeSel.value = String(st.size);
    kindSel.value = kind;
    var inPix = (kind === 'icon' || kind === 'cursor' || kind === 'bmp');
    sizeSel.disabled = !inPix;
    renderPalette();

    var h = '';
    if (inPix) {
      var g = curGrid(), n, x, y;
      h += '<div style="margin-bottom:6px">点格子画，右键擦；当前色 <b style="background:' + st.color +
        ';color:' + st.color + '">■■</b>　' +
        '<button class="btn" id="__rf">填充</button> <button class="btn" id="__rc">清空</button> ' +
        '<button class="btn" id="__ri">反色</button></div>';
      h += '<div id="__grid" style="display:inline-block;border:1px solid #000;background:#fff;line-height:0">';
      for (y = 0; y < g.size; y++) {
        for (x = 0; x < g.size; x++) {
          n = y * g.size + x;
          h += '<span data-n="' + n + '" style="display:inline-block;width:' + (g.size > 16 ? 12 : 18) + 'px;height:' +
            (g.size > 16 ? 12 : 18) + 'px;background:' + (g.px[n] ? st.color : '#f4f4f4') +
            ';outline:1px solid #e0e0e0"></span>';
        }
        h += '<br>';
      }
      h += '</div>';
      h += '<div style="display:inline-block;vertical-align:top;margin-left:16px;color:#404040;line-height:1.7">' +
        '保存的是「资源片段」：导出后在虚拟盘生成 RESOURCE.RC，' +
        '里面用十六进制写下每个像素用的是哪个调色板索引。<br>' +
        (kind === 'cursor' ? '光标的热点固定在上左角 (0,0)。' : '') +
        (kind === 'bmp' ? '位图可以选择 32×32。' : '') + '</div>';
    } else if (kind === 'str') {
      h += '<div style="margin-bottom:6px">字符串表（ID → 文本）：</div><div id="__strs">';
      for (i = 0; i < st.strings.length; i++) {
        h += '<div style="padding:2px 0">#' + st.strings[i].id + '　<input class="txt" data-si="' + i +
          '" style="width:60%" value="' + W.esc(st.strings[i].text) + '"> ' +
          '<a href="javascript:void(0)" data-sd="' + i + '">删除</a></div>';
      }
      h += '</div><div style="margin-top:8px">新 ID <input id="__sid" class="txt" size="4" value="' +
        (st.strings.length + 1) + '"> 文本 <input id="__stx" class="txt" size="30"> ' +
        '<button class="btn" id="__sadd">添加</button></div>';
    } else {
      h += '<table style="font-size:12px;line-height:2">' +
        '<tr><td>公司名</td><td><input id="__vc" class="txt" size="40" value="' + W.esc(st.ver.company) + '"></td></tr>' +
        '<tr><td>产品名</td><td><input id="__vp" class="txt" size="40" value="' + W.esc(st.ver.product) + '"></td></tr>' +
        '<tr><td>版本</td><td><input id="__vv" class="txt" size="20" value="' + W.esc(st.ver.ver) + '"></td></tr>' +
        '<tr><td>版权</td><td><input id="__vk" class="txt" size="40" value="' + W.esc(st.ver.copyright) + '"></td></tr>' +
        '<tr><td>说明</td><td><input id="__vd" class="txt" size="40" value="' + W.esc(st.ver.desc) + '"></td></tr>' +
        '</table><div style="margin-top:8px"><button class="btn pri" id="__vs">保存版本信息</button></div>';
    }
    h += '<div style="margin-top:14px;border-top:1px solid #c0c0c0;padding-top:8px">' +
      '<button class="btn pri" id="__exp">导出 .RC 到虚拟盘</button> ' +
      '<button class="btn" id="__show">查看 .RC 文本</button></div>';
    bodyEl.innerHTML = h;

    var els = bodyEl.getElementsByTagName('span'), k2;
    for (k2 = 0; k2 < els.length; k2++) {
      (function (el) {
        var n = el.getAttribute('data-n');
        if (n === null || n === undefined) return;
        el.onmousedown = function (e) {
          e = e || window.event;
          var g2 = curGrid();
          g2.px[parseInt(n, 10)] = (tool ? 1 : 0);
          render();
          W.stop(e);
        };
        el.oncontextmenu = function (e) { e = e || window.event; W.stop(e); return false; };
      })(els[k2]);
    }
    if (W.$('__rf')) W.$('__rf').onclick = function () { var g2 = curGrid(), j; for (j = 0; j < g2.px.length; j++) g2.px[j] = 1; render(); };
    if (W.$('__rc')) W.$('__rc').onclick = function () { clearBmp(); };
    if (W.$('__ri')) W.$('__ri').onclick = function () { invertBmp(); };
    if (W.$('__sadd')) W.$('__sadd').onclick = function () {
      var id = parseInt(W.$('__sid').value, 10) || (st.strings.length + 1);
      var tx = W.$('__stx').value;
      if (!W.trim(tx)) { W.alert('资源编辑器', '文本不能为空。'); return; }
      st.strings.push({ id: id, text: tx });
      W.save('res.state', st); render();
    };
    var del = bodyEl.querySelectorAll ? bodyEl.querySelectorAll('[data-sd]') : [];
    for (k2 = 0; k2 < del.length; k2++) {
      (function (el) {
        el.onclick = function () {
          st.strings.splice(parseInt(el.getAttribute('data-sd'), 10), 1);
          W.save('res.state', st); render();
        };
      })(del[k2]);
    }
    var sin = bodyEl.querySelectorAll ? bodyEl.querySelectorAll('[data-si]') : [];
    for (k2 = 0; k2 < sin.length; k2++) {
      (function (el) {
        el.onchange = function () {
          st.strings[parseInt(el.getAttribute('data-si'), 10)].text = el.value;
          W.save('res.state', st);
        };
      })(sin[k2]);
    }
    if (W.$('__vs')) W.$('__vs').onclick = function () {
      st.ver = { company: W.$('__vc').value, product: W.$('__vp').value, ver: W.$('__vv').value,
        copyright: W.$('__vk').value, desc: W.$('__vd').value };
      W.save('res.state', st);
      W.toast('版本信息已保存');
    };
    if (W.$('__exp')) W.$('__exp').onclick = function () { exportRC(); };
    if (W.$('__show')) W.$('__show').onclick = function () { showRC(); };
  }

  function clearBmp() { var g = curGrid(), j; for (j = 0; j < g.px.length; j++) g.px[j] = 0; W.save('res.state', st); render(); }
  function invertBmp() { var g = curGrid(), j; for (j = 0; j < g.px.length; j++) g.px[j] = g.px[j] ? 0 : 1; W.save('res.state', st); render(); }

  function hexOf(g) {
    if (!g) return '（尚未绘制）';
    var out = [], y, x, idx;
    for (y = 0; y < g.size; y++) {
      var line = [], nib = 0, cnt = 0;
      for (x = 0; x < g.size; x++) {
        idx = g.px[y * g.size + x] ? (W.PAL16.indexOf ? W.PAL16.indexOf(st.color) : 0) : 0;
        if (idx < 0) idx = 1;
        nib = (nib << 4) | idx;
        cnt++;
        if (cnt === 2) { line.push((nib < 16 ? '0' : '') + nib.toString(16).toUpperCase()); nib = 0; cnt = 0; }
      }
      out.push('  ' + line.join(' '));
    }
    return out.join('\n');
  }

  function rcText() {
    var t = '';
    t += '/* Win31Web 资源脚本（自动生成） */\n';
    t += '/* 生成时间：' + W.dateStr() + ' */\n\n';
    if (st.icon) t += 'ICONBITMAP ICON "' + st.size + 'x' + st.size + '"\nBEGIN\n' + hexOf(st.icon) + '\nEND\n\n';
    if (st.cursor) t += 'CURSORBITMAP CURSOR "' + st.size + 'x' + st.size + ' 热点 0,0"\nBEGIN\n' + hexOf(st.cursor) + '\nEND\n\n';
    if (st.bmp) t += 'BITMAP BMP1 "' + st.size + 'x' + st.size + '"\nBEGIN\n' + hexOf(st.bmp) + '\nEND\n\n';
    t += 'STRINGTABLE\nBEGIN\n';
    for (i = 0; i < st.strings.length; i++) t += '  ' + st.strings[i].id + '  "' + String(st.strings[i].text).replace(/"/g, '""') + '"\n';
    t += 'END\n\n';
    t += 'VS_VERSION_INFO VERSIONINFO\nBEGIN\n';
    t += '  VALUE "CompanyName", "' + st.ver.company + '"\n';
    t += '  VALUE "ProductName", "' + st.ver.product + '"\n';
    t += '  VALUE "FileVersion", "' + st.ver.ver + '"\n';
    t += '  VALUE "LegalCopyright", "' + st.ver.copyright + '"\n';
    t += '  VALUE "Comments", "' + st.ver.desc + '"\n';
    t += 'END\n';
    return t;
  }

  function exportRC() {
    W.fs.writeIn('\\', 'RESOURCE.RC', rcText(), 'C');
    W.alert('资源编辑器', '已导出到 C:\\RESOURCE.RC（' + rcText().length + ' 字节）。\n\n' +
      '用记事本可以打开看，内容是标准的资源脚本格式：图标/光标按调色板索引的十六进制逐行写出，' +
      '字符串表与版本信息是纯文本。');
  }

  function showRC() {
    W.dialog({
      title: 'RESOURCE.RC', w: 560, h: 380,
      html: '<pre style="font-size:11px;font-family:Courier New,monospace;margin:0;overflow:auto;white-space:pre">' +
        W.esc(rcText()) + '</pre>',
      buttons: [{ label: '关闭', pri: true }]
    });
  }

  render();
  win.data.resApi = {
    paint: function (kindName, cells) {
      st[kindName] = grid(st.size);
      var g = st[kindName], j;
      for (j = 0; j < cells.length; j++) g.px[j] = cells[j];
      W.save('res.state', st);
      render();
      return g.px.length;
    },
    state: function () { return { size: st.size, kind: kind, strings: st.strings.length }; },
    rc: function () { return rcText(); },
    exportRC: function () { exportRC(); }
  };
  return win;
};

/* ====================================================== 50 对话框编辑器 */
W.apps.dlgedit = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '对话框编辑器', app: 'dlgedit', w: 760, h: 540, mem: 230,
    x: opts.x, y: opts.y, resizable: true,
    menu: [
      { label: '文件(F)', items: [
        { label: '生成资源定义', fn: function () { genRC(); } },
        { label: '导出 .RC 到虚拟盘', fn: function () { saveRC(); } },
        '-', { label: '清空画布', fn: function () { clearAll(); } }
      ] },
      { label: '编辑(E)', items: [
        { label: '删除选中控件', fn: function () { delSel(); } },
        { label: '预览对话框', fn: function () { preview(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'dlgedit' }); } }
      ] }
    ]
  });

  var st = W.load('dlg.state', null) || {
    w: 320, h: 200, title: '示例对话框',
    ctrls: [
      { id: 'IDC_STATIC1', type: 'static', text: '请输入名称：', x: 14, y: 16, w: 100, h: 12 },
      { id: 'IDC_EDIT1', type: 'edit', text: '', x: 14, y: 32, w: 150, h: 14 },
      { id: 'IDOK', type: 'button', text: '确定', x: 200, y: 150, w: 50, h: 16 },
      { id: 'IDCANCEL', type: 'button', text: '取消', x: 256, y: 150, w: 50, h: 16 }
    ]
  };
  var selIdx = -1, drag = null;

  var tools = W.el('div');
  tools.style.cssText = 'position:absolute;left:0;top:0;right:0;height:36px;padding:6px;background:#c0c0c0;border-bottom:1px solid #808080;font-size:12px;';
  win.body.appendChild(tools);

  var side = W.el('div');
  side.style.cssText = 'position:absolute;right:0;top:36px;bottom:0;width:220px;background:#fff;border-left:1px solid #808080;padding:8px;font-size:12px;overflow:auto;';
  win.body.appendChild(side);

  var canvasWrap = W.el('div');
  canvasWrap.style.cssText = 'position:absolute;left:0;top:36px;bottom:0;right:238px;background:#808080;overflow:auto;padding:14px;';
  win.body.appendChild(canvasWrap);

  var canvas = W.el('div');
  canvas.style.cssText = 'position:relative;background:#c0c0c0;border:1px solid #000;';
  canvasWrap.appendChild(canvas);

  function typeLabel(t) {
    return t === 'static' ? '静态文本' : t === 'edit' ? '编辑框' : t === 'button' ? '按钮' :
      t === 'check' ? '复选框' : t === 'radio' ? '单选' : t === 'list' ? '列表框' : '组合框';
  }

  function newCtrl(type) {
    var n = st.ctrls.length + 1;
    return {
      id: (type === 'button' ? 'IDC_BUTTON' : 'IDC_' + type.toUpperCase()) + n,
      type: type, text: type === 'static' ? '文本' : type === 'button' ? '按钮' : '',
      x: 20 + (n % 6) * 12, y: 20 + (n % 6) * 12, w: type === 'static' ? 80 : type === 'edit' ? 120 : 60,
      h: type === 'list' ? 60 : type === 'combo' ? 14 : 16
    };
  }

  function render() {
    tools.innerHTML = '';
    var types = ['button', 'static', 'edit', 'check', 'radio', 'list', 'combo'], i;
    var lab = W.el('span');
    lab.innerHTML = '插入：';
    tools.appendChild(lab);
    for (i = 0; i < types.length; i++) {
      (function (t) {
        var b = W.el('button', 'btn');
        b.innerHTML = typeLabel(t);
        b.style.marginRight = '4px';
        b.onclick = function () { st.ctrls.push(newCtrl(t)); selIdx = st.ctrls.length - 1; persist(); render(); };
        tools.appendChild(b);
      })(types[i]);
    }
    var pv = W.el('button', 'btn pri');
    pv.innerHTML = '预览';
    pv.style.marginLeft = '10px';
    pv.onclick = function () { preview(); };
    tools.appendChild(pv);

    canvas.style.width = st.w + 'px';
    canvas.style.height = st.h + 'px';
    var h = '', j;
    for (j = 0; j < st.ctrls.length; j++) {
      var c = st.ctrls[j], esc = W.esc(c.text);
      h += '<div data-ci="' + j + '" style="position:absolute;left:' + c.x + 'px;top:' + c.y + 'px;width:' + c.w +
        'px;height:' + c.h + 'px;font-size:11px;overflow:hidden;' +
        (selIdx === j ? 'outline:2px dotted #000080;cursor:move;' : 'cursor:move;') +
        (c.type === 'static' ? 'color:#000;' : 'background:#fff;border:1px solid #808080;') +
        (c.type === 'button' ? 'background:#c0c0c0;border:1px solid #000;text-align:center;line-height:' + c.h + 'px;' : '') +
        (c.type === 'check' || c.type === 'radio' ? 'background:transparent;border:0;' : '') +
        '">' + esc + '</div>';
    }
    canvas.innerHTML = h;
    var els = canvas.getElementsByTagName('div'), k;
    for (k = 0; k < els.length; k++) {
      (function (el) {
        var ci = el.getAttribute('data-ci');
        if (ci === null || ci === undefined) return;
        el.onmousedown = function (e) {
          e = e || window.event;
          selIdx = parseInt(ci, 10);
          var c2 = st.ctrls[selIdx];
          drag = { i: selIdx, mx: e.clientX, my: e.clientY, ox: c2.x, oy: c2.y };
          render();
          W.stop(e);
          return false;
        };
      })(els[k]);
    }

    var s = '<div style="font-weight:bold;margin-bottom:6px">对话框属性</div>' +
      '标题 <input id="__dt" class="txt" style="width:100%" value="' + W.esc(st.title) + '">' +
      '<div style="margin-top:4px">宽 <input id="__dw" class="txt" size="4" value="' + st.w + '"> ' +
      '高 <input id="__dh" class="txt" size="4" value="' + st.h + '"></div>';
    s += '<div style="font-weight:bold;margin:12px 0 6px">控件 (' + st.ctrls.length + ')</div>' +
      '<div style="max-height:150px;overflow:auto;border:1px solid #c0c0c0">';
    for (j = 0; j < st.ctrls.length; j++) {
      s += '<div data-si="' + j + '" style="padding:3px 4px;cursor:pointer;' +
        (selIdx === j ? 'background:#000080;color:#fff;' : '') + '">' + W.esc(st.ctrls[j].id) +
        ' <span style="color:' + (selIdx === j ? '#c0c0c0' : '#606060') + '">' + typeLabel(st.ctrls[j].type) + '</span></div>';
    }
    s += '</div>';
    if (selIdx >= 0 && st.ctrls[selIdx]) {
      var c3 = st.ctrls[selIdx];
      s += '<div style="font-weight:bold;margin:12px 0 6px">选中控件</div>' +
        'ID <input id="__cid" class="txt" style="width:100%" value="' + W.esc(c3.id) + '">' +
        '<div style="margin-top:4px">标题 <input id="__ctx" class="txt" style="width:100%" value="' + W.esc(c3.text) + '"></div>' +
        '<div style="margin-top:4px">X <input id="__cx" class="txt" size="4" value="' + c3.x + '"> ' +
        'Y <input id="__cy" class="txt" size="4" value="' + c3.y + '"></div>' +
        '<div style="margin-top:4px">宽 <input id="__cw" class="txt" size="4" value="' + c3.w + '"> ' +
        '高 <input id="__ch" class="txt" size="4" value="' + c3.h + '"></div>' +
        '<div style="margin-top:6px"><button class="btn" id="__capply">应用</button> ' +
        '<button class="btn" id="__cdel">删除</button></div>';
    }
    s += '<div style="font-weight:bold;margin:12px 0 6px">Tab 顺序</div>' +
      '<div style="color:#404040">列表里的顺序就是 Tab 键走的顺序：</div>';
    for (j = 0; j < st.ctrls.length; j++) {
      s += '<div style="padding:1px 0">' + (j + 1) + '. ' + W.esc(st.ctrls[j].id) +
        ' <a href="javascript:void(0)" data-up="' + j + '">↑</a> <a href="javascript:void(0)" data-dn="' + j + '">↓</a></div>';
    }
    side.innerHTML = s;

    wireSide();
  }

  function wireSide() {
    if (W.$('__dt')) W.$('__dt').onchange = function () { st.title = this.value; persist(); };
    if (W.$('__dw')) W.$('__dw').onchange = function () { st.w = Math.max(120, parseInt(this.value, 10) || 320); persist(); render(); };
    if (W.$('__dh')) W.$('__dh').onchange = function () { st.h = Math.max(80, parseInt(this.value, 10) || 200); persist(); render(); };
    var si = side.querySelectorAll ? side.querySelectorAll('[data-si]') : [], j;
    for (j = 0; j < si.length; j++) {
      (function (el) {
        el.onclick = function () { selIdx = parseInt(el.getAttribute('data-si'), 10); render(); };
      })(si[j]);
    }
    var up = side.querySelectorAll ? side.querySelectorAll('[data-up]') : [];
    for (j = 0; j < up.length; j++) {
      (function (el) {
        el.onclick = function () {
          var k = parseInt(el.getAttribute('data-up'), 10);
          if (k <= 0) return;
          var t2 = st.ctrls[k]; st.ctrls[k] = st.ctrls[k - 1]; st.ctrls[k - 1] = t2;
          selIdx = k - 1; persist(); render();
        };
      })(up[j]);
    }
    var dn = side.querySelectorAll ? side.querySelectorAll('[data-dn]') : [];
    for (j = 0; j < dn.length; j++) {
      (function (el) {
        el.onclick = function () {
          var k = parseInt(el.getAttribute('data-dn'), 10);
          if (k >= st.ctrls.length - 1) return;
          var t2 = st.ctrls[k]; st.ctrls[k] = st.ctrls[k + 1]; st.ctrls[k + 1] = t2;
          selIdx = k + 1; persist(); render();
        };
      })(dn[j]);
    }
    if (W.$('__capply')) W.$('__capply').onclick = function () {
      var c = st.ctrls[selIdx];
      c.id = W.trim(W.$('__cid').value) || c.id;
      c.text = W.$('__ctx').value;
      c.x = parseInt(W.$('__cx').value, 10) || 0;
      c.y = parseInt(W.$('__cy').value, 10) || 0;
      c.w = Math.max(10, parseInt(W.$('__cw').value, 10) || 40);
      c.h = Math.max(8, parseInt(W.$('__ch').value, 10) || 14);
      persist(); render();
    };
    if (W.$('__cdel')) W.$('__cdel').onclick = function () { delSel(); };
  }

  function persist() { W.save('dlg.state', st); }
  function delSel() {
    if (selIdx < 0 || !st.ctrls[selIdx]) { W.alert('对话框编辑器', '先在画布或列表里选一个控件。'); return; }
    st.ctrls.splice(selIdx, 1); selIdx = -1; persist(); render();
  }
  function clearAll() {
    W.confirm('对话框编辑器', '清空画布上的全部控件？', function () {
      st.ctrls = []; selIdx = -1; persist(); render();
    });
  }

  W.on(document, 'mousemove', function (e) {
    if (!drag) return;
    e = e || window.event;
    var c = st.ctrls[drag.i];
    if (!c) { drag = null; return; }
    c.x = Math.max(0, drag.ox + (e.clientX - drag.mx));
    c.y = Math.max(0, drag.oy + (e.clientY - drag.my));
    var el = canvas.getElementsByTagName('div');
    for (var k = 0; k < el.length; k++) {
      if (el[k].getAttribute && el[k].getAttribute('data-ci') === String(drag.i)) {
        el[k].style.left = c.x + 'px'; el[k].style.top = c.y + 'px';
      }
    }
  });
  W.on(document, 'mouseup', function () {
    if (!drag) return;
    drag = null; persist(); render();
  });

  function preview() {
    var html = '<div style="position:relative;height:' + st.h + 'px;font-size:12px">', i;
    for (i = 0; i < st.ctrls.length; i++) {
      var c = st.ctrls[i], stl = 'position:absolute;left:' + c.x + 'px;top:' + c.y + 'px;width:' + c.w + 'px;';
      if (c.type === 'static') html += '<div style="' + stl + 'height:' + c.h + 'px">' + W.esc(c.text) + '</div>';
      else if (c.type === 'edit') html += '<input class="txt" style="' + stl + 'height:' + c.h + 'px" value="' + W.esc(c.text) + '">';
      else if (c.type === 'button') html += '<button class="btn" style="' + stl + 'height:' + c.h + 'px" onclick="W.toast(\'' +
        (c.id === 'IDOK' ? '按了确定' : c.id === 'IDCANCEL' ? '按了取消' : '按了 ' + c.id) + '\')">' + W.esc(c.text) + '</button>';
      else if (c.type === 'check') html += '<label style="' + stl + '"><input type="checkbox"> ' + W.esc(c.text) + '</label>';
      else if (c.type === 'radio') html += '<label style="' + stl + '"><input type="radio" name="__pgrp"> ' + W.esc(c.text) + '</label>';
      else if (c.type === 'list') html += '<select class="txt" size="3" style="' + stl + 'height:' + c.h + 'px"><option>' + W.esc(c.text || '项目') + '</option></select>';
      else html += '<select class="txt" style="' + stl + 'height:' + c.h + 'px"><option>' + W.esc(c.text || '项目') + '</option></select>';
    }
    html += '</div>';
    W.dialog({ title: '预览：' + st.title, w: Math.max(360, st.w + 60), h: st.h + 120, html: html,
      buttons: [{ label: '关闭', pri: true }] });
  }

  function rcDef() {
    var t = '/* 对话框资源定义（自动生成） */\n';
    t += st.title + ' DIALOG ' + st.w + ', ' + st.h + '\n';
    t += 'STYLE DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU\n';
    t += 'CAPTION "' + st.title.replace(/"/g, '""') + '"\nBEGIN\n';
    var i;
    for (i = 0; i < st.ctrls.length; i++) {
      var c = st.ctrls[i];
      var kind = c.type === 'static' ? 'LTEXT' : c.type === 'edit' ? 'EDITTEXT' :
        c.type === 'button' ? 'PUSHBUTTON' : c.type === 'check' ? 'CONTROL "复选框", ' + c.id + ', "Button", BS_AUTOCHECKBOX | WS_TABSTOP, ' :
        c.type === 'radio' ? 'CONTROL "单选", ' + c.id + ', "Button", BS_AUTORADIOBUTTON | WS_TABSTOP, ' :
        c.type === 'list' ? 'LISTBOX' : 'COMBOBOX';
      if (c.type === 'edit') {
        t += '  EDITTEXT ' + c.id + ', ' + c.x + ', ' + c.y + ', ' + c.w + ', ' + c.h + ', ES_AUTOHSCROLL\n';
      } else if (c.type === 'check' || c.type === 'radio' || c.type === 'list' || c.type === 'combo') {
        t += '  ' + kind + c.x + ', ' + c.y + ', ' + c.w + ', ' + c.h + '\n';
      } else {
        t += '  ' + kind + ' "' + String(c.text).replace(/"/g, '""') + '", ' + c.id + ', ' +
          c.x + ', ' + c.y + ', ' + c.w + ', ' + c.h + '\n';
      }
    }
    t += 'END\n';
    return t;
  }

  function genRC() {
    W.dialog({
      title: '资源定义', w: 560, h: 380,
      html: '<pre style="font-size:11px;font-family:Courier New,monospace;margin:0;overflow:auto;white-space:pre">' +
        W.esc(rcDef()) + '</pre>',
      buttons: [
        { label: '存到虚拟盘', fn: function () { saveRC(); return true; } },
        { label: '关闭', pri: true }
      ]
    });
  }

  function saveRC() {
    W.fs.writeIn('\\', 'DIALOG.RC', rcDef(), 'C');
    W.toast('已保存 C:\\DIALOG.RC');
  }

  render();
  win.data.dlgApi = {
    add: function (type) { st.ctrls.push(newCtrl(type)); selIdx = st.ctrls.length - 1; persist(); render(); return st.ctrls.length; },
    move: function (i, x, y) { st.ctrls[i].x = x; st.ctrls[i].y = y; persist(); render(); return st.ctrls[i].x + ',' + st.ctrls[i].y; },
    del: function () { delSel(); return st.ctrls.length; },
    count: function () { return st.ctrls.length; },
    order: function () { var o = [], i; for (i = 0; i < st.ctrls.length; i++) o.push(st.ctrls[i].id); return o.join(','); },
    rc: function () { return rcDef(); },
    save: function () { saveRC(); return W.fs.read('DIALOG.RC') ? 'ok' : 'missing'; },
    preview: function () { preview(); }
  };
  return win;
};

/* ==================================================== 53 DDE 会话管理器 */
W.apps.dde = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: 'DDE 会话管理器', app: 'dde', w: 700, h: 460, mem: 120,
    x: opts.x, y: opts.y,
    menu: [
      { label: '会话(S)', items: [
        { label: '建立会话…', fn: function () { connectDlg(); } },
        { label: '断开选中会话', fn: function () { disconnect(); } },
        { label: '请求数据…', fn: function () { requestDlg(); } },
        { label: '发送数据…', fn: function () { pokeDlg(); } }
      ] },
      { label: '查看(V)', items: [
        { label: '会话日志…', fn: function () { logDlg(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'dde' }); } }
      ] }
    ]
  });

  var st = W.load('dde.state', null) || { sessions: [], data: {}, log: [] };
  if (!st.sessions) st.sessions = [];
  if (!st.data) st.data = {};
  if (!st.log) st.log = [];
  var pick = st.sessions.length ? 0 : -1;

  var listEl = W.el('div');
  listEl.style.cssText = 'position:absolute;left:0;top:0;right:0;top:0;height:190px;overflow:auto;background:#fff;border-bottom:1px solid #808080;';
  win.body.appendChild(listEl);

  var detail = W.el('div');
  detail.style.cssText = 'position:absolute;left:0;top:190px;right:0;bottom:0;padding:8px;overflow:auto;font-size:12px;background:#c0c0c0;';
  win.body.appendChild(detail);

  function persist() { W.save('dde.state', st); }
  function addLog(m) {
    st.log.push({ t: W.dateStr(), m: m });
    if (st.log.length > 300) st.log.shift();
    persist();
  }
  function conv() { return st.sessions[pick]; }
  function keyOf(s) { return s.service + '|' + s.topic; }

  function render() {
    var h = '<div style="padding:4px 6px;background:#c0c0c0;font-weight:bold;font-size:12px;border-bottom:1px solid #808080">' +
      'DDE 会话（' + st.sessions.length + '）</div>', i;
    if (!st.sessions.length) h += '<div style="padding:10px;color:#606060;font-size:12px">还没有会话。用「会话 → 建立会话」连一个模拟服务。</div>';
    for (i = 0; i < st.sessions.length; i++) {
      var s = st.sessions[i];
      h += '<div data-i="' + i + '" style="padding:5px 6px;border-bottom:1px solid #eee;font-size:12px;cursor:pointer;' +
        (i === pick ? 'background:#000080;color:#fff;' : '') + '">' +
        '<b>' + W.esc(s.service) + '</b> · ' + W.esc(s.topic) +
        '<span style="float:right;color:' + (i === pick ? '#c0c0c0' : (s.on ? '#006000' : '#a00000')) + '">' +
        (s.on ? '已建立' : '已断开') + '</span></div>';
    }
    listEl.innerHTML = h;
    var els = listEl.getElementsByTagName('div'), k;
    for (k = 0; k < els.length; k++) {
      (function (el) {
        var ix = el.getAttribute && el.getAttribute('data-i');
        if (ix === null || ix === undefined) return;
        el.onclick = function () { pick = parseInt(ix, 10); render(); };
      })(els[k]);
    }

    var c = conv(), d = '';
    if (!c) {
      d = '<div style="color:#404040">DDE（动态数据交换）是 3.1 时代程序之间互相“喊话”的机制：' +
        '一个程序当服务端（service），一个话题（topic），在话题下按项目名（item）交换数据。<br><br>' +
        '这里的会话完全是本机模拟：不会连接任何进程或网络。</div>';
    } else {
      d = '<div style="font-weight:bold;margin-bottom:6px">' + W.esc(c.service) + ' / ' + W.esc(c.topic) +
        '　<span style="color:' + (c.on ? '#006000' : '#a00000') + '">' + (c.on ? '已建立' : '已断开') + '</span></div>';
      d += '<div style="margin-bottom:6px">建立时间：' + W.esc(c.since || '-') + '　操作次数：' + (c.ops || 0) + '</div>';
      var dt = st.data[keyOf(c)] || {}, items = [], kk;
      for (kk in dt) if (dt.hasOwnProperty(kk)) items.push(kk);
      d += '<div style="font-weight:bold;margin:8px 0 4px">共享数据（item → 值）</div>';
      if (!items.length) d += '<div style="color:#606060">暂无数据，用「请求数据」或「发送数据」试试。</div>';
      else {
        d += '<table style="font-size:12px;border-collapse:collapse;background:#fff;border:1px solid #808080">';
        for (kk = 0; kk < items.length; kk++) {
          d += '<tr><td style="padding:2px 10px;border-bottom:1px solid #eee">' + W.esc(items[kk]) +
            '</td><td style="padding:2px 10px;border-bottom:1px solid #eee">' + W.esc(String(dt[items[kk]])) + '</td></tr>';
        }
        d += '</table>';
      }
      d += '<div style="margin-top:10px">';
      d += '<button class="btn" id="__rq">请求数据…</button> <button class="btn" id="__pk">发送数据…</button> ';
      if (c.on) d += '<button class="btn" id="__dc">断开</button>'; else d += '<button class="btn" id="__re">重新连接</button>';
      d += ' <button class="btn" id="__lg">会话日志</button></div>';
    }
    detail.innerHTML = d;
    if (W.$('__rq')) W.$('__rq').onclick = function () { requestDlg(); };
    if (W.$('__pk')) W.$('__pk').onclick = function () { pokeDlg(); };
    if (W.$('__dc')) W.$('__dc').onclick = function () { disconnect(); };
    if (W.$('__re')) W.$('__re').onclick = function () { var cc = conv(); cc.on = 1; cc.since = W.dateStr(); addLog('重新连接 ' + cc.service + '|' + cc.topic); render(); };
    if (W.$('__lg')) W.$('__lg').onclick = function () { logDlg(); };
  }

  function connectDlg() {
    var html = '<div style="font-size:12px;line-height:2">' +
      '服务名 <input id="ds" class="txt" size="20" value="PROGMAN"><br>' +
      '话题 <input id="dt" class="txt" size="20" value="SYSTEM"><br>' +
      '<div style="color:#404040">常见组合：PROGMAN|SYSTEM、EXCEL|SHEET1、WINWORD|DOC1、FILES|C:</div></div>';
    W.dialog({
      title: '建立 DDE 会话', w: 400, h: 220, html: html,
      buttons: [
        { label: '建立', pri: true, fn: function () {
          var svc = W.trim(W.$('ds').value).toUpperCase(), tp = W.trim(W.$('dt').value);
          if (!svc || !tp) { W.alert('DDE', '服务名和话题都要填。'); return false; }
          var i;
          for (i = 0; i < st.sessions.length; i++) {
            if (st.sessions[i].service === svc && st.sessions[i].topic === tp) {
              W.alert('DDE', '这个「' + svc + '|' + tp + '」会话已经存在了。');
              return false;
            }
          }
          st.sessions.push({ service: svc, topic: tp, on: 1, since: W.dateStr(), ops: 0 });
          pick = st.sessions.length - 1;
          addLog('建立会话 ' + svc + '|' + tp);
          render();
          return true;
        } },
        { label: '取消' }
      ]
    });
  }

  function requestDlg() {
    var c = conv();
    if (!c) { W.alert('DDE', '先选一个会话。'); return; }
    if (!c.on) { W.alert('DDE', '会话已断开，先重新连接。'); return; }
    var html = '<div style="font-size:12px">向 <b>' + W.esc(c.service) + '|' + W.esc(c.topic) +
      '</b> 请求项目：<br><input id="ditem" class="txt" size="20" value="SYSTEM_TOPIC">' +
      '<div style="color:#404040;margin-top:6px">SYSTEM 话题下可用：SYSTEM_TOPIC（话题名）、SYSTEM_ITEM（当前项目数）、' +
      'SYSTEM_DATE（日期）、SYSTEM_WINDOWS（窗口数）、SYSTEM_FILES（C: 文件数）</div></div>';
    W.dialog({
      title: '请求数据（Request）', w: 440, h: 220, html: html,
      buttons: [
        { label: '请求', pri: true, fn: function () {
          var it = W.trim(W.$('ditem').value).toUpperCase();
          if (!it) { W.alert('DDE', '请填项目名。'); return false; }
          var k = keyOf(c), val = '';
          if (!st.data[k]) st.data[k] = {};
          if (it === 'SYSTEM_TOPIC') val = c.topic;
          else if (it === 'SYSTEM_ITEM') val = String(st.data[k] ? (countItems(st.data[k])) : 0);
          else if (it === 'SYSTEM_DATE') val = W.dateStr();
          else if (it === 'SYSTEM_WINDOWS') val = String(W.wins.length);
          else if (it === 'SYSTEM_FILES') val = String(W.fs.list('C').length);
          else if (st.data[k][it] !== undefined) val = st.data[k][it];
          else val = '（该项目不存在，返回空）';
          st.data[k][it] = val;
          c.ops = (c.ops || 0) + 1;
          addLog('请求 ' + c.service + '|' + c.topic + ' : ' + it + ' = ' + val);
          render();
          W.alert('DDE 请求结果', it + ' = ' + val);
          return true;
        } },
        { label: '取消' }
      ]
    });
  }

  function countItems(o) {
    var n = 0, k;
    for (k in o) if (o.hasOwnProperty(k)) n++;
    return n;
  }

  function pokeDlg() {
    var c = conv();
    if (!c) { W.alert('DDE', '先选一个会话。'); return; }
    if (!c.on) { W.alert('DDE', '会话已断开，先重新连接。'); return; }
    var html = '<div style="font-size:12px">向 <b>' + W.esc(c.service) + '|' + W.esc(c.topic) +
      '</b> 发送：<br>项目 <input id="dpit" class="txt" size="16" value="NOTES"> ' +
      '值 <input id="dpv" class="txt" size="24" value="来自 Win31 网页版"></div>';
    W.dialog({
      title: '发送数据（Poke）', w: 460, h: 200, html: html,
      buttons: [
        { label: '发送', pri: true, fn: function () {
          var it = W.trim(W.$('dpit').value).toUpperCase();
          if (!it) { W.alert('DDE', '请填项目名。'); return false; }
          var k = keyOf(c);
          if (!st.data[k]) st.data[k] = {};
          st.data[k][it] = W.$('dpv').value;
          c.ops = (c.ops || 0) + 1;
          addLog('发送 ' + c.service + '|' + c.topic + ' : ' + it + ' := ' + W.$('dpv').value);
          render();
          return true;
        } },
        { label: '取消' }
      ]
    });
  }

  function disconnect() {
    var c = conv();
    if (!c) { W.alert('DDE', '先选一个会话。'); return; }
    if (!c.on) { W.alert('DDE', '这个会话已经断开了。'); return; }
    c.on = 0;
    addLog('断开会话 ' + c.service + '|' + c.topic);
    render();
  }

  function logDlg() {
    var h = '', i;
    if (!st.log.length) h = '<div style="color:#606060">暂无记录。</div>';
    else {
      h = '<div style="max-height:230px;overflow:auto;font-size:12px;font-family:Courier New,monospace">';
      for (i = st.log.length - 1; i >= 0; i--) h += W.esc(st.log[i].t) + '  ' + W.esc(st.log[i].m) + '<br>';
      h += '</div>';
    }
    W.dialog({
      title: 'DDE 日志（' + st.log.length + ' 条）', w: 500, h: 320, html: h,
      buttons: [
        { label: '清空', fn: function () { st.log = []; persist(); render(); return true; } },
        { label: '关闭', pri: true }
      ]
    });
  }

  render();
  win.data.ddeApi = {
    connect: function (svc, tp) {
      st.sessions.push({ service: svc, topic: tp, on: 1, since: W.dateStr(), ops: 0 });
      pick = st.sessions.length - 1;
      addLog('建立会话 ' + svc + '|' + tp);
      render();
      return st.sessions.length;
    },
    request: function (item) {
      var c = conv(); if (!c) return null;
      var k = keyOf(c); if (!st.data[k]) st.data[k] = {};
      var v = item === 'SYSTEM_TOPIC' ? c.topic : item === 'SYSTEM_DATE' ? W.dateStr() :
        item === 'SYSTEM_WINDOWS' ? String(W.wins.length) : (st.data[k][item] === undefined ? '' : st.data[k][item]);
      st.data[k][item] = v; c.ops = (c.ops || 0) + 1;
      addLog('请求 ' + c.service + '|' + c.topic + ' : ' + item + ' = ' + v);
      render();
      return v;
    },
    poke: function (item, val) {
      var c = conv(); if (!c) return false;
      var k = keyOf(c); if (!st.data[k]) st.data[k] = {};
      st.data[k][item] = val; c.ops = (c.ops || 0) + 1;
      addLog('发送 ' + c.service + '|' + c.topic + ' : ' + item + ' := ' + val);
      render();
      return true;
    },
    disconnect: function () { disconnect(); return st.sessions[pick] ? st.sessions[pick].on : -1; },
    state: function () { var c = conv(); return { n: st.sessions.length, on: c ? c.on : -1, log: st.log.length, pick: pick }; }
  };
  return win;
};

/* ------------------------------------------------------------- F1 帮助主题 */
(function () {
  function reg(k, t, h) {
    if (W.HELP[k]) return;
    W.HELP[k] = { t: t, h: h };
    W.HELP_KEYS.push(k);
  }
  reg('resedit', '资源编辑器',
    '<h3>资源编辑器（清单第 49 项）</h3>' +
    '<p>按 3.1 时代的方式画图标、光标、位图，编辑字符串表和版本信息，最后导出成资源脚本。</p>' +
    '<ul><li><b>画布</b>：16×16 或 32×32，上方 16 色调色板。左键涂当前色，右键擦掉（画布格子只区分“有/无像素”，颜色由导出时的调色板索引决定）。</li>' +
    '<li><b>填充 / 清空 / 反色</b>：整张位图一键处理。</li>' +
    '<li><b>字符串表</b>：ID → 文本，可增删改，导出成 STRINGTABLE。</li>' +
    '<li><b>版本信息</b>：公司、产品、版本、版权、说明，导出成 VS_VERSION_INFO。</li>' +
    '<li><b>导出 .RC</b>：写到 C:\\RESOURCE.RC。图标/光标按行写十六进制（每像素一个调色板索引），字符串与版本信息是纯文本，记事本能直接看。</li>' +
    '<li>图标和光标各自独立保存，切换资源类型不会互相覆盖。</li></ul>');
  reg('dlgedit', '对话框编辑器',
    '<h3>对话框编辑器（清单第 50 项）</h3>' +
    '<ul><li><b>插入控件</b>：按钮、静态文本、编辑框、复选框、单选、列表框、组合框，点一下加到画布。</li>' +
    '<li><b>拖动</b>：在画布上按住控件拖即可移动，松开后位置落盘。</li>' +
    '<li><b>属性</b>：右侧可改 ID、标题、X/Y、宽高；「应用」生效。</li>' +
    '<li><b>Tab 顺序</b>：列表顺序即 Tab 键顺序，用 ↑ ↓ 调整——对应原生里的 WS_TABSTOP 次序。</li>' +
    '<li><b>预览</b>：生成一个真能点的对话框，按钮点下去会提示。</li>' +
    '<li><b>资源定义</b>：按 DIALOG / STYLE / BEGIN…END 的格式生成，可存成 C:\\DIALOG.RC。</li></ul>');
  reg('dde', 'DDE 会话管理器',
    '<h3>DDE 会话管理器（清单第 53 项）</h3>' +
    '<p>DDE 是 3.1 时代程序间交换数据的机制：服务名（service）+ 话题（topic）+ 项目（item）。</p>' +
    '<ul><li><b>建立会话</b>：填服务名与话题（如 PROGMAN|SYSTEM），同一个组合不能重复。</li>' +
    '<li><b>请求数据（Request）</b>：SYSTEM 话题下有 SYSTEM_TOPIC、SYSTEM_ITEM、SYSTEM_DATE、SYSTEM_WINDOWS（当前窗口数）、SYSTEM_FILES（C: 文件数），其余项目名返回已存的值或空。</li>' +
    '<li><b>发送数据（Poke）</b>：把项目名与值写进会话的数据表，界面上能立刻看到。</li>' +
    '<li><b>断开 / 重新连接</b>：状态在「已建立 / 已断开」之间切换，断开后请求会被拒绝。</li>' +
    '<li><b>日志</b>：每次建立、请求、发送、断开都留时间戳，可清空。</li>' +
    '<li>全部在本机模拟，不连接任何进程或网络。</li></ul>');
})();
