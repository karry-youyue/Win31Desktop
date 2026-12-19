/* ==========================================================================
   Win31Web · shell.js
   1) W.shell     —— 命令解释器（终端 / PowerShell 共用一套虚拟盘）
   2) W.py        —— Python 子集解释器（Python 编辑器用）
   3) W.cpp       —— C++ 子集编译器 + 解释执行（C++ 编辑器 / C++ 项目用）
   全部纯本地运行，不发任何网络请求。
   ========================================================================== */

/* ---------------- 小工具 ---------------- */
W.slice = function (s, a, b) { return String(s).substring(a, b); };
W.idx = function (arr, v) {
  for (var i = 0; i < arr.length; i++) if (arr[i] === v) return i;
  return -1;
};
W.repeat = function (s, n) {
  var o = '';
  for (var i = 0; i < n; i++) o += s;
  return o;
};

/* ==========================================================================
   1) 命令解释器
   ctx = { dir, drive, kind:'cmd'|'ps', print(s), clear(), exit(), app }
   ========================================================================== */
W.shell = (function () {

  function tokenize(line) {
    var out = [], cur = '', q = '', i, c;
    for (i = 0; i < line.length; i++) {
      c = line.charAt(i);
      if (q) {
        if (c === q) { q = ''; continue; }
        cur += c; continue;
      }
      if (c === '"' || c === "'") { q = c; continue; }
      if (c === ' ' || c === '\t') { if (cur) { out.push(cur); cur = ''; } continue; }
      cur += c;
    }
    if (cur) out.push(cur);
    return out;
  }

  var CMD_HELP = [
    ['DIR [路径]', '列出当前目录的文件和子目录'],
    ['CD [路径]', '切换目录；不带参数显示当前目录'],
    ['MD <目录>', '新建目录'],
    ['RD <目录>', '删除空目录'],
    ['DEL <文件>', '删除文件（先进回收站）'],
    ['COPY <源> <目标>', '复制文件'],
    ['MOVE <源> <目标>', '移动 / 改名'],
    ['REN <旧> <新>', '改名'],
    ['TYPE <文件>', '显示文件内容'],
    ['EDIT <文件>', '用记事本打开'],
    ['FIND "串" <文件>', '在文件里查找'],
    ['TREE', '显示目录树'],
    ['MEM', '显示内存与句柄估算'],
    ['CHKDSK', '检查虚拟盘'],
    ['FORMAT A:', '格式化软盘 A:'],
    ['CLS', '清屏'],
    ['VER', '显示版本'],
    ['DATE / TIME', '显示日期时间'],
    ['SET [名=值]', '查看 / 设置环境变量'],
    ['START <程序>', '启动程序（notepad/calc/paint/...）'],
    ['EXIT', '关闭这个终端窗口']
  ];

  var PS_HELP = [
    ['Get-ChildItem (ls)', '列出目录内容'],
    ['Set-Location (cd)', '切换目录'],
    ['Get-Content (cat)', '显示文件内容'],
    ['Set-Content', '写入文件'],
    ['New-Item', '新建文件 / 目录'],
    ['Remove-Item (rm)', '删除（进回收站）'],
    ['Copy-Item / Move-Item / Rename-Item', '复制 / 移动 / 改名'],
    ['Get-Date', '当前日期时间'],
    ['Get-Process', '列出窗口（相当于任务列表）'],
    ['Get-Volume', '列出驱动器'],
    ['Write-Host', '输出一行文字'],
    ['Start-Process', '启动程序'],
    ['Clear-Host (cls)', '清屏'],
    ['Get-Help', '显示这份帮助']
  ];

  function pad(s, n) { s = String(s); while (s.length < n) s += ' '; return s; }
  function lpad(s, n) { s = String(s); while (s.length < n) s = ' ' + s; return s; }

  function dirOf(p, ctx) { return W.fs.parsePath(p, ctx.dir); }

  /* 列目录（供 DIR / Get-ChildItem / TREE 用） */
  function listing(ctx, drive, dir, pattern) {
    var files = W.fs.dirList(dir, drive), subs = [], i, d;
    if (!pattern) pattern = '*';
    var re = new RegExp('^' + pattern.replace(/\./g, '\\.').replace(/\*/g, '.*').replace(/\?/g, '.') + '$', 'i');
    var outFiles = [];
    for (i = 0; i < files.length; i++) if (re.test(files[i].name)) outFiles.push(files[i]);
    var allDirs = W.fs.dirs(), prefix = dir ? dir + '\\' : '';
    for (i = 0; i < allDirs.length; i++) {
      d = allDirs[i];
      if (d.indexOf(prefix) === 0 && d.substring(prefix.length).indexOf('\\') < 0 && d !== dir) subs.push(d.substring(prefix.length));
    }
    return { files: outFiles, dirs: subs };
  }

  function doDir(ctx, arg, wide) {
    var p = arg ? dirOf(arg, ctx) : { drive: ctx.drive, dir: ctx.dir, name: '' };
    var drive = p.drive || ctx.drive;
    var dir = p.dir;
    var L = listing(ctx, drive, dir, p.name || '*');
    var lines = [], i;
    lines.push(' 驱动器 ' + drive + ': 中的卷是 WIN31WEB');
    lines.push(' 目录 ' + (drive + ':\\' + dir));
    lines.push('');
    var total = 0, nf = 0;
    if (L.dirs.length) {
      for (i = 0; i < L.dirs.length; i++) lines.push(W.dateStr() + '  <DIR>        ' + L.dirs[i]);
    }
    for (i = 0; i < L.files.length; i++) {
      var f = L.files[i];
      total += (f.size || 0); nf++;
      lines.push((f.mtime || '') + '  ' + lpad(f.size || 0, 9) + '  ' + f.name);
    }
    lines.push('');
    lines.push('       ' + nf + ' 个文件   ' + lpad(total, 9) + ' 字节');
    lines.push('       ' + L.dirs.length + ' 个目录');
    return lines.join('\n');
  }

  function doTree(ctx) {
    var dirs = W.fs.dirs(), lines = [], i;
    var root = ctx.drive + ':\\';
    lines.push(root);
    var all = [''];
    for (i = 0; i < dirs.length; i++) all.push(dirs[i]);
    for (i = 0; i < all.length; i++) {
      var d = all[i], depth = d ? d.split('\\').length : 0;
      if (d) lines.push(W.repeat('│  ', depth - 1) + '├─' + d.substring(d.lastIndexOf('\\') + 1));
      var fs = W.fs.dirList(d, ctx.drive), j;
      for (j = 0; j < fs.length; j++) lines.push(W.repeat('│  ', depth) + '   ' + fs[j].name);
    }
    return lines.join('\n');
  }

  function ver() {
    return 'Windows 3.1 桌面模拟器 · 网页版 ' + W.VERSION + '\n构建 ' + W.BUILD_DATE + ' · 纯浏览器实现，无网络共享';
  }

  /* 命令执行主入口 */
  function run(line, ctx) {
    line = W.trim(line);
    if (!line) return '';
    var t = tokenize(line), cmd = t[0], rest = t.slice(1);
    var low = cmd.toLowerCase();
    var isPS = ctx.kind === 'ps';

    /* ---- PowerShell 别名统一 ---- */
    if (isPS) {
      var alias = {
        'ls': 'get-childitem', 'dir': 'get-childitem', 'gci': 'get-childitem',
        'cd': 'set-location', 'sl': 'set-location',
        'cat': 'get-content', 'gc': 'get-content', 'type': 'get-content',
        'rm': 'remove-item', 'del': 'remove-item', 'ri': 'remove-item',
        'mkdir': 'new-item', 'md': 'new-item', 'ni': 'new-item',
        'cp': 'copy-item', 'copy': 'copy-item', 'ci': 'copy-item',
        'mv': 'move-item', 'move': 'move-item', 'mi': 'move-item',
        'cls': 'clear-host', 'clear': 'clear-host',
        'pwd': 'get-location', 'gl': 'get-location',
        'echo': 'write-host', 'write': 'write-host',
        'help': 'get-help', '?': 'get-help'
      };
      if (alias[low]) low = alias[low];
    }

    /* ---- 两个 shell 共用的基础命令 ---- */
    if (low === 'help' || low === 'get-help' || low === '/?') {
      var H = isPS ? PS_HELP : CMD_HELP, out = ['可用命令：'], i;
      for (i = 0; i < H.length; i++) out.push('  ' + pad(H[i][0], isPS ? 34 : 20) + H[i][1]);
      if (!isPS) {
        out.push('');
        out.push('提示：还有 FORMAT A: / CHKDSK / TREE / MEM / START <程序> 等；');
        out.push('      程序名可以是 notepad calc clock mines files control paint write terminal pshell regedit 等。');
      }
      return out.join('\n');
    }
    if (low === 'ver') return ver();
    if (low === 'cls' || low === 'clear-host') { if (ctx.clear) ctx.clear(); return ''; }
    if (low === 'exit' || low === 'quit') { if (ctx.exit) ctx.exit(); return ''; }
    if (low === 'get-location') return ctx.drive + ':\\' + ctx.dir;

    if (low === 'cd' || low === 'set-location' || (isPS && low === 'chdir')) {
      if (!rest.length) return ctx.drive + ':\\' + ctx.dir;
      var target = rest[0];
      if (target === '..') {
        if (ctx.dir) ctx.dir = W.fs.normDir(ctx.dir + '\\..'); else ctx.dir = '';
        return '';
      }
      var tp = dirOf(target, ctx);
      if (tp.drive && tp.drive !== ctx.drive) ctx.drive = tp.drive;
      var want = W.fs.normDir(tp.dir + (tp.name ? '\\' + tp.name : ''));
      var dirs = W.fs.dirs(), ok = (want === ''), k;
      for (k = 0; k < dirs.length; k++) if (dirs[k] === want) ok = true;
      if (!ok) return '目录不存在：' + target;
      ctx.dir = want;
      return '';
    }

    if (low === 'dir' || low === 'get-childitem') {
      return doDir(ctx, rest[0] || '', false);
    }

    if (low === 'md' || low === 'mkdir' || low === 'new-item') {
      var arg = rest[0];
      if (!arg) return '用法：' + (isPS ? 'New-Item -ItemType Directory 名称' : 'MD <目录名>');
      if (isPS && (arg.toLowerCase() === '-itemtype' || arg.charAt(0) === '-')) {
        var nm = rest[rest.length - 1];
        if (nm && nm.charAt(0) === '-') return '用法：New-Item -ItemType Directory 名称';
        arg = nm;
      }
      var mp = dirOf(arg, ctx);
      if (!W.fs.mkdir(mp.dir + (mp.name ? '\\' + mp.name : ''), ctx.drive)) return '目录已存在或无法创建：' + arg;
      return '';
    }

    if (low === 'rd' || low === 'rmdir') {
      var rp = dirOf(rest[0] || '', ctx);
      var rdir = rp.dir + (rp.name ? '\\' + rp.name : '');
      if (!rdir) return '不能删除根目录';
      if (!W.fs.rmdir(rdir, ctx.drive)) return '目录不存在或不为空：' + rest[0];
      return '';
    }

    if (low === 'del' || low === 'erase' || low === 'remove-item') {
      var dp = dirOf(rest[0] || '', ctx);
      if (!dp.name) return '用法：DEL <文件名>';
      var trashed = W.fs.delIn(dp.dir, dp.name, ctx.drive);
      if (!trashed) return '找不到文件：' + rest[0];
      return isPS ? '' : '';
    }

    if (low === 'copy' || low === 'copy-item' || low === 'move' || low === 'move-item') {
      var a1 = rest[0], a2 = rest[1];
      if (isPS) {
        a1 = rest[0] && rest[0].charAt(0) === '-' ? rest[1] : rest[0];
        a2 = rest[0] && rest[0].charAt(0) === '-' ? rest[2] : rest[1];
      }
      if (!a1 || !a2) return '用法：COPY <源文件> <目标>';
      var sp = dirOf(a1, ctx), dpx = dirOf(a2, ctx);
      var src = W.fs.findIn(sp.dir, sp.name, ctx.drive);
      if (!src) return '找不到源文件：' + a1;
      var destName = dpx.name || sp.name;
      W.fs.writeIn(dpx.dir, destName, src.text, ctx.drive);
      if (low === 'move' || low === 'move-item') W.fs.delIn(sp.dir, sp.name, ctx.drive);
      return '';
    }

    if (low === 'ren' || low === 'rename' || low === 'rename-item') {
      var o1 = rest[0], o2 = rest[1];
      if (!o1 || !o2) return '用法：REN <旧名> <新名>';
      var np = dirOf(o1, ctx);
      if (!W.fs.renameIn(np.dir, np.name, o2, ctx.drive)) return '改名失败（找不到文件或新名已存在）';
      return '';
    }

    if (low === 'type' || low === 'get-content' || low === 'more') {
      var fp = dirOf(rest[0] || '', ctx);
      var f = W.fs.findIn(fp.dir, fp.name, ctx.drive);
      if (!f) return '找不到文件：' + rest[0];
      return f.text;
    }

    if (isPS && low === 'set-content') {
      var scPath = rest[0], scVal = '';
      if (rest.length > 1) scVal = rest[rest.length - 1];
      var scp = dirOf(scPath, ctx);
      W.fs.writeIn(scp.dir, scp.name, scVal, ctx.drive);
      return '';
    }

    if (low === 'find') {
      var needle = rest[0] || '', fn = rest[1];
      var fpp = dirOf(fn || '', ctx);
      var ff = W.fs.findIn(fpp.dir, fpp.name, ctx.drive);
      if (!ff) return '找不到文件：' + fn;
      var rows = String(ff.text).split(/\r?\n/), out2 = [], i2;
      for (i2 = 0; i2 < rows.length; i2++) if (rows[i2].toLowerCase().indexOf(needle.toLowerCase()) >= 0) out2.push(rows[i2]);
      return out2.length ? out2.join('\n') : '没有找到 "' + needle + '"';
    }

    if (low === 'tree') return doTree(ctx);

    if (low === 'mem') {
      var wl = W.wins || [], mem = 0, i3, gdi = 0;
      for (i3 = 0; i3 < wl.length; i3++) { mem += wl[i3].memKB || 32; gdi += 6; }
      return '  内存估算：' + (mem + 256) + ' KB（其中窗口 ' + wl.length + ' 个 / ' + mem + ' KB）\n' +
        '  GDI 对象：' + (gdi + 12) + ' 个（上限 1200）\n' +
        '  USER 对象：' + (wl.length * 3 + 20) + ' 个（上限 1200）';
    }

    if (low === 'chkdsk') {
      var u = W.fs.usage();
      return '正在检查 ' + ctx.drive + ': ...\n' +
        '  文件 ' + u.count + ' 个，' + u.bytes + ' 字节\n' +
        '  目录 ' + W.fs.dirs().length + ' 个\n' +
        '  未发现坏扇区。';
    }

    if (low === 'format') {
      var drv = (rest[0] || 'A:').toUpperCase().charAt(0);
      if (drv !== 'A') return '网页版只能格式化软盘 A:（C: 放着你的文档，不允许格式化）';
      var all = W.fs.list('A'), i4;
      for (i4 = all.length - 1; i4 >= 0; i4--) W.fs.delIn(all[i4].dir || '', all[i4].name, 'A');
      return '正在格式化 A: ...\n格式化完成。容量 1.44MB，可用 1.44MB。';
    }

    if (low === 'date') return '当前日期：' + W.dateStr().substring(0, 10);
    if (low === 'time') return '当前时间：' + W.dateStr().substring(11) + ':' + W.pad(new Date().getSeconds(), 2);

    if (low === 'get-date') return W.dateStr() + ':' + W.pad(new Date().getSeconds(), 2);

    if (low === 'set') {
      if (!rest.length) {
        var envs = W.load('env', { 'PROMPT': '$P$G', 'TEMP': 'C:\\TEMP', 'PATH': 'C:\\WINDOWS;C:\\WINDOWS\\SYSTEM' });
        var out3 = [], k2;
        for (k2 in envs) if (envs.hasOwnProperty(k2)) out3.push(k2 + '=' + envs[k2]);
        return out3.join('\n');
      }
      var kv = rest.join(' '), eq = kv.indexOf('=');
      var envs2 = W.load('env', { 'PROMPT': '$P$G', 'TEMP': 'C:\\TEMP', 'PATH': 'C:\\WINDOWS;C:\\WINDOWS\\SYSTEM' });
      if (eq < 0) return '用法：SET 名称=值';
      envs2[W.trim(kv.substring(0, eq)).toUpperCase()] = W.trim(kv.substring(eq + 1));
      W.save('env', envs2);
      return '';
    }

    if (low === 'echo' || low === 'write-host') return rest.join(' ');

    if (low === 'get-process') {
      var rows2 = [], i5;
      for (i5 = 0; i5 < W.wins.length; i5++) {
        rows2.push(pad(W.wins[i5].app, 14) + pad(W.wins[i5].title, 28) + (W.wins[i5].memKB || 0) + ' KB');
      }
      return rows2.length ? rows2.join('\n') : '（没有打开的窗口）';
    }

    if (low === 'get-volume') {
      var u2 = W.fs.usage();
      return 'C:  WIN31WEB   固定    ' + (u2.bytes + 4096) + ' / ' + (2 * 1024 * 1024) + ' 字节\n' +
        'A:  FLOPPY     可移动  ' + W.fs.list('A').length + ' 个文件';
    }

    if (low === 'start' || low === 'run' || low === 'start-process') {
      var prog = (rest[0] || '').toLowerCase().replace(/\.exe$/, '');
      if (!prog) return '用法：START <程序名>';
      var map = {
        notepad: 'notepad', calc: 'calc', clock: 'clock', mines: 'mines', files: 'files',
        control: 'control', paint: 'paint', write: 'write', terminal: 'terminal',
        pshell: 'pshell', regedit: 'regedit', hexedit: 'hexedit', help: 'help',
        sysedit: 'sysedit', cardfile: 'cardfile', calendar: 'calendar',
        solitaire: 'solitaire', tetris: 'tetris', snake: 'snake', reversi: 'reversi',
        cppedit: 'cppedit', pyedit: 'pyedit', chat: 'chat', ie: 'ie'
      };
      if (!map[prog]) return '找不到程序：' + prog + '（可用：' + 'notepad calc clock mines files control paint write terminal pshell regedit' + '）';
      W.launch(map[prog]);
      return '已启动 ' + prog;
    }

    if (low === 'edit' || low === 'notepad') {
      var ep = dirOf(rest[0] || 'NONAME.TXT', ctx);
      W.launch('notepad', { file: (ep.dir ? ep.dir + '\\' : '') + ep.name });
      return '';
    }

    if (low === 'attrib') {
      var ap = dirOf(rest[0] || '', ctx);
      var af = W.fs.findIn(ap.dir, ap.name, ctx.drive);
      if (!af) return '找不到文件：' + rest[0];
      return 'A    ' + (ap.dir ? 'C:\\' + ap.dir + '\\' : 'C:\\') + af.name;
    }

    return '错误的命令或文件名：' + cmd + '\n输入 HELP 看可用命令。';
  }

  return { run: run, tokenize: tokenize, help: CMD_HELP, pshelp: PS_HELP };
})();

/* ==========================================================================
   2) Python 子集解释器
   支持：变量 / 数值 / 字符串 / 列表 / 字典 / if-elif-else / while / for-in
        def / return / break / continue / 常用内建函数 / print / input
   ========================================================================== */
W.py = (function () {

  function PyErr(msg, line) {
    this.message = msg;
    this.line = line || 0;
  }
  PyErr.prototype.toString = function () {
    return '第 ' + this.line + ' 行：' + this.message;
  };

  /* ---------- 词法 ---------- */
  var OPS = ['**=', '//=', '==', '!=', '<=', '>=', '**', '//', '+=', '-=', '*=', '/=', '%=',
    '(', ')', '[', ']', '{', '}', ',', ':', '.', '=', '+', '-', '*', '/', '%', '<', '>'];

  function lex(src, lineNo) {
    var out = [], i = 0, c, s, q;
    src = String(src);
    while (i < src.length) {
      c = src.charAt(i);
      if (c === ' ' || c === '\t' || c === '\r') { i++; continue; }
      if (c === '#') break;
      if (c >= '0' && c <= '9') {
        s = '';
        while (i < src.length && /[0-9.]/.test(src.charAt(i))) { s += src.charAt(i); i++; }
        out.push({ t: 'num', v: parseFloat(s) });
        continue;
      }
      if (c === '"' || c === "'") {
        q = c; i++; s = '';
        while (i < src.length && src.charAt(i) !== q) {
          if (src.charAt(i) === '\\') {
            i++;
            var e = src.charAt(i);
            if (e === 'n') s += '\n';
            else if (e === 't') s += '\t';
            else if (e === 'r') s += '\r';
            else if (e === '\\') s += '\\';
            else if (e === '"') s += '"';
            else if (e === "'") s += "'";
            else s += e;
            i++; continue;
          }
          s += src.charAt(i); i++;
        }
        i++;
        out.push({ t: 'str', v: s });
        continue;
      }
      if (/[A-Za-z_\u4e00-\u9fa5]/.test(c)) {
        s = '';
        while (i < src.length && /[A-Za-z0-9_\u4e00-\u9fa5]/.test(src.charAt(i))) { s += src.charAt(i); i++; }
        out.push({ t: 'name', v: s });
        continue;
      }
      var matched = false, j;
      for (j = 0; j < OPS.length; j++) {
        if (src.substring(i, i + OPS[j].length) === OPS[j]) {
          out.push({ t: 'op', v: OPS[j] });
          i += OPS[j].length; matched = true; break;
        }
      }
      if (!matched) throw new PyErr('无法识别的字符 "' + c + '"', lineNo);
    }
    out.push({ t: 'end', v: '' });
    return out;
  }

  /* ---------- 表达式解析 ---------- */
  function Parser(tokens, lineNo) {
    this.tk = tokens; this.p = 0; this.line = lineNo;
  }
  Parser.prototype.peek = function () { return this.tk[this.p]; };
  Parser.prototype.next = function () { return this.tk[this.p++]; };
  Parser.prototype.isOp = function (v) { var t = this.peek(); return t.t === 'op' && t.v === v; };
  Parser.prototype.eat = function (v) {
    if (this.isOp(v)) { this.p++; return true; }
    return false;
  };
  Parser.prototype.need = function (v) {
    if (!this.eat(v)) throw new PyErr('缺少 "' + v + '"', this.line);
  };

  Parser.prototype.parseExpr = function () { return this.parseOr(); };

  Parser.prototype.parseOr = function () {
    var n = this.parseAnd();
    while (this.peek().t === 'name' && this.peek().v === 'or') {
      this.next();
      n = { k: 'bin', op: 'or', a: n, b: this.parseAnd() };
    }
    return n;
  };
  Parser.prototype.parseAnd = function () {
    var n = this.parseNot();
    while (this.peek().t === 'name' && this.peek().v === 'and') {
      this.next();
      n = { k: 'bin', op: 'and', a: n, b: this.parseNot() };
    }
    return n;
  };
  Parser.prototype.parseNot = function () {
    if (this.peek().t === 'name' && this.peek().v === 'not') { this.next(); return { k: 'un', op: 'not', a: this.parseNot() }; }
    return this.parseCmp();
  };
  Parser.prototype.parseCmp = function () {
    var a = this.parseAdd();
    while (this.peek().t === 'op' && W.idx(['==', '!=', '<', '>', '<=', '>='], this.peek().v) >= 0) {
      var op = this.next().v;
      a = { k: 'bin', op: op, a: a, b: this.parseAdd() };
    }
    if (this.peek().t === 'name' && this.peek().v === 'in') {
      this.next();
      a = { k: 'bin', op: 'in', a: a, b: this.parseAdd() };
    }
    return a;
  };
  Parser.prototype.parseAdd = function () {
    var a = this.parseMul();
    while (this.peek().t === 'op' && (this.peek().v === '+' || this.peek().v === '-')) {
      var op = this.next().v;
      a = { k: 'bin', op: op, a: a, b: this.parseMul() };
    }
    return a;
  };
  Parser.prototype.parseMul = function () {
    var a = this.parseUnary();
    while (this.peek().t === 'op' && W.idx(['*', '/', '//', '%'], this.peek().v) >= 0) {
      var op = this.next().v;
      a = { k: 'bin', op: op, a: a, b: this.parseUnary() };
    }
    return a;
  };
  Parser.prototype.parseUnary = function () {
    if (this.isOp('-')) { this.next(); return { k: 'un', op: '-', a: this.parseUnary() }; }
    if (this.isOp('+')) { this.next(); return this.parseUnary(); }
    return this.parsePower();
  };
  Parser.prototype.parsePower = function () {
    var a = this.parsePostfix();
    if (this.isOp('**')) { this.next(); return { k: 'bin', op: '**', a: a, b: this.parseUnary() }; }
    return a;
  };
  Parser.prototype.parsePostfix = function () {
    var n = this.parseAtom();
    for (; ;) {
      if (this.isOp('(')) {
        this.next();
        var args = [];
        if (!this.isOp(')')) {
          for (; ;) {
            args.push(this.parseExpr());
            if (this.eat(',')) continue;
            break;
          }
        }
        this.need(')');
        n = { k: 'call', f: n, args: args };
        continue;
      }
      if (this.isOp('[')) {
        this.next();
        var idx = this.parseExpr();
        this.need(']');
        n = { k: 'idx', o: n, i: idx };
        continue;
      }
      if (this.isOp('.')) {
        this.next();
        var nm = this.next();
        n = { k: 'attr', o: n, name: nm.v };
        continue;
      }
      break;
    }
    return n;
  };
  Parser.prototype.parseAtom = function () {
    var t = this.peek();
    if (t.t === 'num') { this.next(); return { k: 'lit', v: t.v }; }
    if (t.t === 'str') { this.next(); return { k: 'lit', v: t.v }; }
    if (t.t === 'name') {
      this.next();
      if (t.v === 'True') return { k: 'lit', v: true };
      if (t.v === 'False') return { k: 'lit', v: false };
      if (t.v === 'None') return { k: 'lit', v: null };
      return { k: 'name', v: t.v };
    }
    if (this.eat('(')) {
      var e = this.parseExpr();
      this.need(')');
      return e;
    }
    if (this.eat('[')) {
      var items = [];
      if (!this.isOp(']')) {
        for (; ;) {
          items.push(this.parseExpr());
          if (this.eat(',')) continue;
          break;
        }
      }
      this.need(']');
      return { k: 'list', items: items };
    }
    if (this.eat('{')) {
      var pairs = [];
      if (!this.isOp('}')) {
        for (; ;) {
          var k1 = this.parseExpr();
          this.need(':');
          var v1 = this.parseExpr();
          pairs.push([k1, v1]);
          if (this.eat(',')) continue;
          break;
        }
      }
      this.need('}');
      return { k: 'dict', pairs: pairs };
    }
    throw new PyErr('语法错误：意外的 "' + t.v + '"', this.line);
  };

  /* ---------- 语句 / 块 ---------- */
  function stripComment(s) {
    var q = '', i, c;
    for (i = 0; i < s.length; i++) {
      c = s.charAt(i);
      if (q) { if (c === q) q = ''; continue; }
      if (c === '"' || c === "'") { q = c; continue; }
      if (c === '#') return s.substring(0, i);
    }
    return s;
  }

  function parseBlock(lines, idx, indent) {
    var body = [], i = idx;
    while (i < lines.length) {
      var L = lines[i];
      if (!W.trim(L.text)) { i++; continue; }
      if (L.indent < indent) break;
      if (L.indent > indent) throw new PyErr('缩进错误', L.no);
      var st = parseSimple(L, lines, i, indent);
      body.push(st.node);
      i = st.next;
    }
    return { body: body, next: i };
  }

  function parseSimple(L, lines, i, indent) {
    var text = W.trim(L.text), no = L.no;
    var t = lex(text, no);
    var p = new Parser(t, no);

    /* 复合语句 */
    var word = (t[0].t === 'name') ? t[0].v : '';
    if (word === 'if' || word === 'elif' || word === 'else' || word === 'while' || word === 'for' || word === 'def') {
      var node = { k: word, line: no };
      if (word === 'if') {
        p.next();
        node.branches = [];
        var cond = p.parseExpr();
        p.need(':');
        var blk = parseBlock(lines, i + 1, indent + 1);
        node.branches.push({ cond: cond, body: blk.body });
        var j = blk.next;
        while (j < lines.length && W.trim(lines[j].text).indexOf('elif ') === 0 && lines[j].indent === indent) {
          var p2 = new Parser(lex(W.trim(lines[j].text), lines[j].no), lines[j].no);
          p2.next();
          var c2 = p2.parseExpr(); p2.need(':');
          var b2 = parseBlock(lines, j + 1, indent + 1);
          node.branches.push({ cond: c2, body: b2.body });
          j = b2.next;
        }
        if (j < lines.length && W.trim(lines[j].text) === 'else:' && lines[j].indent === indent) {
          var b3 = parseBlock(lines, j + 1, indent + 1);
          node.els = b3.body;
          j = b3.next;
        }
        return { node: node, next: j };
      }
      if (word === 'while') {
        p.next();
        node.cond = p.parseExpr();
        p.need(':');
        var bw = parseBlock(lines, i + 1, indent + 1);
        node.body = bw.body;
        return { node: node, next: bw.next };
      }
      if (word === 'for') {
        p.next();
        var tgt = p.next();
        if (tgt.t !== 'name') throw new PyErr('for 后面要写变量名', no);
        if (!(p.peek().t === 'name' && p.peek().v === 'in')) throw new PyErr('for 语法：for x in ...', no);
        p.next();
        node.vname = tgt.v;
        node.iter = p.parseExpr();
        p.need(':');
        var bf = parseBlock(lines, i + 1, indent + 1);
        node.body = bf.body;
        return { node: node, next: bf.next };
      }
      if (word === 'def') {
        p.next();
        var fn = p.next();
        if (fn.t !== 'name') throw new PyErr('def 后面要写函数名', no);
        p.need('(');
        var params = [];
        if (!p.isOp(')')) {
          for (; ;) {
            var pn = p.next();
            if (pn.t !== 'name') throw new PyErr('参数名不合法', no);
            params.push(pn.v);
            if (p.eat(',')) continue;
            break;
          }
        }
        p.need(')');
        p.need(':');
        var bd = parseBlock(lines, i + 1, indent + 1);
        node.name = fn.v;
        node.params = params;
        node.body = bd.body;
        return { node: node, next: bd.next };
      }
    }

    if (word === 'return') {
      p.next();
      var re = (p.peek().t === 'end') ? null : p.parseExpr();
      return { node: { k: 'return', v: re, line: no }, next: i + 1 };
    }
    if (word === 'break' || word === 'continue' || word === 'pass') {
      return { node: { k: word, line: no }, next: i + 1 };
    }
    if (word === 'import' || word === 'from') {
      return { node: { k: 'pass', line: no }, next: i + 1 };
    }

    /* 赋值 或 表达式 */
    var save = p.p;
    var first = p.peek();
    if (first.t === 'name') {
      p.next();
      var target = { k: 'name', v: first.v };
      while (p.isOp('[') || p.isOp('.')) {
        if (p.isOp('[')) { p.next(); var ii = p.parseExpr(); p.need(']'); target = { k: 'idx', o: target, i: ii }; }
        else { p.next(); var an = p.next(); target = { k: 'attr', o: target, name: an.v }; }
      }
      if (p.peek().t === 'op' && W.idx(['=', '+=', '-=', '*=', '/=', '%=', '**=', '//='], p.peek().v) >= 0) {
        var op = p.next().v;
        var val = p.parseExpr();
        return { node: { k: 'assign', target: target, op: op, v: val, line: no }, next: i + 1 };
      }
      p.p = save;
    }
    var ex = p.parseExpr();
    return { node: { k: 'expr', v: ex, line: no }, next: i + 1 };
  }

  function prepare(src) {
    var raw = String(src).replace(/\r\n/g, '\n').replace(/\r/g, '\n').split('\n');
    var lines = [], i;
    for (i = 0; i < raw.length; i++) {
      var txt = stripComment(raw[i]).replace(/\t/g, '    ');
      if (!W.trim(txt)) continue;
      var ind = 0;
      while (ind < txt.length && txt.charAt(ind) === ' ') ind++;
      lines.push({ indent: Math.floor(ind / 4), text: txt, no: i + 1 });
    }
    return lines;
  }

  /* ---------- 求值 ---------- */
  function Env(parent) { this.vars = {}; this.parent = parent; }
  Env.prototype.get = function (k) {
    if (this.vars.hasOwnProperty(k)) return this.vars[k];
    if (this.parent) return this.parent.get(k);
    throw new PyErr('名字未定义：' + k, 0);
  };
  Env.prototype.set = function (k, v) { this.vars[k] = v; };
  Env.prototype.has = function (k) {
    if (this.vars.hasOwnProperty(k)) return true;
    return this.parent ? this.parent.has(k) : false;
  };

  function truthy(v) {
    if (v === null || v === undefined || v === false || v === 0 || v === '') return false;
    if (v instanceof Array && !v.length) return false;
    return true;
  }
  function repr(v) {
    if (v === null || v === undefined) return 'None';
    if (v === true) return 'True';
    if (v === false) return 'False';
    if (typeof v === 'string') return v;
    if (v instanceof Array) {
      var o = [], i;
      for (i = 0; i < v.length; i++) o.push(quote(v[i]));
      return '[' + o.join(', ') + ']';
    }
    if (typeof v === 'object') {
      var o2 = [], k;
      for (k in v) if (v.hasOwnProperty(k)) o2.push(quote(k) + ': ' + quote(v[k]));
      return '{' + o2.join(', ') + '}';
    }
    return String(v);
  }
  function quote(v) {
    if (typeof v === 'string') return "'" + v.replace(/\\/g, '\\\\').replace(/'/g, "\\'") + "'";
    return repr(v);
  }

  var BRK = { brk: 1 }, CNT = { cnt: 1 }, RET = function (v) { this.v = v; };

  function Interp(io) { this.io = io || {}; this.globals = new Env(null); this.steps = 0; }

  Interp.prototype.execBlock = function (body, env) {
    for (var i = 0; i < body.length; i++) this.exec(body[i], env);
  };

  Interp.prototype.exec = function (n, env) {
    if (this.steps++ > 400000) throw new PyErr('运行步数超限（可能是死循环）', n.line);
    var self = this, i;
    switch (n.k) {
      case 'pass': return;
      case 'expr':
        self.eval(n.v, env);
        return;
      case 'assign':
        var val = self.eval(n.v, env);
        if (n.op !== '=') {
          var cur = self.eval(n.target, env);
          var o = n.op.substring(0, n.op.length - 1);
          val = self.binop(o, cur, val, n.line);
        }
        self.setTarget(n.target, val, env, n.line);
        return;
      case 'if':
        for (i = 0; i < n.branches.length; i++) {
          if (truthy(self.eval(n.branches[i].cond, env))) { self.execBlock(n.branches[i].body, env); return; }
        }
        if (n.els) self.execBlock(n.els, env);
        return;
      case 'while':
        var guard = 0;
        while (truthy(self.eval(n.cond, env))) {
          if (guard++ > 200000) throw new PyErr('while 循环次数超限', n.line);
          try { self.execBlock(n.body, env); }
          catch (e) {
            if (e === BRK) break;
            if (e === CNT) continue;
            throw e;
          }
        }
        return;
      case 'for':
        var seq = self.eval(n.iter, env), list = [];
        if (seq instanceof Array) list = seq;
        else if (typeof seq === 'string') { for (i = 0; i < seq.length; i++) list.push(seq.charAt(i)); }
        else if (seq && seq.__range) list = seq.items;
        else throw new PyErr('for 只能遍历列表/字符串/range()', n.line);
        for (i = 0; i < list.length; i++) {
          env.set(n.vname, list[i]);
          try { self.execBlock(n.body, env); }
          catch (e2) {
            if (e2 === BRK) break;
            if (e2 === CNT) continue;
            throw e2;
          }
        }
        return;
      case 'def':
        env.set(n.name, { __fn: 1, params: n.params, body: n.body, env: env, name: n.name });
        return;
      case 'return':
        throw new RET(n.v ? self.eval(n.v, env) : null);
      case 'break': throw BRK;
      case 'continue': throw CNT;
    }
    throw new PyErr('未知语句', n.line);
  };

  Interp.prototype.setTarget = function (t, val, env, line) {
    if (t.k === 'name') { env.set(t.v, val); return; }
    if (t.k === 'idx') {
      var o = this.eval(t.o, env), k = this.eval(t.i, env);
      if (o instanceof Array) { o[k] = val; return; }
      if (typeof o === 'object') { o[k] = val; return; }
      if (typeof o === 'string') throw new PyErr('字符串不可修改', line);
    }
    if (t.k === 'attr') {
      var oo = this.eval(t.o, env);
      if (oo && oo.__obj) { oo.data[t.name] = val; return; }
    }
    throw new PyErr('不能赋值给这个表达式', line);
  };

  Interp.prototype.binop = function (op, a, b, line) {
    switch (op) {
      case '+':
        if (typeof a === 'string' || typeof b === 'string') {
          if (typeof a === 'number' || typeof b === 'number') return repr(a) + repr(b);
          return String(a) + String(b);
        }
        if (a instanceof Array && b instanceof Array) return a.concat(b);
        return a + b;
      case '-': return a - b;
      case '*':
        if (typeof a === 'string') return W.repeat(a, b);
        if (a instanceof Array) { var o = [], i; for (i = 0; i < b; i++) o = o.concat(a); return o; }
        return a * b;
      case '/':
        if (b === 0) throw new PyErr('除以零', line);
        return a / b;
      case '//':
        if (b === 0) throw new PyErr('除以零', line);
        return Math.floor(a / b);
      case '%':
        if (typeof a === 'string') return sprintf(a, [b]);
        if (b === 0) throw new PyErr('除以零', line);
        return a % b;
      case '**': return Math.pow(a, b);
      case '==': return a === b;
      case '!=': return a !== b;
      case '<': return a < b;
      case '>': return a > b;
      case '<=': return a <= b;
      case '>=': return a >= b;
      case 'and': return truthy(a) ? b : a;
      case 'or': return truthy(a) ? a : b;
      case 'in':
        if (typeof b === 'string') return b.indexOf(String(a)) >= 0;
        if (b instanceof Array) return W.idx(b, a) >= 0;
        if (b && typeof b === 'object') return b.hasOwnProperty(a);
        return false;
    }
    throw new PyErr('不支持的运算符 ' + op, line);
  };

  function sprintf(fmt, args) {
    var i = 0;
    return String(fmt).replace(/%[sdif%.]/g, function (m) {
      if (m === '%%') return '%';
      var v = args[i++];
      if (m === '%d' || m === '%i') return String(Math.floor(v));
      if (m === '%f') return String(Math.round(v * 1e6) / 1e6);
      return String(v);
    });
  }

  Interp.prototype.callFn = function (fn, args, line) {
    if (fn && fn.__fn) {
      var env = new Env(fn.env), i;
      for (i = 0; i < fn.params.length; i++) env.set(fn.params[i], args[i] === undefined ? null : args[i]);
      try { this.execBlock(fn.body, env); }
      catch (e) { if (e instanceof RET) return e.v; throw e; }
      return null;
    }
    if (fn && fn.__builtin) return fn.fn(args, line);
    throw new PyErr('不是函数，不能调用', line);
  };

  Interp.prototype.eval = function (n, env) {
    var self = this, line = n.line || 0, i;
    switch (n.k) {
      case 'lit': return n.v;
      case 'name':
        if (n.v === 'print') return { __builtin: 1, fn: function (a) { self.out(a.join(' ')); return null; } };
        if (n.v === 'input') return { __builtin: 1, fn: function (a) { return self.inp(a[0]); } };
        if (n.v === 'len') return { __builtin: 1, fn: function (a) { return (a[0] == null) ? 0 : (a[0].length || 0); } };
        if (n.v === 'range') return { __builtin: 1, fn: function (a) { return self.mkRange(a); } };
        if (n.v === 'int') return { __builtin: 1, fn: function (a) { return parseInt(a[0], 10) || 0; } };
        if (n.v === 'float') return { __builtin: 1, fn: function (a) { return parseFloat(a[0]) || 0; } };
        if (n.v === 'str') return { __builtin: 1, fn: function (a) { return repr(a[0]); } };
        if (n.v === 'bool') return { __builtin: 1, fn: function (a) { return truthy(a[0]); } };
        if (n.v === 'abs') return { __builtin: 1, fn: function (a) { return Math.abs(a[0]); } };
        if (n.v === 'round') return { __builtin: 1, fn: function (a) { var p = a[1] || 0, m = Math.pow(10, p); return Math.round(a[0] * m) / m; } };
        if (n.v === 'min' || n.v === 'max') return {
          __builtin: 1, fn: function (a) {
            var arr = (a.length === 1 && a[0] instanceof Array) ? a[0] : a;
            var m = arr[0], j;
            for (j = 1; j < arr.length; j++) if (n.v === 'min' ? arr[j] < m : arr[j] > m) m = arr[j];
            return m;
          }
        };
        if (n.v === 'sum') return { __builtin: 1, fn: function (a) { var s = 0, j; for (j = 0; j < a[0].length; j++) s += a[0][j]; return s; } };
        if (n.v === 'sorted') return { __builtin: 1, fn: function (a) { var c = a[0].slice(0); c.sort(function (x, y) { return x < y ? -1 : (x > y ? 1 : 0); }); return c; } };
        if (n.v === 'list') return { __builtin: 1, fn: function (a) { if (a[0] instanceof Array) return a[0].slice(0); if (typeof a[0] === 'string') return a[0].split(''); return []; } };
        return env.get(n.v);
      case 'list':
        var l = [];
        for (i = 0; i < n.items.length; i++) l.push(self.eval(n.items[i], env));
        return l;
      case 'dict':
        var d = {};
        for (i = 0; i < n.pairs.length; i++) d[self.eval(n.pairs[i][0], env)] = self.eval(n.pairs[i][1], env);
        return d;
      case 'un':
        if (n.op === 'not') return !truthy(self.eval(n.a, env));
        return -self.eval(n.a, env);
      case 'bin':
        return self.binop(n.op, self.eval(n.a, env), self.eval(n.b, env), line);
      case 'idx':
        var o = self.eval(n.o, env), ix = self.eval(n.i, env);
        if (o == null) throw new PyErr('下标访问的对象是空的', line);
        if (o instanceof Array || typeof o === 'string') {
          if (ix < 0) ix = o.length + ix;
          return o[ix];
        }
        return o[ix];
      case 'attr':
        var oo = self.eval(n.o, env);
        return { __attr: 1, obj: oo, name: n.name };
      case 'call':
        var f = self.eval(n.f, env), args = [];
        for (i = 0; i < n.args.length; i++) args.push(self.eval(n.args[i], env));
        if (f && f.__attr) return self.callMethod(f.obj, f.name, args, line);
        return self.callFn(f, args, line);
    }
    throw new PyErr('无法求值', line);
  };

  Interp.prototype.callMethod = function (o, name, args, line) {
    var i;
    if (typeof o === 'string') {
      if (name === 'upper') return o.toUpperCase();
      if (name === 'lower') return o.toLowerCase();
      if (name === 'strip') return W.trim(o);
      if (name === 'split') return o.split(args[0] === undefined ? /\s+/ : args[0]);
      if (name === 'replace') return o.split(args[0]).join(args[1]);
      if (name === 'startswith') return o.indexOf(args[0]) === 0;
      if (name === 'endswith') return o.substring(o.length - args[0].length) === args[0];
      if (name === 'find') return o.indexOf(args[0]);
      if (name === 'join') return args[0].join(o);
      if (name === 'isdigit') return /^[0-9]+$/.test(o);
      if (name === 'count') return o.split(args[0]).length - 1;
    }
    if (o instanceof Array) {
      if (name === 'append') { o.push(args[0]); return null; }
      if (name === 'pop') { return (args.length ? o.splice(args[0], 1)[0] : o.pop()); }
      if (name === 'insert') { o.splice(args[0], 0, args[1]); return null; }
      if (name === 'remove') { var k = W.idx(o, args[0]); if (k >= 0) o.splice(k, 1); return null; }
      if (name === 'index') return W.idx(o, args[0]);
      if (name === 'count') { var c = 0; for (i = 0; i < o.length; i++) if (o[i] === args[0]) c++; return c; }
      if (name === 'sort') { o.sort(function (a, b) { return a < b ? -1 : (a > b ? 1 : 0); }); return null; }
      if (name === 'reverse') { o.reverse(); return null; }
      if (name === 'extend') { var ex = args[0]; for (i = 0; i < ex.length; i++) o.push(ex[i]); return null; }
    }
    if (o && typeof o === 'object') {
      if (name === 'keys') { var ks = []; for (i in o) if (o.hasOwnProperty(i)) ks.push(i); return ks; }
      if (name === 'values') { var vs = []; for (i in o) if (o.hasOwnProperty(i)) vs.push(o[i]); return vs; }
      if (name === 'get') return o.hasOwnProperty(args[0]) ? o[args[0]] : (args[1] === undefined ? null : args[1]);
      if (name === 'items') { var its = []; for (i in o) if (o.hasOwnProperty(i)) its.push([i, o[i]]); return its; }
    }
    throw new PyErr('对象没有方法 ' + name, line);
  };

  Interp.prototype.mkRange = function (a) {
    var start = 0, stop = a[0], step = 1, out = [], i;
    if (a.length >= 2) { start = a[0]; stop = a[1]; }
    if (a.length >= 3) step = a[2];
    if (step === 0) step = 1;
    if (step > 0) for (i = start; i < stop; i += step) out.push(i);
    else for (i = start; i > stop; i += step) out.push(i);
    return { __range: 1, items: out };
  };

  Interp.prototype.out = function (s) {
    s = String(s);
    if (this.io.print) this.io.print(s);
    else if (window.console) console.log(s);
  };
  Interp.prototype.inp = function (prompt) {
    if (this.io.input) return String(this.io.input(prompt || '') || '');
    return '';
  };

  function run(src, io) {
    var lines = prepare(src);
    var parsed = parseBlock(lines, 0, 0);
    var it = new Interp(io);
    /* 预置常用名，保证 range 等在 for 里能用 */
    try {
      it.execBlock(parsed.body, it.globals);
    } catch (e) {
      if (e instanceof RET) return { ok: true };
      if (e && e.message !== undefined && e.line !== undefined) {
        var msg = 'Traceback (most recent call last):\n  ' + e.toString();
        return { ok: false, err: msg };
      }
      return { ok: false, err: '运行错误：' + (e && e.message ? e.message : String(e)) };
    }
    return { ok: true };
  }

  return { run: run, PyErr: PyErr, version: 'Python 3 子集 (web)' };
})();

/* ==========================================================================
   3) C++ 子集：编译（语法/括号/未声明变量检查）+ 解释执行
   支持 int/double/char/bool/string、cout/cin、if/else、while、for、
       函数、数组、注释、#include 忽略
   ========================================================================== */
W.cpp = (function () {

  function CErr(msg, line) { this.message = msg; this.line = line; }
  CErr.prototype.toString = function () { return '第 ' + this.line + ' 行：' + this.message; };

  var KW = ['int', 'double', 'float', 'char', 'bool', 'void', 'long', 'short', 'string', 'if', 'else',
    'while', 'for', 'return', 'break', 'continue', 'using', 'namespace', 'std', 'const', 'true', 'false'];

  function strip(src) {
    src = String(src).replace(/\r\n/g, '\n').replace(/\r/g, '\n');
    var out = [], lines = src.split('\n'), i, line, q, j, c, res;
    var inBlock = false;
    for (i = 0; i < lines.length; i++) {
      line = lines[i]; res = ''; q = '';
      for (j = 0; j < line.length; j++) {
        c = line.charAt(j);
        if (inBlock) {
          if (c === '*' && line.charAt(j + 1) === '/') { inBlock = false; j++; }
          continue;
        }
        if (q) { res += c; if (c === q && line.charAt(j - 1) !== '\\') q = ''; continue; }
        if (c === '"' || c === "'") { q = c; res += c; continue; }
        if (c === '/' && line.charAt(j + 1) === '/') break;
        if (c === '/' && line.charAt(j + 1) === '*') { inBlock = true; j++; continue; }
        res += c;
      }
      out.push(res);
    }
    return out;
  }

  /* 词法（按行给出行号） */
  function lex(lines) {
    var tk = [], i, j, line, c, s, q;
    var ops = ['<<=', '>>=', '<<', '>>', '==', '!=', '<=', '>=', '&&', '||', '++', '--', '+=', '-=', '*=', '/=', '::',
      '(', ')', '{', '}', '[', ']', ';', ',', '<', '>', '=', '+', '-', '*', '/', '%', '!', '&', '.', '?', ':'];
    for (i = 0; i < lines.length; i++) {
      line = lines[i];
      if (/^\s*#/.test(line)) { tk.push({ t: 'nl', v: '\n', line: i + 1 }); continue; }
      j = 0;
      while (j < line.length) {
        c = line.charAt(j);
        if (c === ' ' || c === '\t') { j++; continue; }
        if (c >= '0' && c <= '9') {
          s = '';
          while (j < line.length && /[0-9.]/.test(line.charAt(j))) { s += line.charAt(j); j++; }
          tk.push({ t: 'num', v: parseFloat(s), line: i + 1 });
          continue;
        }
        if (c === '"' || c === "'") {
          q = c; j++; s = '';
          while (j < line.length && line.charAt(j) !== q) {
            if (line.charAt(j) === '\\') {
              j++;
              var e = line.charAt(j);
              if (e === 'n') s += '\n'; else if (e === 't') s += '\t'; else if (e === '\\') s += '\\';
              else if (e === '"') s += '"'; else if (e === "'") s += "'"; else s += e;
              j++; continue;
            }
            s += line.charAt(j); j++;
          }
          j++;
          tk.push({ t: 'str', v: s, line: i + 1 });
          continue;
        }
        if (/[A-Za-z_]/.test(c)) {
          s = '';
          while (j < line.length && /[A-Za-z0-9_]/.test(line.charAt(j))) { s += line.charAt(j); j++; }
          tk.push({ t: 'id', v: s, line: i + 1 });
          continue;
        }
        var m = false, k;
        for (k = 0; k < ops.length; k++) {
          if (line.substring(j, j + ops[k].length) === ops[k]) {
            tk.push({ t: 'op', v: ops[k], line: i + 1 });
            j += ops[k].length; m = true; break;
          }
        }
        if (!m) throw new CErr('无法识别的字符 "' + c + '"', i + 1);
      }
      tk.push({ t: 'nl', v: '\n', line: i + 1 });
    }
    tk.push({ t: 'eof', v: '', line: lines.length });
    return tk;
  }

  function P(tk) { this.tk = tk; this.p = 0; }
  P.prototype.peek = function () { return this.tk[this.p]; };
  P.prototype.next = function () { return this.tk[this.p++]; };
  P.prototype.skipNL = function () { while (this.peek().t === 'nl') this.p++; };
  P.prototype.isOp = function (v) { var t = this.peek(); return t.t === 'op' && t.v === v; };
  P.prototype.isId = function (v) { var t = this.peek(); return t.t === 'id' && t.v === v; };
  P.prototype.eat = function (v) { if (this.isOp(v)) { this.p++; return true; } return false; };
  P.prototype.need = function (v) {
    if (!this.eat(v)) throw new CErr('缺少 "' + v + '"', this.peek().line);
  };

  var TYPES = { 'int': 1, 'double': 1, 'float': 1, 'char': 1, 'bool': 1, 'long': 1, 'short': 1, 'void': 1, 'string': 1 };

  /* 语句 */
  P.prototype.block = function () {
    this.skipNL();
    this.need('{');
    var body = [];
    for (; ;) {
      this.skipNL();
      if (this.eat('}')) break;
      if (this.peek().t === 'eof') throw new CErr('缺少 "}"', this.peek().line);
      var s = this.stmt();
      if (s) body.push(s);
      this.skipNL();
    }
    return body;
  };

  P.prototype.stmt = function () {
    this.skipNL();
    var t = this.peek(), line = t.line, self = this;
    if (t.t === 'op' && t.v === '{') return { k: 'block', body: this.block(), line: line };
    if (t.t === 'op' && t.v === ';') { this.next(); return null; }
    if (t.t === 'id') {
      if (t.v === 'if') {
        this.next(); this.need('(');
        var c = this.expr(); this.need(')');
        var th = this.stmt();
        this.skipNL();
        var el = null;
        if (this.isId('else')) { this.next(); el = this.stmt(); }
        return { k: 'if', c: c, t: th, e: el, line: line };
      }
      if (t.v === 'while') {
        this.next(); this.need('(');
        var wc = this.expr(); this.need(')');
        return { k: 'while', c: wc, body: this.stmt(), line: line };
      }
      if (t.v === 'for') {
        this.next(); this.need('(');
        var init = null;
        if (!this.isOp(';')) {
          /* for (int i = 1; ...) —— 初始化处允许带类型的声明 */
          if (TYPES[this.peek().v] || this.peek().v === 'const') {
            var fl = this.peek().line;
            var ftype = this.next().v;
            if (ftype === 'const') ftype = this.next().v;
            var fnt1 = this.next();
            if (fnt1.t !== 'id') throw new CErr('声明缺少变量名', fl);
            var fd1 = { k: 'decl', type: ftype, name: fnt1.v, line: fl, init: null, size: null };
            if (this.eat('=')) fd1.init = this.expr();
            if (this.isOp(',')) {
              var flist = [fd1];
              while (this.eat(',')) {
                var fnt2 = this.next();
                if (fnt2.t !== 'id') throw new CErr('声明缺少变量名', fl);
                var fd2 = { k: 'decl', type: ftype, name: fnt2.v, line: fl, init: null, size: null };
                if (this.eat('=')) fd2.init = this.expr();
                flist.push(fd2);
              }
              init = { k: 'decls', list: flist, line: fl };
            } else init = fd1;
          } else init = this.simple();
        }
        this.need(';');
        var cond = this.isOp(';') ? null : this.expr();
        this.need(';');
        var step = this.isOp(')') ? null : this.simple();
        this.need(')');
        return { k: 'for', init: init, cond: cond, step: step, body: this.stmt(), line: line };
      }
      if (t.v === 'return') {
        this.next();
        var v = this.isOp(';') ? null : this.expr();
        this.need(';');
        return { k: 'return', v: v, line: line };
      }
      if (t.v === 'break') { this.next(); this.need(';'); return { k: 'break', line: line }; }
      if (t.v === 'continue') { this.next(); this.need(';'); return { k: 'continue', line: line }; }
      if (t.v === 'using' || t.v === 'namespace') {
        while (!this.isOp(';') && this.peek().t !== 'eof') this.next();
        this.eat(';');
        return null;
      }
      if (t.v === 'cout' || t.v === 'cin') {
        this.next();
        var chain = [];
        var dir = t.v === 'cout' ? '<<' : '>>';
        for (; ;) {
          this.skipNL();
          if (this.peek().t === 'op' && this.peek().v === dir) {
            this.next();
            chain.push(this.expr());
            continue;
          }
          break;
        }
        this.eat(';');
        return { k: t.v, chain: chain, line: line };
      }
      /* 声明 */
      if (TYPES[t.v] || (t.v === 'const')) {
        var type = this.next().v;
        if (type === 'const') { type = this.next().v; }
        this.skipNL();
        var nameTk = this.next();
        if (nameTk.t !== 'id') throw new CErr('声明缺少变量名', line);
        var decl = { k: 'decl', type: type, name: nameTk.v, line: line, init: null, size: null };
        /* 函数定义：int main() { ... } —— 变量声明分支要先让路 */
        if (this.isOp('(')) {
          this.next();
          var fparams = [];
          if (!this.isOp(')')) {
            for (; ;) {
              var fpt = this.next().v;
              if (fpt === 'const') fpt = this.next().v;
              var fpn = this.next();
              if (fpn.t !== 'id') throw new CErr('参数缺少名字', line);
              var fpr = { type: fpt, name: fpn.v };
              if (this.eat('[')) { this.need(']'); fpr.arr = true; }
              fparams.push(fpr);
              if (this.eat(',')) continue;
              break;
            }
          }
          this.need(')');
          var fbody = this.block();
          return { k: 'func', ret: type, name: nameTk.v, params: fparams, body: fbody, line: line };
        }
        if (this.eat('[')) {
          decl.size = this.expr();
          this.need(']');
        }
        if (this.eat('=')) {
          if (this.isOp('{')) {
            this.next();
            var items = [];
            if (!this.isOp('}')) {
              for (; ;) {
                items.push(this.expr());
                if (this.eat(',')) continue;
                break;
              }
            }
            this.need('}');
            decl.init = { k: 'list', items: items };
          } else {
            decl.init = this.expr();
          }
        }
        if (this.isOp(',')) {
          var dlist = [decl];
          while (this.eat(',')) {
            var nt2 = this.next();
            if (nt2.t !== 'id') throw new CErr('声明缺少变量名', line);
            var d2 = { k: 'decl', type: type, name: nt2.v, line: line, init: null, size: null };
            if (this.eat('[')) { d2.size = this.expr(); this.need(']'); }
            if (this.eat('=')) d2.init = this.expr();
            dlist.push(d2);
          }
          this.eat(';');
          return { k: 'decls', list: dlist, line: line };
        }
        this.eat(';');
        return decl;
      }
      /* 函数定义 / 调用 */
      var save = this.p;
      var typeOrName = this.next().v;
      if (TYPES[typeOrName]) {
        var fname = this.next();
        if (fname.t === 'id' && this.isOp('(')) {
          this.next();
          var params = [];
          if (!this.isOp(')')) {
            for (; ;) {
              var pt = this.next().v;
              var pn = this.next();
              var pr = { type: pt, name: pn.v };
              if (this.eat('[')) { this.need(']'); pr.arr = true; }
              params.push(pr);
              if (this.eat(',')) continue;
              break;
            }
          }
          this.need(')');
          var body = this.block();
          return { k: 'func', ret: typeOrName, name: fname.v, params: params, body: body, line: line };
        }
      }
      this.p = save;
    }
    var s2 = this.simple();
    this.need(';');
    return s2;
  };

  /* 表达式语句（含赋值、++、--） */
  P.prototype.simple = function () {
    this.skipNL();
    var line = this.peek().line;
    var e = this.expr();
    this.skipNL();
    if (this.peek().t === 'op' && W.idx(['=', '+=', '-=', '*=', '/=', '%=', '<<=', '>>='], this.peek().v) >= 0) {
      var op = this.next().v;
      var v = this.expr();
      return { k: 'assign', target: e, op: op, v: v, line: line };
    }
    return { k: 'expr', v: e, line: line };
  };

  /* 表达式 */
  P.prototype.expr = function () { return this.parseAssignExpr(); };
  P.prototype.parseAssignExpr = function () { return this.parseOr(); };
  P.prototype.parseOr = function () {
    var a = this.parseAnd();
    while (this.isOp('||')) { this.next(); a = { k: 'bin', op: '||', a: a, b: this.parseAnd(), line: a.line }; }
    return a;
  };
  P.prototype.parseAnd = function () {
    var a = this.parseCmp();
    while (this.isOp('&&')) { this.next(); a = { k: 'bin', op: '&&', a: a, b: this.parseCmp(), line: a.line }; }
    return a;
  };
  P.prototype.parseCmp = function () {
    var a = this.parseAdd();
    while (this.peek().t === 'op' && W.idx(['==', '!=', '<', '>', '<=', '>='], this.peek().v) >= 0) {
      var op = this.next().v;
      a = { k: 'bin', op: op, a: a, b: this.parseAdd(), line: a.line };
    }
    return a;
  };
  P.prototype.parseAdd = function () {
    var a = this.parseMul();
    while (this.isOp('+') || this.isOp('-')) {
      var op = this.next().v;
      a = { k: 'bin', op: op, a: a, b: this.parseMul(), line: a.line };
    }
    return a;
  };
  P.prototype.parseMul = function () {
    var a = this.parseUnary();
    while (this.isOp('*') || this.isOp('/') || this.isOp('%')) {
      var op = this.next().v;
      a = { k: 'bin', op: op, a: a, b: this.parseUnary(), line: a.line };
    }
    return a;
  };
  P.prototype.parseUnary = function () {
    var t = this.peek();
    if (t.t === 'op' && (t.v === '-' || t.v === '!' || t.v === '+')) {
      this.next();
      return { k: 'un', op: t.v, a: this.parseUnary(), line: t.line };
    }
    if (t.t === 'op' && (t.v === '++' || t.v === '--')) {
      this.next();
      return { k: 'pre', op: t.v, a: this.parsePostfix(), line: t.line };
    }
    return this.parsePostfix();
  };
  P.prototype.parsePostfix = function () {
    var n = this.parseAtom();
    for (; ;) {
      if (this.isOp('(')) {
        this.next();
        var args = [];
        if (!this.isOp(')')) {
          for (; ;) {
            args.push(this.expr());
            if (this.eat(',')) continue;
            break;
          }
        }
        this.need(')');
        n = { k: 'call', f: n, args: args, line: n.line };
        continue;
      }
      if (this.isOp('[')) {
        this.next();
        var ix = this.expr();
        this.need(']');
        n = { k: 'idx', o: n, i: ix, line: n.line };
        continue;
      }
      if (this.isOp('.')) {
        this.next();
        var nm = this.next().v;
        n = { k: 'member', o: n, name: nm, line: n.line };
        continue;
      }
      if (this.isOp('++') || this.isOp('--')) {
        var op = this.next().v;
        n = { k: 'post', op: op, a: n, line: n.line };
        continue;
      }
      break;
    }
    return n;
  };
  P.prototype.parseAtom = function () {
    var t = this.peek();
    if (t.t === 'num') { this.next(); return { k: 'num', v: t.v, line: t.line }; }
    if (t.t === 'str') { this.next(); return { k: 'str', v: t.v, line: t.line }; }
    if (t.t === 'id') {
      this.next();
      if (t.v === 'true') return { k: 'num', v: 1, line: t.line };
      if (t.v === 'false') return { k: 'num', v: 0, line: t.line };
      if (t.v === 'endl' || t.v === 'std') return { k: 'name', v: t.v, line: t.line };
      if (t.v === 'NULL') return { k: 'num', v: 0, line: t.line };
      return { k: 'name', v: t.v, line: t.line };
    }
    if (this.eat('(')) {
      var e = this.expr();
      this.need(')');
      return e;
    }
    throw new CErr('语法错误：意外的 "' + (t.v === '\n' ? '换行' : t.v) + '"', t.line);
  };

  P.prototype.program = function () {
    var funcs = [], globals = [], i;
    for (; ;) {
      this.skipNL();
      if (this.peek().t === 'eof') break;
      var s = this.stmt();
      if (!s) continue;
      if (s.k === 'func') funcs.push(s);
      else globals.push(s);
      this.skipNL();
    }
    return { funcs: funcs, globals: globals };
  };

  /* ---------- 执行 ---------- */
  function Scope(parent) { this.vars = {}; this.parent = parent; }
  Scope.prototype.get = function (k) {
    if (this.vars.hasOwnProperty(k)) return this.vars[k];
    if (this.parent) return this.parent.get(k);
    return undefined;
  };
  Scope.prototype.declare = function (k, v) { this.vars[k] = v; };
  Scope.prototype.set = function (k, v) {
    if (this.vars.hasOwnProperty(k)) { this.vars[k] = v; return true; }
    if (this.parent && this.parent.has(k)) return this.parent.set(k, v);
    this.vars[k] = v; return true;
  };
  Scope.prototype.has = function (k) {
    if (this.vars.hasOwnProperty(k)) return true;
    return this.parent ? this.parent.has(k) : false;
  };

  var BRK = { b: 1 }, CNT = { c: 1 };
  function Ret(v) { this.v = v; }

  function toStr(v) {
    if (v === null || v === undefined) return '';
    if (v === true) return '1';
    if (v === false) return '0';
    return String(v);
  }

  function Interp(io) { this.io = io || {}; this.out = []; this.steps = 0; this.funcs = {}; }
  Interp.prototype.print = function (s) {
    this.out.push(s);
    if (this.io.print) this.io.print(s);
  };

  Interp.prototype.runBlock = function (body, sc) {
    for (var i = 0; i < body.length; i++) this.exec(body[i], sc);
  };

  Interp.prototype.exec = function (n, sc) {
    if (this.steps++ > 500000) throw new CErr('运行步数超限（可能是死循环）', n.line);
    var self = this, i;
    switch (n.k) {
      case 'block':
        this.runBlock(n.body, new Scope(sc));
        return;
      case 'decls':
        /* int i, s = 0; —— 同类型多变量声明 */
        for (i = 0; i < n.list.length; i++) this.exec(n.list[i], sc);
        return;
      case 'decl':
        var val = null;
        if (n.size) {
          var sz = self.eval(n.size, sc);
          val = [];
          for (i = 0; i < sz; i++) val.push(0);
        } else if (n.init) {
          if (n.init.k === 'list') {
            val = [];
            for (i = 0; i < n.init.items.length; i++) val.push(self.eval(n.init.items[i], sc));
          } else val = self.eval(n.init, sc);
        } else val = (n.type === 'string') ? '' : 0;
        sc.declare(n.name, val);
        return;
      case 'assign':
        var v2 = self.eval(n.v, sc);
        if (n.op !== '=') {
          var cur = self.eval(n.target, sc);
          var o = n.op.substring(0, n.op.length - 1);
          v2 = self.binop(o, cur, v2, n.line);
        }
        self.assign(n.target, v2, sc, n.line);
        return;
      case 'expr':
        self.eval(n.v, sc);
        return;
      case 'if':
        if (self.truthy(self.eval(n.c, sc))) { if (n.t) self.exec(n.t, sc); }
        else if (n.e) self.exec(n.e, sc);
        return;
      case 'while':
        var g = 0;
        while (self.truthy(self.eval(n.c, sc))) {
          if (g++ > 200000) throw new CErr('while 循环次数超限', n.line);
          try { self.exec(n.body, sc); } catch (e) { if (e === BRK) break; if (e === CNT) continue; throw e; }
        }
        return;
      case 'for':
        var fsc = new Scope(sc);
        if (n.init) self.exec(n.init, fsc);
        var g2 = 0;
        while (n.cond === null || self.truthy(self.eval(n.cond, fsc))) {
          if (g2++ > 200000) throw new CErr('for 循环次数超限', n.line);
          try { self.exec(n.body, fsc); } catch (e2) { if (e2 === BRK) break; if (e2 === CNT) { } else throw e2; }
          if (n.step) self.exec(n.step, fsc);
        }
        return;
      case 'return':
        throw new Ret(n.v ? self.eval(n.v, sc) : null);
      case 'break': throw BRK;
      case 'continue': throw CNT;
      case 'cout':
        var buf = '';
        for (i = 0; i < n.chain.length; i++) {
          var e = n.chain[i];
          if (e.k === 'name' && e.v === 'endl') { buf += '\n'; continue; }
          buf += toStr(self.eval(e, sc));
        }
        self.print(buf);
        return;
      case 'cin':
        for (i = 0; i < n.chain.length; i++) {
          var tv = n.chain[i];
          var raw = self.io.input ? self.io.input('') : '';
          var num = parseFloat(raw);
          var vv = isNaN(num) ? raw : num;
          self.assign(tv, vv, sc, n.line);
        }
        return;
      case 'func':
        return;
    }
    throw new CErr('未知语句', n.line);
  };

  Interp.prototype.truthy = function (v) {
    if (v === null || v === undefined) return false;
    if (typeof v === 'number') return v !== 0;
    if (typeof v === 'string') return v.length > 0;
    return true;
  };

  Interp.prototype.assign = function (target, val, sc, line) {
    if (target.k === 'name') { sc.set(target.v, val); return; }
    if (target.k === 'idx') {
      var o = this.eval(target.o, sc), ix = this.eval(target.i, sc);
      if (!(o instanceof Array)) throw new CErr('下标赋值的目标不是数组', line);
      o[ix] = val; return;
    }
    throw new CErr('不能赋值给这个表达式', line);
  };

  Interp.prototype.binop = function (op, a, b, line) {
    switch (op) {
      case '+':
        if (typeof a === 'string' || typeof b === 'string') return toStr(a) + toStr(b);
        return a + b;
      case '-': return a - b;
      case '*': return a * b;
      case '/':
        if (b === 0) throw new CErr('除以零', line);
        return (typeof a === 'number' && (a % 1 !== 0 || b % 1 !== 0)) ? a / b : Math.floor(a / b);
      case '%':
        if (b === 0) throw new CErr('取模零', line);
        return a % b;
      case '==': return a == b ? 1 : 0;
      case '!=': return a != b ? 1 : 0;
      case '<': return a < b ? 1 : 0;
      case '>': return a > b ? 1 : 0;
      case '<=': return a <= b ? 1 : 0;
      case '>=': return a >= b ? 1 : 0;
      case '&&': return (this.truthy(a) && this.truthy(b)) ? 1 : 0;
      case '||': return (this.truthy(a) || this.truthy(b)) ? 1 : 0;
    }
    throw new CErr('不支持的运算符 ' + op, line);
  };

  Interp.prototype.eval = function (n, sc) {
    var self = this, i;
    switch (n.k) {
      case 'num': return n.v;
      case 'str': return n.v;
      case 'name':
        if (n.v === 'endl') return '\n';
        if (n.v === 'std') return { __std: 1 };
        var v = sc.get(n.v);
        if (v === undefined) throw new CErr('使用了未声明的变量：' + n.v, n.line);
        return v;
      case 'un':
        if (n.op === '!') return self.truthy(self.eval(n.a, sc)) ? 0 : 1;
        if (n.op === '-') return -self.eval(n.a, sc);
        return self.eval(n.a, sc);
      case 'pre':
      case 'post':
        var cur = self.eval(n.a, sc), nv = n.op === '++' ? cur + 1 : cur - 1;
        self.assign(n.a, nv, sc, n.line);
        return n.k === 'post' ? cur : nv;
      case 'bin':
        if (n.op === '&&') return (self.truthy(self.eval(n.a, sc)) && self.truthy(self.eval(n.b, sc))) ? 1 : 0;
        if (n.op === '||') return (self.truthy(self.eval(n.a, sc)) || self.truthy(self.eval(n.b, sc))) ? 1 : 0;
        return self.binop(n.op, self.eval(n.a, sc), self.eval(n.b, sc), n.line);
      case 'idx':
        var o = self.eval(n.o, sc), ix = self.eval(n.i, sc);
        if (typeof o === 'string') return o.charAt(ix);
        if (!(o instanceof Array)) return 0;
        return o[ix] === undefined ? 0 : o[ix];
      case 'member':
        var oo = self.eval(n.o, sc);
        if (oo && oo.__std) return { __std: 1, member: n.name };
        return null;
      case 'call':
        var fname = n.f;
        if (fname.k === 'member' && fname.o.k === 'name' && fname.o.v === 'std') {
          fname = { k: 'name', v: 'std::' + fname.name };
        }
        var nm = (fname.k === 'name') ? fname.v : null;
        if (nm === 'std::cout' || nm === 'cout') return null;
        var args = [];
        for (i = 0; i < n.args.length; i++) args.push(self.eval(n.args[i], sc));
        if (nm === 'pow') return Math.pow(args[0], args[1]);
        if (nm === 'sqrt') return Math.sqrt(args[0]);
        if (nm === 'abs') return Math.abs(args[0]);
        if (nm === 'printf') { return 0; }
        if (self.funcs[nm]) return self.callUser(nm, args, n.line);
        throw new CErr('调用了不存在的函数：' + nm, n.line);
    }
    throw new CErr('无法求值', n.line);
  };

  Interp.prototype.callUser = function (name, args, line) {
    var f = this.funcs[name], sc = new Scope(this.globalScope), i;
    for (i = 0; i < f.params.length; i++) {
      var p = f.params[i];
      if (p.arr) {
        var arr = args[i], sz = arr instanceof Array ? arr.length : 0, cp = [];
        for (var j = 0; j < sz; j++) cp.push(arr[j]);
        sc.declare(p.name, cp);
      } else {
        sc.declare(p.name, args[i] === undefined ? 0 : args[i]);
      }
    }
    try { this.runBlock(f.body, sc); }
    catch (e) { if (e instanceof Ret) return e.v; throw e; }
    return 0;
  };

  /* 编译：语法检查 + 生成可执行结构 */
  function compile(src) {
    try {
      var lines = strip(src);
      var tk = lex(lines);
      var p = new P(tk);
      var prog = p.program();
      var i, hasMain = false;
      for (i = 0; i < prog.funcs.length; i++) if (prog.funcs[i].name === 'main') hasMain = true;
      if (!hasMain) return { ok: false, err: '链接错误：没有找到 int main()' };
      var warn = [];
      if (prog.funcs.length > 12) warn.push('提示：函数较多，网页版编译器只做子集检查。');
      return { ok: true, prog: prog, warn: warn };
    } catch (e) {
      if (e && e.line !== undefined) return { ok: false, err: '编译错误：' + e.toString() };
      return { ok: false, err: '编译错误：' + (e && e.message ? e.message : String(e)) };
    }
  }

  function runCompiled(prog, io) {
    var it = new Interp(io), i;
    it.globalScope = new Scope(null);
    for (i = 0; i < prog.globals.length; i++) {
      try { it.exec(prog.globals[i], it.globalScope); } catch (e) { }
    }
    for (i = 0; i < prog.funcs.length; i++) it.funcs[prog.funcs[i].name] = prog.funcs[i];
    try {
      it.callUser('main', [], 0);
    } catch (e2) {
      if (e2 instanceof Ret) { }
      else if (e2 && e2.line !== undefined) return { ok: false, err: '运行时错误：' + e2.toString(), out: it.out.join('') };
      else return { ok: false, err: '运行时错误：' + (e2 && e2.message ? e2.message : String(e2)), out: it.out.join('') };
    }
    return { ok: true, out: it.out.join('') };
  }

  /* 一键编译运行 */
  function compileRun(src, io) {
    var c = compile(src);
    if (!c.ok) return { ok: false, err: c.err, out: '' };
    var r = runCompiled(c.prog, io);
    return r;
  }

  return { compile: compile, runCompiled: runCompiled, compileRun: compileRun, version: 'Win31 C++ 子集编译器 (web)' };
})();