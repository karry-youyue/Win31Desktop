/* ==========================================================================
   Win31Web · fs.js
   虚拟文件系统（C: 自有文档 / A: 软盘区 / 回收站），全部存在浏览器本地
   注意：网页版不提供任何网络共享、网络驱动器能力（按需求停用）
   ========================================================================== */
W.fs = (function () {

  function defFiles() {
    return [
      { name: 'README.TXT', text: '欢迎使用 Win31 Desktop 网页版。\r\n\r\n这是一套在浏览器里重新实现的 Windows 3.1 风格桌面：\r\n窗口可以拖动、缩放、最小化、最大化，程序管理器的程序项可以拖动排序，\r\n记事本的文件保存在你自己的浏览器里，不会上传到任何服务器。\r\n\r\n按 F1 可以随时打开帮助。', size: 0, mtime: W.dateStr() },
      { name: 'AUTOEXEC.BAT', text: '@ECHO OFF\r\nPROMPT $P$G\r\nPATH C:\\WINDOWS;C:\\WINDOWS\\SYSTEM\r\nSET TEMP=C:\\TEMP\r\n', size: 0, mtime: W.dateStr() },
      { name: 'WIN.INI', text: '[windows]\r\nload=\r\nrun=\r\nBeep=yes\r\nNullPort=None\r\n\r\n[Desktop]\r\nPattern=(None)\r\nWallpaper=(None)\r\nTileWallpaper=1\r\n\r\n[intl]\r\nsLanguage=chs\r\n', size: 0, mtime: W.dateStr() }
    ];
  }

  var api = {};

  function files() {
    var v = W.load('fs.files', null);
    if (!v || !v.length) { v = defFiles(); W.save('fs.files', v); }
    return v;
  }
  function saveFiles(v) { W.save('fs.files', v); }

  api.list = function (drive) {
    var v = files(), out = [], i;
    for (i = 0; i < v.length; i++) {
      var isA = (v[i].drive === 'A');
      if (drive === 'A' && !isA) continue;
      if (drive === 'C' && isA) continue;
      out.push(v[i]);
    }
    return out;
  };

  /* ---------- 目录支持（给终端 / PowerShell / 文件管理器用） ---------- */
  function normDir(d) {
    d = W.trim(String(d == null ? '' : d)).replace(/^[\\\/]+|[\\\/]+$/g, '');
    if (!d) return '';
    var p = d.replace(/\//g, '\\').split('\\'), out = [], i;
    for (i = 0; i < p.length; i++) {
      if (p[i] === '' || p[i] === '.') continue;
      if (p[i] === '..') { out.pop(); continue; }
      out.push(p[i].toUpperCase());
    }
    return out.join('\\');
  }
  api.normDir = normDir;

  api.dirList = function (dir, drive) {
    dir = normDir(dir);
    var v = files(), out = [], i;
    for (i = 0; i < v.length; i++) {
      if (drive === 'A' && v[i].drive !== 'A') continue;
      if (drive !== 'A' && v[i].drive === 'A') continue;
      if (normDir(v[i].dir || '') === dir) out.push(v[i]);
    }
    return out;
  };

  api.mkdir = function (dir, drive) {
    dir = normDir(dir);
    if (!dir) return false;
    var v = files(), i;
    for (i = 0; i < v.length; i++) if (v[i].isdir && normDir(v[i].name) === dir && (v[i].drive || 'C') === (drive || 'C')) return false;
    v.push({ name: dir, text: '', size: 0, mtime: W.dateStr(), drive: drive || 'C', dir: '', isdir: 1 });
    saveFiles(v);
    return true;
  };

  api.rmdir = function (dir, drive) {
    dir = normDir(dir);
    var v = files(), i, k = -1;
    for (i = 0; i < v.length; i++) if (v[i].isdir && normDir(v[i].name) === dir && (v[i].drive || 'C') === (drive || 'C')) { k = i; break; }
    if (k < 0) return false;
    for (i = 0; i < v.length; i++) if (normDir(v[i].dir || '') === dir && !v[i].isdir) return false;
    v.splice(k, 1);
    saveFiles(v);
    return true;
  };

  api.dirs = function () {
    var v = files(), out = [], i;
    for (i = 0; i < v.length; i++) if (v[i].isdir) out.push(normDir(v[i].name));
    return out;
  };

  /* 按目录写文件（终端 / 编辑器用） */
  api.writeIn = function (dir, name, text, drive) {
    dir = normDir(dir);
    name = String(name).toUpperCase().replace(/^.*[\\\/]/, '');
    var v = files(), i, rec = null;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === name && normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) { rec = v[i]; break; }
    }
    if (rec && rec.at && rec.at.ro) return null;      /* 只读文件不许改 */
    if (!rec) { rec = { name: name, text: '', size: 0, mtime: '', dir: dir, drive: drive || 'C' }; v.push(rec); }
    rec.text = text;
    rec.size = text.length;
    rec.mtime = W.dateStr();
    saveFiles(v);
    return rec;
  };

  api.findIn = function (dir, name, drive) {
    dir = normDir(dir);
    name = String(name).toUpperCase();
    var v = files(), i;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === name && normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) return v[i];
    }
    return null;
  };

  api.read = function (name) {
    var v = files(), i;
    for (i = 0; i < v.length; i++) if (v[i].name.toUpperCase() === String(name).toUpperCase()) return v[i];
    return null;
  };

  api.write = function (name, text, drive) {
    name = String(name).toUpperCase();
    var v = files(), i, rec = null;
    for (i = 0; i < v.length; i++) if (v[i].name === name) { rec = v[i]; break; }
    if (rec && rec.at && rec.at.ro) return null;      /* 只读文件不许改 */
    if (!rec) { rec = { name: name, text: '', size: 0, mtime: '' }; v.push(rec); }
    rec.text = text;
    rec.size = text.length;
    rec.mtime = W.dateStr();
    rec.drive = drive || 'C';
    saveFiles(v);
    return rec;
  };

  api.del = function (name) {
    name = String(name).toUpperCase();
    var v = files(), t = W.load('fs.trash', []), i;
    for (i = 0; i < v.length; i++) {
      if (v[i].name === name) {
        if (v[i].at && v[i].at.ro) return false;
        t.push({ name: v[i].name, text: v[i].text, size: v[i].size, mtime: v[i].mtime, deleted: W.dateStr() });
        v.splice(i, 1);
        saveFiles(v);
        W.save('fs.trash', t);
        if (api.trimTrash) api.trimTrash();
        return true;
      }
    }
    return false;
  };

  api.trash = function () { return W.load('fs.trash', []); };

  api.restore = function (idx) {
    var t = W.load('fs.trash', []), v = files();
    if (idx < 0 || idx >= t.length) return false;
    var rec = t[idx];
    v.push({ name: rec.name, text: rec.text, size: rec.size, mtime: W.dateStr(), drive: 'C' });
    t.splice(idx, 1);
    saveFiles(v);
    W.save('fs.trash', t);
    return true;
  };

  api.emptyTrash = function () { W.save('fs.trash', []); };

  api.rename = function (oldName, newName) {
    var v = files(), i;
    newName = String(newName).toUpperCase();
    for (i = 0; i < v.length; i++) if (v[i].name === newName) return false;
    for (i = 0; i < v.length; i++) {
      if (v[i].name === String(oldName).toUpperCase()) {
        v[i].name = newName; v[i].mtime = W.dateStr();
        saveFiles(v);
        return true;
      }
    }
    return false;
  };

  api.usage = function () {
    var v = files(), i, total = 0;
    for (i = 0; i < v.length; i++) total += (v[i].text ? v[i].text.length : 0);
    return { count: v.length, bytes: total };
  };

  /* ---------- 按“目录 + 文件名”删除 / 改名（终端用；依然先进回收站） ---------- */
  api.delIn = function (dir, name, drive) {
    dir = normDir(dir); name = String(name).toUpperCase();
    var v = files(), t = W.load('fs.trash', []), i;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === name && normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) {
        if (v[i].at && v[i].at.ro) return false;
        t.push({ name: v[i].name, text: v[i].text, size: v[i].size, mtime: v[i].mtime, deleted: W.dateStr() });
        v.splice(i, 1);
        saveFiles(v);
        W.save('fs.trash', t);
        if (api.trimTrash) api.trimTrash();
        return true;
      }
    }
    return false;
  };

  api.renameIn = function (dir, oldName, newName, drive) {
    dir = normDir(dir);
    oldName = String(oldName).toUpperCase();
    newName = String(newName).toUpperCase().replace(/^.*[\\\/]/, '');
    var v = files(), i, rec = null;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === newName && normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) return false;
    }
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === oldName && normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) { rec = v[i]; break; }
    }
    if (!rec) return false;
    rec.name = newName; rec.mtime = W.dateStr();
    saveFiles(v);
    return true;
  };

  /* 完整路径解析：C:\DOC\A.TXT → {drive,dir,name} */
  api.parsePath = function (p, baseDir) {
    p = String(p == null ? '' : p);
    var drive = 'C', rest = p, i;
    if (/^[A-Za-z]:/.test(p)) { drive = p.charAt(0).toUpperCase(); rest = p.substring(2); }
    rest = rest.replace(/\//g, '\\');
    var abs = rest.charAt(0) === '\\';
    if (abs) rest = rest.substring(1);
    var parts = rest.split('\\'), name = parts.pop();
    var dir;
    if (abs) dir = '';
    else dir = normDir(baseDir || '');
    for (i = 0; i < parts.length; i++) {
      if (!parts[i] || parts[i] === '.') continue;
      if (parts[i] === '..') { dir = normDir(dir + '\\..'); continue; }
      dir = normDir((dir ? dir + '\\' : '') + parts[i]);
    }
    return { drive: drive, dir: dir, name: String(name || '').toUpperCase() };
  };


  return api;
})();

/* ==========================================================================
   fs.js 扩展：目录树 / 复制移动 / 查找 / 容量（web.6 文件管理器用）
   ========================================================================== */
(function (api) {
  function files() {
    var v = W.load('fs.files', null);
    if (!v || !v.length) { v = []; }
    return v;
  }
  function saveFiles(v) { W.save('fs.files', v); }

  api.capacity = function (drive) { return (drive === 'A') ? 1440 * 1024 : 2 * 1024 * 1024; };

  api.space = function (drive) {
    var v = files(), i, bytes = 0, nf = 0, nd = 0, isA;
    for (i = 0; i < v.length; i++) {
      isA = (v[i].drive === 'A');
      if (drive === 'A' && !isA) continue;
      if (drive !== 'A' && isA) continue;
      if (v[i].isdir) { nd++; continue; }
      nf++;
      bytes += (v[i].text ? v[i].text.length : 0);
    }
    return { files: nf, dirs: nd, bytes: bytes, cap: api.capacity(drive) };
  };

  api.childDirs = function (dir, drive) {
    dir = api.normDir(dir || '');
    var v = files(), out = [], i, p, rest;
    for (i = 0; i < v.length; i++) {
      if (!v[i].isdir) continue;
      if ((v[i].drive || 'C') !== (drive || 'C')) continue;
      p = api.normDir(v[i].name);
      if (dir === '') {
        if (p && p.indexOf('\\') < 0) out.push(p);
      } else {
        if (p.indexOf(dir + '\\') === 0) {
          rest = p.substring(dir.length + 1);
          if (rest && rest.indexOf('\\') < 0) out.push(p);
        }
      }
    }
    out.sort();
    return out;
  };

  api.copyTo = function (rec, drive, dir, name, over) {
    dir = api.normDir(dir || '');
    name = String(name || rec.name).toUpperCase();
    var v = files(), i;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === name && api.normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) {
        if (v[i].at && v[i].at.ro) return null;        /* 目标只读，不许覆盖 */
        if (!over) return null;
        v[i].text = rec.text || '';
        v[i].size = (rec.text || '').length;
        v[i].mtime = W.dateStr();
        saveFiles(v);
        return v[i];
      }
    }
    var nr = { name: name, text: rec.text || '', size: (rec.text || '').length, mtime: W.dateStr(), dir: dir, drive: drive || 'C' };
    v.push(nr);
    saveFiles(v);
    return nr;
  };

  api.removeRec = function (drive, dir, name) {
    dir = api.normDir(dir || '');
    name = String(name).toUpperCase();
    var v = files(), i;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === name && api.normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) {
        v.splice(i, 1);
        saveFiles(v);
        return true;
      }
    }
    return false;
  };

  api.moveTo = function (rec, drive, dir, name, over) {
    var nr = api.copyTo(rec, drive, dir, name, over);
    if (!nr) return null;
    api.removeRec(rec.drive || 'C', rec.dir || '', rec.name);
    return nr;
  };

  api.format = function (drive) {
    var v = files(), out = [], i;
    for (i = 0; i < v.length; i++) {
      if ((v[i].drive || 'C') !== drive) out.push(v[i]);
    }
    saveFiles(out);
    return true;
  };

  function wildMatch(name, pat) {
    pat = String(pat || '*.*').toUpperCase();
    if (pat === '*.*' || pat === '*' || pat === '') return true;
    var re = '', i, ch;
    for (i = 0; i < pat.length; i++) {
      ch = pat.charAt(i);
      if (ch === '*') re += '.*';
      else if (ch === '?') re += '.';
      else if ('\\^$.|+()[]{}'.indexOf(ch) >= 0) re += '\\' + ch;
      else re += ch;
    }
    return new RegExp('^' + re + '$').test(String(name).toUpperCase());
  }
  api.wildMatch = wildMatch;

  api.search = function (o) {
    o = o || {};
    var v = files(), out = [], i, r, dir, hit;
    var wantName = String(o.name || '*.*');
    var wantText = String(o.text || '');
    var base = api.normDir(o.dir || '');
    for (i = 0; i < v.length; i++) {
      r = v[i];
      if (r.isdir) continue;
      if (o.drive && (r.drive || 'C') !== o.drive) continue;
      if (!wildMatch(r.name, wantName)) continue;
      if (wantText) {
        hit = String(r.text || '').toLowerCase().indexOf(wantText.toLowerCase()) >= 0;
        if (!hit) continue;
      }
      if (base) {
        dir = api.normDir(r.dir || '');
        if (o.sub === false) { if (dir !== base) continue; }
        else if (dir !== base && dir.indexOf(base + '\\') !== 0) continue;
      }
      out.push({ name: r.name, dir: api.normDir(r.dir || ''), drive: r.drive || 'C', text: r.text, mtime: r.mtime });
    }
    out.sort(function (a, b) { return a.name < b.name ? -1 : a.name > b.name ? 1 : 0; });
    return out;
  };
})(W.fs);

/* ==========================================================================
   fs.js 扩展（web.14）：文件属性位 + 回收站容量上限
   清单第 18 项（只读/隐藏/存档）与第 20 项（容量上限、自动清理）
   ========================================================================== */
(function (api) {
  function files() { return W.load('fs.files', []); }
  function saveFiles(v) { W.save('fs.files', v); }
  function tr() { return W.load('fs.trash', []); }

  /* ---------- 属性位 ---------- */
  api.at = function (rec) {
    if (!rec.at) return { ro: 0, hid: 0, arc: 1 };
    return { ro: rec.at.ro ? 1 : 0, hid: rec.at.hid ? 1 : 0, arc: rec.at.arc ? 1 : 0 };
  };

  api.attrStr = function (rec) {
    var a = api.at(rec);
    return (a.ro ? 'R' : '-') + (a.hid ? 'H' : '-') + (a.arc ? 'A' : '-');
  };

  api.isRO = function (rec) { return !!api.at(rec).ro; };
  api.isHidden = function (rec) { return !!api.at(rec).hid; };

  /* 按“驱动器 + 目录 + 名字”设属性；at 只需给要改的位 */
  api.setAttr = function (drive, dir, name, at) {
    dir = api.normDir(dir || '');
    name = String(name).toUpperCase();
    var v = files(), i, r = null;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (v[i].name === name && api.normDir(v[i].dir || '') === dir && (v[i].drive || 'C') === (drive || 'C')) { r = v[i]; break; }
    }
    if (!r) return false;
    r.at = {
      ro: (at && at.ro != null) ? (at.ro ? 1 : 0) : api.at(r).ro,
      hid: (at && at.hid != null) ? (at.hid ? 1 : 0) : api.at(r).hid,
      arc: (at && at.arc != null) ? (at.arc ? 1 : 0) : api.at(r).arc
    };
    saveFiles(v);
    return true;
  };

  /* 写盘/改名时维护存档位：内容变了就置 A */
  function touchArc(rec) {
    var a = api.at(rec);
    rec.at = { ro: a.ro, hid: a.hid, arc: 1 };
  }
  api.touchArc = touchArc;

  /* 备份完成后清存档位（只清传到备份里的文件） */
  api.clearArchive = function (drive) {
    var v = files(), i, n = 0;
    for (i = 0; i < v.length; i++) {
      if (v[i].isdir) continue;
      if (drive && (v[i].drive || 'C') !== drive) continue;
      if (api.at(v[i]).arc) { v[i].at = { ro: api.at(v[i]).ro, hid: api.at(v[i]).hid, arc: 0 }; n++; }
    }
    saveFiles(v);
    return n;
  };

  /* ---------- 回收站容量 ---------- */
  api.trashCap = function () {
    var v = parseInt(W.get('fs.trashCap', '65536'), 10);
    if (isNaN(v) || v < 4096) v = 65536;
    return v;
  };

  api.trashSpace = function () {
    var t = tr(), i, bytes = 0;
    for (i = 0; i < t.length; i++) bytes += (t[i].text ? t[i].text.length : 0);
    return { count: t.length, bytes: bytes, cap: api.trashCap() };
  };

  /* 超出上限就从最旧的开始丢（数组顺序即入站顺序） */
  api.trimTrash = function (silent) {
    var t = tr(), cap = api.trashCap(), i, bytes = 0, drop = 0;
    for (i = 0; i < t.length; i++) bytes += (t[i].text ? t[i].text.length : 0);
    while (bytes > cap && t.length) {
      bytes -= (t[0].text ? t[0].text.length : 0);
      t.shift();
      drop++;
    }
    if (drop) {
      W.save('fs.trash', t);
      if (!silent && W.toast) W.toast('回收站超出 ' + Math.round(cap / 1024) + ' KB，已自动清理 ' + drop + ' 个最旧项目');
    }
    return drop;
  };

  api.setTrashCap = function (bytes) {
    bytes = Math.max(4096, parseInt(bytes, 10) || 65536);
    W.set('fs.trashCap', String(bytes));
    api.trimTrash();
    return bytes;
  };
})(W.fs);
