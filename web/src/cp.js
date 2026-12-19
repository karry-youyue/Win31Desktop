/* ===================================================== 代码页（清单第 29 项）
   网页版内部一律以 Unicode 字符串存储；这里负责三件事：
   1) 选择当前 ANSI 代码页（437 / 936 / 950 / 932 / 1252 / 65001）；
   2) 打开外来文本时按 BOM 与字节特征猜测代码页，并给出转换提示；
   3) 把原始字节按所选代码页解码后存进虚拟盘（存的是解码后的 Unicode 文本，
      原始字节与代码页标记另存一份，方便以后重新解释）。
   没有任何网络请求。                                               */
W.cp = (function () {
  var LIST = [
    { cp: 437, name: 'OEM 美国（437）', label: 'ibm437' },
    { cp: 936, name: '简体中文 GBK（936）', label: 'gbk' },
    { cp: 950, name: '繁体中文 Big5（950）', label: 'big5' },
    { cp: 932, name: '日文 Shift_JIS（932）', label: 'shift_jis' },
    { cp: 1252, name: '西欧 Latin-1（1252）', label: 'windows-1252' },
    { cp: 65001, name: 'UTF-8（65001）', label: 'utf-8' }
  ];

  function find(cp) {
    var i;
    for (i = 0; i < LIST.length; i++) if (LIST[i].cp === cp) return LIST[i];
    return LIST[1];
  }

  function latin1(bytes) {
    var s = '', i, n = bytes.length;
    for (i = 0; i < n; i++) s += String.fromCharCode(bytes[i] & 255);
    return s;
  }

  function hasDecoder() { return !!(window.TextDecoder); }

  /* 字节 → 字符串；ok=false 时退回 Latin-1 直通（不会抛错） */
  function decode(bytes, cp) {
    var info = find(cp);
    if (hasDecoder()) {
      try {
        return { ok: true, text: new TextDecoder(info.label).decode(bytes), cp: cp, name: info.name };
      } catch (e) {
        try {
          return { ok: true, text: new TextDecoder(info.label, { fatal: false }).decode(bytes), cp: cp, name: info.name };
        } catch (e2) {
          return { ok: false, text: latin1(bytes), cp: cp, name: info.name, err: '本浏览器不支持该代码页的转换' };
        }
      }
    }
    return { ok: false, text: latin1(bytes), cp: cp, name: info.name, err: '本浏览器不支持编码转换（IE 6–8 等）' };
  }

  /* UTF-8 字节（保存时用） */
  function bytesOf(text) {
    var out = [], i, j, c;
    if (window.TextEncoder) return new TextEncoder().encode(text);
    for (i = 0; i < text.length; i++) {
      c = text.charCodeAt(i);
      if (c < 128) out.push(c);
      else if (c < 2048) { out.push(192 | (c >> 6)); out.push(128 | (c & 63)); }
      else if (c >= 55296 && c <= 56319 && i + 1 < text.length) {
        var c2 = text.charCodeAt(i + 1);
        var u = 65536 + ((c - 55296) << 10) + (c2 - 56320);
        out.push(240 | (u >> 18)); out.push(128 | ((u >> 12) & 63));
        out.push(128 | ((u >> 6) & 63)); out.push(128 | (u & 63));
        i++;
      } else { out.push(224 | (c >> 12)); out.push(128 | ((c >> 6) & 63)); out.push(128 | (c & 63)); }
    }
    if (window.Uint8Array) return new Uint8Array(out);
    return out;
  }

  /* 猜代码页：BOM → UTF-8 合法性 → 高位字节形态 → 纯 ASCII */
  function detect(bytes) {
    var n = bytes.length, i, b;
    if (n >= 3 && bytes[0] === 239 && bytes[1] === 187 && bytes[2] === 191) return { cp: 65001, why: '文件头有 UTF-8 BOM' };
    if (n >= 2 && bytes[0] === 255 && bytes[1] === 254) return { cp: 65001, why: '文件头是 UTF-16LE，按 UTF-8 近似显示' };
    if (n >= 2 && bytes[0] === 254 && bytes[1] === 255) return { cp: 65001, why: '文件头是 UTF-16BE，按 UTF-8 近似显示' };
    var high = 0, okUtf8 = true, seq = 0;
    for (i = 0; i < n; i++) {
      b = bytes[i];
      if (seq > 0) {
        if ((b & 192) !== 128) { okUtf8 = false; }
        seq--;
        continue;
      }
      if (b < 128) continue;
      high++;
      if (b >= 194 && b <= 223) seq = 1;
      else if (b >= 224 && b <= 239) seq = 2;
      else if (b >= 240 && b <= 244) seq = 3;
      else okUtf8 = false;
    }
    if (seq !== 0) okUtf8 = false;
    if (high === 0) return { cp: 437, why: '全部是 7 位 ASCII，任何代码页都一样' };
    if (okUtf8) return { cp: 65001, why: '字节序列符合 UTF-8 规则' };
    /* 双字节线索：Big5 常用 0xA4–0xC6 起首，GBK 常见 0xB0–0xF7 起首 */
    var big5 = 0, gbk = 0;
    for (i = 0; i < n; i++) {
      b = bytes[i];
      if (b >= 132 && b <= 254) {
        if (b >= 164 && b <= 198) big5++;
        if (b >= 176 && b <= 247) gbk++;
      }
    }
    if (big5 > gbk * 1.4) return { cp: 950, why: '高位字节偏向 Big5 起首区（启发式）' };
    return { cp: 936, why: '存在双字节高位字节，按简体中文 GBK 猜测（启发式）' };
  }

  /* ---- 原始字节的保存（按文件名记在本地存储里，不进虚拟盘正文） ---- */
  function binKey(name) { return 'cpbin:' + String(name).toUpperCase(); }
  function tagKey(name) { return 'cptag:' + String(name).toUpperCase(); }

  function keepBin(name, bytes, cp) {
    W.set(binKey(name), latin1(bytes));
    W.set(tagKey(name), String(cp));
  }
  function binOf(name) {
    var s = W.get(binKey(name), '');
    if (!s) return null;
    var out = [], i;
    for (i = 0; i < s.length; i++) out.push(s.charCodeAt(i) & 255);
    return window.Uint8Array ? new Uint8Array(out) : out;
  }
  function tagOf(name) {
    var v = parseInt(W.get(tagKey(name), '0'), 10);
    return v || 0;
  }
  function dropBin(name) {
    W.set(binKey(name), '');
    W.set(tagKey(name), '');
  }

  var cur = 936;
  return {
    LIST: LIST,
    find: find,
    name: function (cp) { return find(cp).name; },
    cur: function () {
      var v = parseInt(W.get('cp.ansi', '936'), 10);
      cur = v || 936;
      return cur;
    },
    set: function (cp) { cur = cp; W.set('cp.ansi', String(cp)); return cur; },
    decode: decode,
    detect: detect,
    bytesOf: bytesOf,
    latin1: latin1,
    keepBin: keepBin,
    binOf: binOf,
    tagOf: tagOf,
    dropBin: dropBin,
    hasDecoder: hasDecoder,
    /* 代码页对应的字体回退栈：缺字形时交给系统 CJK 字体，不出现方块 */
    fontStack: function (cp) {
      var tail = ',"Microsoft YaHei","PingFang SC","Hiragino Sans GB","Noto Sans CJK SC","MS Gothic","MingLiU",sans-serif';
      if (cp === 932) return '"MS Gothic","Yu Gothic","Meiryo","Hiragino Kaku Gothic ProN"' + tail;
      if (cp === 950) return '"MingLiU","PMingLiU","Microsoft JhengHei"' + tail;
      return '"SimSun","NSimSun","Microsoft YaHei","PingFang SC"' + tail;
    }
  };
})();

/* ------------------------------------------------------------ 代码页 程序 */
W.apps.codepage = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '代码页', app: 'codepage', w: 620, h: 470, mem: 96,
    x: opts.x, y: opts.y, resizable: true,
    menu: [
      { label: '文件(F)', items: [
        { label: '选择本地文本文件…', fn: function () { pick(); } },
        { label: '存入虚拟盘…', fn: function () { store(); } },
        '-',
        { label: '用记事本打开', fn: function () { toNotepad(); } },
        '-', { label: '关闭', fn: function () { win.close(); } }
      ] },
      { label: '代码页(C)', items: cpMenu() },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'codepage' }); } },
        { label: '关于代码页', fn: function () { W.launch('about'); } }
      ] }
    ]
  });

  var curBytes = null, curName = '', curDetect = null;

  var bar = W.el('div');
  bar.style.cssText = 'padding:6px 8px;background:#c0c0c0;border-bottom:1px solid #808080;font-size:12px;';
  win.body.appendChild(bar);

  var lab = W.el('span');
  lab.innerHTML = '当前 ANSI 代码页：';
  bar.appendChild(lab);

  var sel = W.el('select');
  sel.style.fontSize = '12px';
  var i;
  for (i = 0; i < W.cp.LIST.length; i++) {
    var o = W.el('option');
    o.value = String(W.cp.LIST[i].cp);
    o.innerHTML = W.cp.LIST[i].name;
    sel.appendChild(o);
  }
  sel.value = String(W.cp.cur());
  sel.onchange = function () {
    W.cp.set(parseInt(sel.value, 10));
    if (curBytes) redraw();
    info.innerHTML = '当前代码页已切换为 ' + W.cp.name(parseInt(sel.value, 10)) + '。';
  };
  bar.appendChild(sel);

  var pickBtn = W.el('button', 'btn');
  pickBtn.innerHTML = ' 选择本地文本文件… ';
  pickBtn.style.marginLeft = '10px';
  pickBtn.onclick = function () { pick(); };
  bar.appendChild(pickBtn);

  var fileInput = W.el('input');
  fileInput.type = 'file';
  fileInput.accept = '.txt,text/plain,.ini,.log,.csv,.bat,.c,.cpp,.py';
  fileInput.style.cssText = 'position:absolute;left:-9999px;width:1px;height:1px;';
  bar.appendChild(fileInput);
  fileInput.onchange = function () {
    var f = fileInput.files && fileInput.files[0];
    if (f) readFile(f);
  };

  var info = W.el('div');
  info.style.cssText = 'padding:4px 8px;font-size:12px;color:#000080;background:#ffffe0;border-bottom:1px solid #808080;';
  info.innerHTML = '尚未选择文件。可以先切换上面的代码页，再选择文件，解码结果会立即按新代码页刷新。';
  win.body.appendChild(info);

  var ta = W.el('textarea');
  ta.style.cssText = 'width:100%;height:100%;border:0;padding:4px;font-size:13px;background:#fff;';
  ta.style.fontFamily = W.cp.fontStack(W.cp.cur());
  ta.readOnly = true;
  win.body.appendChild(ta);

  var foot = W.el('div');
  foot.style.cssText = 'padding:6px 8px;background:#c0c0c0;border-top:1px solid #808080;font-size:12px;';
  win.body.appendChild(foot);

  var nameIn = W.el('input');
  nameIn.type = 'text';
  nameIn.value = 'CONVERT.TXT';
  nameIn.style.cssText = 'width:130px;font-size:12px;';
  foot.appendChild(nameIn);
  foot.appendChild(document.createTextNode(' '));

  var saveD = W.el('select');
  saveD.style.fontSize = '12px';
  var od1 = W.el('option'); od1.value = 'A'; od1.innerHTML = 'A:';
  var od2 = W.el('option'); od2.value = 'C'; od2.innerHTML = 'C:';
  saveD.appendChild(od1); saveD.appendChild(od2);
  foot.appendChild(saveD);
  foot.appendChild(document.createTextNode(' '));

  var storeBtn = W.el('button', 'btn pri');
  storeBtn.innerHTML = '存入虚拟盘';
  storeBtn.onclick = function () { store(); };
  foot.appendChild(storeBtn);

  var npBtn = W.el('button', 'btn');
  npBtn.innerHTML = '用记事本打开';
  npBtn.style.marginLeft = '6px';
  npBtn.onclick = function () { toNotepad(); };
  foot.appendChild(npBtn);

  var dumpBtn = W.el('button', 'btn');
  dumpBtn.innerHTML = '字节转储';
  dumpBtn.style.marginLeft = '6px';
  dumpBtn.onclick = function () { dump(); };
  foot.appendChild(dumpBtn);

  var hint = W.el('div');
  hint.style.cssText = 'margin-top:4px;color:#404040;';
  hint.innerHTML = '网页版的虚拟盘内部统一用 Unicode 存文本；这里把原始字节与代码页标记一并记住，' +
    '以后可以随时按别的代码页重新解释。不支持编码转换的浏览器（IE 6–8）会以 Latin-1 直通显示。';
  foot.appendChild(hint);

  function cpMenu() {
    var items = [], j;
    for (j = 0; j < W.cp.LIST.length; j++) {
      (function (entry) {
        items.push({
          label: '按' + entry.name + '解码',
          fn: function () { sel.value = String(entry.cp); W.cp.set(entry.cp); if (curBytes) redraw(); }
        });
      })(W.cp.LIST[j]);
    }
    items.push('-');
    items.push({ label: '探测当前文件编码', fn: function () {
      if (!curBytes) { W.alert('代码页', '请先选择一个文件。'); return; }
      W.alert('代码页探测', '文件：' + curName + '\n字节数：' + curBytes.length +
        '\n推测：' + W.cp.name(curDetect.cp) + '\n依据：' + curDetect.why +
        '\n\n当前实际使用：' + W.cp.name(W.cp.cur()));
    } });
    return items;
  }

  function readFile(f) {
    curName = f.name;
    var fr = new FileReader();
    fr.onload = function () {
      var buf = fr.result, bytes = window.Uint8Array ? new Uint8Array(buf) : [];
      var j;
      if (!window.Uint8Array) {
        /* 极老浏览器：把二进制串按字节塞进数组 */
        var bs = fr.result, arr = [];
        for (j = 0; j < bs.length; j++) arr.push(bs.charCodeAt(j) & 255);
        bytes = arr;
      }
      curBytes = bytes;
      curDetect = W.cp.detect(bytes);
      sel.value = String(curDetect.cp);
      W.cp.set(curDetect.cp);
      redraw();
      var nm = String(f.name).toUpperCase().replace(/\.[^.]*$/, '');
      nameIn.value = (nm || 'CONVERT') + '.TXT';
    };
    if (window.Uint8Array) fr.readAsArrayBuffer(f); else fr.readAsBinaryString(f);
  }

  function redraw() {
    if (!curBytes) return;
    var cp = W.cp.cur();
    var r = W.cp.decode(curBytes, cp);
    ta.value = r.text;
    ta.style.fontFamily = W.cp.fontStack(cp);
    info.innerHTML = '文件：<b>' + W.esc(curName) + '</b>　字节：' + curBytes.length +
      '　探测：' + W.cp.name(curDetect.cp) + '（' + W.esc(curDetect.why) + '）<br>' +
      '当前按 <b>' + W.cp.name(cp) + '</b> 解码：' +
      (r.ok ? '<span style="color:#006000">成功</span>' : '<span style="color:#a00000">' + W.esc(r.err || '失败') + '</span>') +
      '　解码后字符数：' + r.text.length;
  }

  function pick() {
    if (!window.FileReader) {
      W.alert('代码页', '这个浏览器没有本地文件读取能力（IE 6–8 等），\n可以直接把文本粘贴到记事本里，再用「编码」菜单重新解释。');
      return;
    }
    fileInput.click();
  }

  function bodyOf() { return ta.value; }

  function store() {
    if (!curBytes) { W.alert('代码页', '请先选择一个文件，或用记事本里的文本。'); return; }
    var nm = W.trim(nameIn.value).toUpperCase();
    if (!nm) { W.alert('代码页', '请填写文件名。'); return; }
    var drive = saveD.value;
    W.fs.writeIn('\\', nm, bodyOf(), drive);
    W.cp.keepBin(nm, curBytes, W.cp.cur());
    W.set('cp.tag:' + nm + ':drive', drive);
    info.innerHTML = '已存入 ' + drive + ':\\' + W.esc(nm) + '（' + bodyOf().length + ' 字符，代码页 ' +
      W.cp.name(W.cp.cur()) + '）。';
    W.toast('已存入 ' + drive + ':\\' + nm);
  }

  function toNotepad() {
    if (!curBytes) { W.alert('代码页', '请先选择一个文件。'); return; }
    W.launch('notepad', { text: bodyOf() });
  }

  function dump() {
    if (!curBytes) { W.alert('代码页', '请先选择一个文件。'); return; }
    var s = '', j, n = Math.min(curBytes.length, 256);
    for (j = 0; j < n; j += 16) {
      var hex = '', asc = '', q;
      for (q = 0; q < 16 && j + q < n; q++) {
        var b = curBytes[j + q];
        hex += (b < 16 ? '0' : '') + b.toString(16).toUpperCase() + ' ';
        asc += (b >= 32 && b < 127) ? String.fromCharCode(b) : '.';
      }
      s += hex + '  ' + asc + '\n';
    }
    W.dialog({
      title: '字节转储（前 ' + n + ' 字节）', w: 520, h: 360,
      html: '<pre style="font-family:Courier New,monospace;font-size:12px;margin:0;white-space:pre;overflow:auto">' +
        W.esc(s) + '</pre>',
      buttons: [{ label: '关闭' }]
    });
  }

  win.data.cpApi = {
    sel: function (cp) { sel.value = String(cp); W.cp.set(cp); if (curBytes) redraw(); },
    load: function (name, bytesArr, cp) {
      curBytes = bytesArr; curName = name;
      curDetect = W.cp.detect(bytesArr);
      sel.value = String(cp || curDetect.cp);
      W.cp.set(parseInt(sel.value, 10));
      redraw();
      return ta.value;
    },
    text: function () { return ta.value; },
    store: function (name, drive) {
      if (name) nameIn.value = name;
      if (drive) saveD.value = drive;
      store();
      return ta.value;
    }
  };
  return win;
};

(function () {
  if (W.HELP['codepage']) return;
  W.HELP['codepage'] = { t: '代码页', h:
    '<h3>代码页（清单第 29 项）</h3>' +
    '<p>代码页就是“同一串字节该按哪张字符表读”。同一个文件按 GBK 读是中文，按 Big5 读就是一堆怪字——' +
    '这不是文件坏了，是读它的表不对。</p>' +
    '<ul>' +
    '<li><b>当前 ANSI 代码页</b>：437（DOS 英文）、936（简体 GBK）、950（繁体 Big5）、932（日文 Shift_JIS）、' +
    '1252（西欧）、65001（UTF-8）。切换后预览会立刻按新代码页重新解码。</li>' +
    '<li><b>选择本地文本文件</b>：只在这台电脑上读取，不上传。程序先看 BOM，再验证字节是否符合 UTF-8 规则，' +
    '最后按高位字节分布猜测 Big5 或 GBK，并把依据写在黄色提示条里——猜测可能不准，随时可以手动改。</li>' +
    '<li><b>存入虚拟盘</b>：把解码后的文本写进 A: 或 C:，同时记住原始字节与代码页，之后可以用记事本的' +
    '「编码」菜单换一种解释。</li>' +
    '<li><b>字体回退</b>：选 932 / 950 时会自动换成带日文、繁体字形的字体栈，缺字形时再交给系统 CJK 字体，尽量不出方块。</li>' +
    '<li><b>字节转储</b>：按 16 字节一行看十六进制与可打印字符，用来判断一个文件到底是什么编码。</li>' +
    '<li>虚拟盘内部统一以 Unicode 存文本；网页版不做二进制文件编辑。</li>' +
    '</ul>' };
  W.HELP_KEYS.push('codepage');
})();
