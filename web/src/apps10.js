/* ============================================ apps10.js · 校验 / 软盘 / OLE
   输入校验框架（清单 4）/ 软盘工具（26）/ OLE 对象容器（52）
   菜单状态统一表（清单 9）在 ui.js 里由 W.menuStateOf 统一解析，各程序只需给出 win.menuState()。 */

/* ------------------------------------------------------- 4 输入校验框架 */
W.valid = {
  IPRE: /^(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})$/,
  EMAILRE: /^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$/,

  isIp: function (s) {
    var m = W.valid.IPRE.exec(s), i;
    if (!m) return false;
    for (i = 1; i <= 4; i++) if (parseInt(m[i], 10) > 255) return false;
    return true;
  },
  isMask: function (s) {
    var m = W.valid.IPRE.exec(s), bits = '', i, seen0 = false;
    if (!m) return false;
    for (i = 1; i <= 4; i++) {
      var n = parseInt(m[i], 10), b = n.toString(2), k;
      if (n > 255) return false;
      for (k = b.length; k < 8; k++) b = '0' + b;
      bits += b;
    }
    for (i = 0; i < bits.length; i++) {
      if (bits.charAt(i) === '0') seen0 = true;
      else if (seen0) return false;
    }
    return true;
  },

  label: {
    req: '必填项', max: '长度', min: '长度', num: '数字', int: '整数', range: '范围',
    ip: 'IP 地址', mask: '子网掩码', email: '邮箱', fname: '文件名', vol: '卷标',
    hex: '十六进制', path: '路径'
  },

  test: function (v, rule, arg) {
    v = (v === null || v === undefined) ? '' : String(v);
    var n;
    if (rule === 'req') return W.trim(v) ? null : '不能为空';
    if (rule === 'max') return v.length <= arg ? null : '最多 ' + arg + ' 个字符，现在是 ' + v.length + ' 个';
    if (rule === 'min') return v.length >= arg ? null : '至少 ' + arg + ' 个字符';
    if (rule === 'num') return (v !== '' && !isNaN(Number(v))) ? null : '必须是数字';
    if (rule === 'int') return /^-?\d+$/.test(v) ? null : '必须是整数';
    if (rule === 'range') {
      n = Number(v);
      if (v === '' || isNaN(n)) return '必须是数字';
      return (n >= arg[0] && n <= arg[1]) ? null : '必须在 ' + arg[0] + ' 到 ' + arg[1] + ' 之间';
    }
    if (rule === 'ip') {
      if (!W.trim(v)) return '填入 192.168.0.10 这样的地址';
      return W.valid.isIp(v) ? null : '格式不对，每段 0–255';
    }
    if (rule === 'mask') return W.valid.isMask(v) ? null : '掩码高位必须连续（如 255.255.255.0）';
    if (rule === 'email') return W.valid.EMAILRE.test(v) ? null : '格式应类似 name@host.com';
    if (rule === 'hex') return /^[0-9a-fA-F]+$/.test(v) ? null : '只能有 0–9 / A–F';
    if (rule === 'path') return /^[A-Za-z]:\\/.test(v) ? null : '要写成 C:\\目录 这样';
    if (rule === 'fname') {
      if (!W.trim(v)) return '不能为空';
      if (/[\\\/:*?"<>|]/.test(v)) return '不能含 \\ / : * ? " < > | 这些字符';
      if (v === '.' || v === '..') return '不能是 . 或 ..';
      if (/[. ]$/.test(v)) return '结尾不能是点或空格（3.1 的文件名规则）';
      if (v.length > 40) return '名字太长（上限 40）';
      return null;
    }
    if (rule === 'vol') {
      if (!W.trim(v)) return '卷标不能为空';
      if (v.length > 11) return '卷标最多 11 个字符';
      if (/[\\\/:*?"<>|]/.test(v)) return '卷标不能含 \\ / : * ? " < > |';
      return null;
    }
    return null;
  },

  /* 单字段：{value, label, rules:[['req'],['max',8]]} → {ok, msg} */
  field: function (f) {
    var i, m, r = f.rules || [];
    for (i = 0; i < r.length; i++) {
      m = W.valid.test(f.value, r[i][0], r[i][1]);
      if (m) return { ok: false, msg: (f.label || '这一项') + '：' + m, rule: r[i][0] };
    }
    return { ok: true, msg: '' };
  },

  mark: function (el, bad) {
    if (!el) return;
    if (bad === false) { el.style.outline = ''; el.style.background = ''; return; }
    el.style.outline = '2px solid #a00000';
    el.style.background = '#fff4f4';
    try { el.focus(); } catch (e) { }
  },

  clear: function () {
    var i, e, els = document.getElementsByTagName('input');
    for (i = 0; i < els.length; i++) { els[i].style.outline = ''; els[i].style.background = ''; }
    els = document.getElementsByTagName('select');
    for (i = 0; i < els.length; i++) { els[i].style.outline = ''; }
  },

  /* 多字段一次校验：回调里统一高亮 + 提示，返回是否全通过 */
  form: function (fields, silent) {
    var i, r, bad = null;
    for (i = 0; i < fields.length; i++) {
      r = W.valid.field(fields[i]);
      if (!r.ok) {
        bad = { f: fields[i], r: r };
        if (fields[i].mark !== false && fields[i].el) W.valid.mark(fields[i].el);
        break;
      }
    }
    if (bad) {
      if (!silent) W.alert('输入有误', bad.r.msg + '\n\n（红色框标出的就是这一项）');
      return false;
    }
    return true;
  }
};

/* 带就地校验的输入框：规则不过就不关窗，红框 + 红字提示 */
W.askValid = function (title, label, dflt, rules, cb) {
  W.dialog({
    title: title, w: 400, h: 180,
    html: '<div style="font-size:12px">' + W.esc(label) + '<br>' +
      '<input id="__av" class="txt" style="width:97%" value="' + W.esc(dflt || '') + '">' +
      '<div id="__avmsg" style="color:#a00000;margin-top:6px;min-height:15px"></div></div>',
    buttons: [
      { label: '确定', pri: true, fn: function () {
        var el = W.$('__av'), v = W.trim(el.value);
        var r = W.valid.field({ value: v, label: label, rules: rules });
        if (!r.ok) { W.$('__avmsg').innerHTML = W.esc(r.msg); W.valid.mark(el); return false; }
        W.valid.mark(el, false);
        cb(v);
        return true;
      } },
      { label: '取消' }
    ]
  });
  var el = W.$('__av');
  if (el) {
    el.onkeydown = function (e) {
      e = e || window.event;
      if (e.keyCode === 13) {
        var r = W.valid.field({ value: W.trim(el.value), label: label, rules: rules });
        if (!r.ok) { W.$('__avmsg').innerHTML = W.esc(r.msg); W.valid.mark(el); W.stop(e); return false; }
      }
    };
  }
};

/* ------------------------------------------------------------ 26 软盘工具 */
W.apps.dskflop = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '软盘工具', app: 'dskflop', w: 560, h: 430, mem: 64,
    x: opts.x, y: opts.y,
    menu: [
      { label: '磁盘(D)', items: [
        { label: '格式化…', id: 'dsk.format', fn: function () { formatDlg(); } },
        { label: '复制磁盘…', id: 'dsk.copy', fn: function () { copyDlg(); } },
        '-',
        { label: '制作启动盘', id: 'dsk.boot', fn: function () { makeBoot(); } },
        { label: '导出镜像到 C:', id: 'dsk.img', fn: function () { exportImg(); } }
      ] },
      { label: '工具(T)', items: [
        { label: '检查磁盘…', fn: function () { checkDisk(); } },
        { label: '还原上次快照', id: 'dsk.restore', fn: function () { restoreSnap(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'dskflop' }); } }
      ] }
    ]
  });

  var st = W.load('flop.state', null) || { label: 'WIN31DISK', formatted: '', snap: null, snapTime: '' };

  var box = W.el('div');
  box.style.cssText = 'position:absolute;left:0;top:0;right:0;bottom:0;padding:10px;font-size:12px;overflow:auto;box-sizing:border-box;-moz-box-sizing:border-box;';
  win.body.appendChild(box);

  function files() {
    var list = [], i, recs = W.fs.list('A');
    for (i = 0; i < recs.length; i++) list.push(recs[i]);
    return list;
  }
  function used() {
    var list = files(), i, n = 0;
    for (i = 0; i < list.length; i++) n += (list[i].size || 0);
    return n;
  }

  function render() {
    var cap = W.fs.capacity ? W.fs.capacity('A') : 1474560;
    var u = used(), list = files(), i;
    var pct = Math.min(100, Math.round(u / (cap || 1) * 100));
    var h = '<div style="font-weight:bold;font-size:13px;margin-bottom:8px">A: 3.5 英寸软盘（1.44 MB）</div>';
    h += '<table style="font-size:12px;line-height:1.9">';
    h += '<tr><td style="width:90px">卷标</td><td><b>' + W.esc(st.label) + '</b></td></tr>';
    h += '<tr><td>格式化时间</td><td>' + (st.formatted ? W.esc(st.formatted) : '（从未格式化）') + '</td></tr>';
    h += '<tr><td>容量</td><td>' + cap + ' 字节（' + Math.round(cap / 1024) + ' KB）</td></tr>';
    h += '<tr><td>已用</td><td>' + u + ' 字节，' + list.length + ' 个文件</td></tr>';
    h += '<tr><td>快照</td><td>' + (st.snap ? ('有，' + W.esc(st.snapTime) + '（' + st.snap.length + ' 个文件）') : '没有') + '</td></tr>';
    h += '</table>';
    h += '<div style="margin:10px 0 4px">容量占用 <b>' + pct + '%</b></div>';
    h += '<div style="height:16px;border:1px solid #000;background:#fff;width:100%">' +
      '<div style="height:14px;width:' + pct + '%;background:#000080"></div></div>';
    h += '<div style="margin-top:14px;font-weight:bold">磁盘上的文件</div>';
    if (!list.length) h += '<div style="color:#606060">空盘。可以「磁盘 → 制作启动盘」放几个系统文件进去。</div>';
    else {
      h += '<table style="font-size:12px;border-collapse:collapse;margin-top:4px">';
      for (i = 0; i < list.length; i++) {
        h += '<tr><td style="padding:2px 12px 2px 0;border-bottom:1px solid #eee">' + W.esc(list[i].name) +
          '</td><td style="padding:2px 0;border-bottom:1px solid #eee;text-align:right">' + (list[i].size || 0) + ' B</td></tr>';
      }
      h += '</table>';
    }
    h += '<div style="margin-top:16px">' +
      '<button class="btn pri" id="__f1">格式化…</button> <button class="btn" id="__f2">复制磁盘…</button> ' +
      '<button class="btn" id="__f3">制作启动盘</button> <button class="btn" id="__f4">检查磁盘</button></div>';
    h += '<div style="margin-top:10px;color:#404040">这里的软盘是虚拟的：A: 盘的内容存在你这个浏览器里，' +
      '不会碰真实软驱，也不涉及任何网络操作。</div>';
    box.innerHTML = h;
    if (W.$('__f1')) W.$('__f1').onclick = formatDlg;
    if (W.$('__f2')) W.$('__f2').onclick = copyDlg;
    if (W.$('__f3')) W.$('__f3').onclick = makeBoot;
    if (W.$('__f4')) W.$('__f4').onclick = checkDisk;
  }

  function persist() { W.save('flop.state', st); }

  function formatDlg() {
    var html = '<div style="font-size:12px;line-height:1.9">' +
      '卷标 <input id="fv" class="txt" size="14" value="' + W.esc(st.label) + '">' +
      '<div style="color:#a00000;min-height:15px" id="fvmsg"></div>' +
      '<label><input type="radio" name="fm" value="quick" checked> 快速格式化（只清文件表）</label><br>' +
      '<label><input type="radio" name="fm" value="full"> 完全格式化（重写引导记录，慢一点）</label>' +
      '<div style="color:#404040;margin-top:6px">格式化会清空 A: 上的全部文件。</div></div>';
    W.dialog({
      title: '格式化 A:', w: 420, h: 240, html: html,
      buttons: [
        { label: '开始', pri: true, fn: function () {
          var lab = W.trim(W.$('fv').value);
          var r = W.valid.field({ value: lab, label: '卷标', rules: [['req'], ['vol']] });
          if (!r.ok) { W.$('fvmsg').innerHTML = W.esc(r.msg); W.valid.mark(W.$('fv')); return false; }
          W.confirm('格式化', '确定要格式化 A: 吗？磁盘上的文件会全部消失。', function () {
            W.fs.format('A');
            st.label = lab;
            st.formatted = W.dateStr();
            persist(); render();
            W.toast('A: 已格式化，卷标 ' + lab);
          });
          return true;
        } },
        { label: '取消' }
      ]
    });
  }

  function snapNow() {
    var list = files(), out = [], i, rec;
    for (i = 0; i < list.length; i++) {
      rec = W.fs.read(list[i].name);
      out.push({ name: list[i].name, text: rec ? rec.text : '' });
    }
    st.snap = out;
    st.snapTime = W.dateStr();
    persist();
    W.toast('已把 A: 的内容做成本机快照（' + out.length + ' 个文件）');
  }

  function copyDlg() {
    var html = '<div style="font-size:12px;line-height:1.8">' +
      '<div>源磁盘：<b>A:</b>（' + files().length + ' 个文件）</div>' +
      '<div>目标：<b>本机快照槽</b></div>' +
      '<div style="color:#404040;margin-top:8px">先把 A: 的内容读进快照槽，之后换一张"盘"（或格式化）再点「还原上次快照」写回。<br>' +
      '3.1 的「复制磁盘」是整盘对拷，这里用快照槽代替第二台软驱。</div></div>';
    W.dialog({
      title: '复制磁盘', w: 430, h: 220, html: html,
      buttons: [
        { label: '复制到快照槽', pri: true, fn: function () { snapNow(); render(); return true; } },
        { label: '从快照槽还原', fn: function () { restoreSnap(); return true; } },
        { label: '取消' }
      ]
    });
  }

  function restoreSnap() {
    if (!st.snap) { W.alert('复制磁盘', '还没有快照。先「复制到快照槽」。'); return; }
    W.confirm('还原磁盘', '把快照里的 ' + st.snap.length + ' 个文件写回 A:？A: 上同名文件会被覆盖。', function () {
      var i, n = 0;
      W.fs.format('A');
      for (i = 0; i < st.snap.length; i++) {
        W.fs.write(st.snap[i].name, st.snap[i].text, 'A');
        n++;
      }
      render();
      W.toast('已还原 ' + n + ' 个文件到 A:');
    });
  }

  function bootWrite() {
    W.fs.write('COMMAND.COM', '; COMMAND.COM（网页版为文本模拟，仅占位）\n; Win31 Desktop 启动盘\n', 'A');
    W.fs.write('CONFIG.SYS', 'FILES=30\nBUFFERS=20\nDEVICE=HIMEM.SYS\n', 'A');
    W.fs.write('AUTOEXEC.BAT', '@ECHO OFF\nPROMPT $P$G\nPATH=C:\\;C:\\DOS\nWIN\n', 'A');
    render();
    return W.fs.list('A').length;
  }
  function makeBoot() {
    W.confirm('制作启动盘', '往 A: 写入 COMMAND.COM、CONFIG.SYS、AUTOEXEC.BAT（模拟内容）？', function () {
      bootWrite();
      W.toast('启动盘已写入 A:');
    });
  }

  function exportImg() {
    var list = files(), t = '', i, rec;
    t += 'WIN31WEB FLOPPY IMAGE\n';
    t += 'LABEL=' + st.label + '\n';
    t += 'DATE=' + W.dateStr() + '\n';
    t += 'FILES=' + list.length + '\n';
    for (i = 0; i < list.length; i++) {
      rec = W.fs.read(list[i].name);
      t += '\n--- FILE: ' + list[i].name + ' (' + (list[i].size || 0) + ' B) ---\n';
      t += rec ? rec.text : '';
      if (t.charAt(t.length - 1) !== '\n') t += '\n';
    }
    W.fs.writeIn('\\', 'A.IMG', t, 'C');
    W.toast('镜像已导出到 C:\\A.IMG（' + t.length + ' 字节）');
  }

  function checkDisk() {
    var list = files(), i, issues = [], zero = 0, longName = 0, dots = 0;
    for (i = 0; i < list.length; i++) {
      if (!list[i].size) zero++;
      if (list[i].name.length > 40) longName++;
      if (/[. ]$/.test(list[i].name)) dots++;
    }
    if (zero) issues.push('空文件 ' + zero + ' 个（不算错，只是提醒）');
    if (longName) issues.push('名字超长 ' + longName + ' 个');
    if (dots) issues.push('名字以点或空格结尾 ' + dots + ' 个');
    var msg = '卷标：' + st.label + '\n文件数：' + list.length + '\n已用：' + used() + ' 字节\n\n' +
      (issues.length ? ('发现：\n· ' + issues.join('\n· ')) : '没有发现结构问题。');
    W.alert('检查磁盘 A:', msg);
  }

  render();
  win.menuState = function () {
    return {
      'dsk.restore': { dis: !st.snap },
      'dsk.img': { dis: files().length === 0 }
    };
  };
  win.data.flopApi = {
    label: function (v) { if (v !== undefined) { st.label = v; persist(); render(); } return st.label; },
    format: function () { W.fs.format('A'); st.formatted = W.dateStr(); persist(); render(); return 1; },
    snap: function () { snapNow(); return st.snap ? st.snap.length : 0; },
    restore: function () {
      if (!st.snap) return 0;
      var i, n = 0; W.fs.format('A');
      for (i = 0; i < st.snap.length; i++) { W.fs.write(st.snap[i].name, st.snap[i].text, 'A'); n++; }
      render(); return n;
    },
    boot: function () { return bootWrite(); },
    img: function () { exportImg(); return W.fs.read('A.IMG') ? 1 : 0; },
    files: function () { return files().length; }
  };
  return win;
};

/* ------------------------------------------------------- 52 OLE 对象容器 */
W.apps.ole = function (opts) {
  opts = opts || {};
  var docName = (opts && opts.key) || '对象.OLE';
  var doc = null;
  if (opts && opts.key) {
    var rec = W.fs.read(opts.key);
    if (rec) { try { doc = W.json.parse(rec.text); } catch (e) { doc = null; } }
  }
  if (!doc) doc = { title: '复合文档', objs: [], next: 1 };
  var active = -1, editing = -1, dirty = false;

  var win = W.createWin({
    title: docName + ' - OLE 对象容器', app: 'ole', w: 620, h: 460, mem: 160,
    x: opts.x, y: opts.y,
    onClose: function () {
      if (!dirty) return true;
      W.confirm('OLE 对象容器', '文档已修改，要保存吗？', function () { save(function () { win.close(true); }); });
      return false;
    },
    menu: [
      { label: '文件(F)', items: [
        { label: '新建', fn: function () { newDoc(); } },
        { label: '打开…', fn: function () { openDlg(); } },
        { label: '保存', key: 'Ctrl+S', id: 'ole.save', fn: function () { save(); } },
        { label: '另存为…', fn: function () { saveAs(); } },
        '-', { label: '退出', fn: function () { win.close(); } }
      ] },
      { label: '编辑(E)', items: [
        { label: '插入文本对象', fn: function () { insert('text'); } },
        { label: '插入位图对象', fn: function () { insert('bmp'); } },
        { label: '插入卡片对象', fn: function () { insert('card'); } },
        '-',
        { label: '就地编辑', id: 'ole.edit', fn: function () { beginEdit(); } },
        { label: '删除对象', id: 'ole.del', fn: function () { delObj(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'ole' }); } }
      ] }
    ]
  });

  var bar = W.el('div');
  bar.style.cssText = 'position:absolute;left:0;top:0;right:0;height:34px;padding:6px;background:#c0c0c0;border-bottom:1px solid #808080;font-size:12px;';
  win.body.appendChild(bar);

  var page = W.el('div');
  page.style.cssText = 'position:absolute;left:0;top:34px;right:0;bottom:0;overflow:auto;background:#808080;padding:14px;box-sizing:border-box;-moz-box-sizing:border-box;';
  win.body.appendChild(page);

  var sheet = W.el('div');
  sheet.style.cssText = 'background:#fff;border:1px solid #000;min-height:280px;padding:12px;font-size:12px;';
  page.appendChild(sheet);

  function persistFlag() { dirty = true; win.setTitle(docName + ' * - OLE 对象容器'); }

  function serverName(t) {
    return t === 'text' ? '记事本（文本服务器）' : t === 'bmp' ? '画图（位图服务器）' : '卡片盒（卡片服务器）';
  }
  function typeName(t) {
    return t === 'text' ? '文本' : t === 'bmp' ? '位图' : '卡片';
  }

  function bmpGrid(o) {
    var size = 8, h = '<div style="line-height:0">', y, x;
    for (y = 0; y < size; y++) {
      for (x = 0; x < size; x++) {
        var v = o.px && o.px[y * size + x];
        h += '<span style="display:inline-block;width:10px;height:10px;background:' + (v ? '#000080' : '#fff') +
          ';outline:1px solid #ddd"></span>';
      }
      h += '<br>';
    }
    return h + '</div>';
  }

  function objPreview(o) {
    if (o.type === 'text') return '<div style="white-space:pre-wrap;max-height:90px;overflow:hidden;font-family:\'Courier New\',monospace">' +
      W.esc(o.text || '（空）') + '</div>';
    if (o.type === 'bmp') return bmpGrid(o);
    return '<div><b>' + W.esc(o.card && o.card.title || '无标题卡片') + '</b><div style="color:#404040">' +
      W.esc(o.card && o.card.body || '') + '</div></div>';
  }

  function render() {
    bar.innerHTML = '';
    var acts = [['插入文本', 'text'], ['插入位图', 'bmp'], ['插入卡片', 'card']], i;
    for (i = 0; i < acts.length; i++) {
      (function (a) {
        var b = W.el('button', 'btn');
        b.innerHTML = a[0];
        b.style.marginRight = '4px';
        b.onclick = function () { insert(a[1]); };
        bar.appendChild(b);
      })(acts[i]);
    }
    var sv = W.el('button', 'btn pri');
    sv.innerHTML = '保存';
    sv.style.marginLeft = '8px';
    sv.onclick = function () { save(); };
    bar.appendChild(sv);
    var sp = W.el('span');
    sp.style.cssText = 'margin-left:10px;color:#404040';
    sp.innerHTML = '双击对象就地编辑';
    bar.appendChild(sp);

    var h = '<div style="font-weight:bold;font-size:13px;margin-bottom:4px">' + W.esc(doc.title) +
      '　<span style="font-weight:normal;color:#606060">（复合文档：' + doc.objs.length + ' 个嵌入对象）</span></div>' +
      '<div style="color:#606060;margin-bottom:10px">3.1 里 OLE 的对象由「服务器程序」提供，双击可以就地激活编辑。' +
      '这里每个对象都记着自己的服务器。</div>';
    if (!doc.objs.length) {
      h += '<div style="border:1px dashed #808080;padding:20px;text-align:center;color:#606060">' +
        '还没有对象。用上面的按钮插入一个文本、位图或卡片对象。</div>';
    }
    for (i = 0; i < doc.objs.length; i++) {
      var o = doc.objs[i];
      h += '<div data-oi="' + i + '" style="border:' + (i === active ? '2px solid #000080' : '1px solid #808080') +
        ';background:' + (i === editing ? '#ffffe0' : '#fff') + ';margin-bottom:10px;padding:8px;">' +
        '<div style="font-size:11px;color:#404040;margin-bottom:4px">OLE 对象 #' + (i + 1) + ' · ' + typeName(o.type) +
        ' · 服务器：' + W.esc(serverName(o.type)) + (i === editing ? ' · <b style="color:#a00000">就地编辑中</b>' : '') + '</div>' +
        '<div id="ole_b_' + i + '">' + objPreview(o) + '</div></div>';
    }
    sheet.innerHTML = h;

    var boxes = sheet.getElementsByTagName('div'), k;
    for (k = 0; k < boxes.length; k++) {
      (function (el) {
        var ix = el.getAttribute && el.getAttribute('data-oi');
        if (ix === null || ix === undefined) return;
        el.onclick = function () { active = parseInt(ix, 10); render(); };
        el.ondblclick = function () { active = parseInt(ix, 10); beginEdit(); };
      })(boxes[k]);
    }
    if (editing >= 0) renderEditor();
  }

  function renderEditor() {
    var o = doc.objs[editing], host = W.$('ole_b_' + editing);
    if (!o || !host) return;
    var h = '';
    if (o.type === 'text') {
      h = '<textarea id="ole_ta" class="txt" style="width:98%;height:90px;font-family:\'Courier New\',monospace">' +
        W.esc(o.text || '') + '</textarea>';
    } else if (o.type === 'bmp') {
      h = '<div style="color:#404040;margin-bottom:4px">在 8×8 格子上点一下切换方块：</div><div id="ole_grid">' + bmpGrid(o) + '</div>';
    } else {
      h = '标题 <input id="ole_ct" class="txt" style="width:70%" value="' + W.esc(o.card.title || '') + '"><br>' +
        '正文 <input id="ole_cb" class="txt" style="width:90%" value="' + W.esc(o.card.body || '') + '">';
    }
    h += '<div style="margin-top:6px"><button class="btn pri" id="ole_ok">完成</button> ' +
      '<button class="btn" id="ole_cancel">取消</button></div>';
    host.innerHTML = h;

    var grid = W.$('ole_grid');
    if (grid) {
      var spans = grid.getElementsByTagName('span'), k;
      for (k = 0; k < spans.length; k++) {
        (function (el, idx) {
          el.style.cursor = 'pointer';
          el.onclick = function () {
            if (!o.px) o.px = [];
            o.px[idx] = o.px[idx] ? 0 : 1;
            el.style.background = o.px[idx] ? '#000080' : '#fff';
            persistFlag();
          };
        })(spans[k], k);
      }
    }
    if (W.$('ole_ok')) W.$('ole_ok').onclick = function () {
      if (o.type === 'text' && W.$('ole_ta')) o.text = W.$('ole_ta').value;
      if (o.type === 'card') {
        o.card = { title: W.$('ole_ct').value, body: W.$('ole_cb').value };
      }
      editing = -1;
      persistFlag(); render();
    };
    if (W.$('ole_cancel')) W.$('ole_cancel').onclick = function () { editing = -1; render(); };
  }

  function beginEdit() {
    if (active < 0 || !doc.objs[active]) { W.alert('OLE', '先点一下要编辑的对象，再双击它（或选「编辑 → 就地编辑」）。'); return; }
    editing = active; render();
  }

  function insert(t) {
    var o = { type: t, name: typeName(t) };
    if (t === 'text') o.text = '这是一个嵌入的文本对象。双击可以就地编辑。';
    if (t === 'bmp') o.px = [];
    if (t === 'card') o.card = { title: '卡片 ' + (doc.objs.length + 1), body: '卡片正文' };
    doc.objs.push(o);
    active = doc.objs.length - 1;
    editing = -1;
    persistFlag(); render();
  }

  function delObj() {
    if (active < 0 || !doc.objs[active]) { W.alert('OLE', '先选一个对象。'); return; }
    W.confirm('删除对象', '删掉第 ' + (active + 1) + ' 个对象？', function () {
      doc.objs.splice(active, 1);
      active = -1; editing = -1;
      persistFlag(); render();
    });
  }

  function newDoc() {
    W.confirm('新建', '清空当前文档（未保存的修改会丢）？', function () {
      doc = { title: '复合文档', objs: [], next: 1 };
      docName = '对象.OLE'; active = -1; editing = -1; dirty = false;
      win.setTitle(docName + ' - OLE 对象容器');
      render();
    });
  }

  function save(cb) {
    W.fs.writeIn('\\', docName, W.json.stringify(doc), 'C');
    dirty = false;
    win.setTitle(docName + ' - OLE 对象容器');
    W.toast('已保存 C:\\' + docName + '（' + doc.objs.length + ' 个对象）');
    if (cb) cb();
  }

  function saveAs() {
    W.askValid('另存为', '文件名：', docName, [['req'], ['fname']], function (v) {
      if (v.indexOf('.') < 0) v += '.OLE';
      docName = v;
      save();
    });
  }

  function openDlg() {
    var list = W.fs.list('C'), cands = [], i;
    for (i = 0; i < list.length; i++) if (/\.OLE$/i.test(list[i].name)) cands.push(list[i].name);
    if (!cands.length) { W.alert('打开', 'C: 里还没有 .OLE 复合文档。'); return; }
    var h = '<div style="font-size:12px">选一个复合文档：<br>';
    for (i = 0; i < cands.length; i++) h += '<label style="display:block"><input type="radio" name="olef" value="' +
      W.esc(cands[i]) + '"' + (i === 0 ? ' checked' : '') + '> ' + W.esc(cands[i]) + '</label>';
    h += '</div>';
    W.dialog({
      title: '打开', w: 380, h: 240, html: h,
      buttons: [
        { label: '打开', pri: true, fn: function () {
          var els = document.getElementsByName('olef'), i, pick = null;
          for (i = 0; i < els.length; i++) if (els[i].checked) pick = els[i].value;
          if (!pick) return false;
          var rec = W.fs.read(pick);
          var d = null;
          try { d = W.json.parse(rec.text); } catch (e) { d = null; }
          if (!d || !d.objs) { W.alert('打开', '这个文件不是有效的复合文档。'); return false; }
          doc = d; docName = pick; active = -1; editing = -1; dirty = false;
          win.setTitle(docName + ' - OLE 对象容器');
          render();
          return true;
        } },
        { label: '取消' }
      ]
    });
  }

  render();
  win.menuState = function () {
    return {
      'ole.edit': { dis: active < 0 },
      'ole.del': { dis: active < 0 },
      'ole.save': { dis: doc.objs.length === 0 && !dirty }
    };
  };
  win.data.oleApi = {
    insert: function (t) { insert(t); return doc.objs.length; },
    edit: function (i) { active = i; editing = i; render(); return editing; },
    text: function (i, v) {
      if (v !== undefined) { doc.objs[i].text = v; persistFlag(); }
      return doc.objs[i].text;
    },
    save: function () { save(); return W.fs.read(docName) ? 1 : 0; },
    count: function () { return doc.objs.length; },
    docName: function () { return docName; },
    server: function (i) { return serverName(doc.objs[i].type); }
  };
  return win;
};

/* ----------------------------------------------------------- F1 帮助主题 */
(function () {
  function reg(k, t, h) {
    if (W.HELP[k]) return;
    W.HELP[k] = { t: t, h: h };
    W.HELP_KEYS.push(k);
  }
  reg('dskflop', '软盘工具',
    '<h3>软盘工具（清单第 26 项）</h3>' +
    '<p>A: 是虚拟软盘（1.44 MB），这个程序把它当一个真正的盘来管理。</p>' +
    '<ul><li><b>格式化</b>：卷标 1–11 字符，非法字符会被拦下；快速/完全两种，都会清空 A:。</li>' +
    '<li><b>复制磁盘</b>：整盘读进本机快照槽，之后可以把快照写回 A:（3.1 用两台软驱对拷，这里用快照槽代替）。</li>' +
    '<li><b>制作启动盘</b>：往 A: 写 COMMAND.COM / CONFIG.SYS / AUTOEXEC.BAT 的模拟内容。</li>' +
    '<li><b>导出镜像</b>：把 A: 全部文件打包成文本写进 C:\\A.IMG。</li>' +
    '<li><b>检查磁盘</b>：统计文件数、已用字节，并指出空文件、超长名字等可疑项。</li>' +
    '<li>没快照时「还原上次快照」是灰的——这就是菜单状态表的用途。</li></ul>');
  reg('ole', 'OLE 对象容器',
    '<h3>OLE 对象容器（清单第 52 项，模拟）</h3>' +
    '<p>3.1 的 OLE 是「复合文档」：一个文档里嵌着由别的程序提供的对象，双击就在文档里就地编辑。</p>' +
    '<ul><li><b>插入</b>：文本（服务器＝记事本）、位图（画图）、卡片（卡片盒），每个对象都记着自己的服务器。</li>' +
    '<li><b>就地编辑</b>：点一下选中，再双击（或菜单「编辑 → 就地编辑」），对象框变黄并出现编辑控件；点「完成」写回对象，「取消」丢弃本次改动。</li>' +
    '<li><b>位图对象</b>：8×8 格子点一下翻转一个方块，验证「对象内容由服务器渲染」这件事。</li>' +
    '<li><b>保存</b>：写成 C:\\对象.OLE（JSON 文本）；「打开」会列出 C: 里所有 .OLE 文件。</li>' +
    '<li>这是对 OLE 结构（容器 + 服务器 + 就地激活）的模拟，不是真的 COM 实现。</li></ul>');
})();
