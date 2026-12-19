/* 只在 --test 构建里追加：自动化冒烟测试，结果写进 #__probe 供 --dump-dom 抓取 */
(function () {
  function probe() {
    var d = document.getElementById('__probe');
    if (!d) {
      d = document.createElement('pre');
      d.id = '__probe';
      d.style.cssText = 'position:absolute;left:0;top:0;z-index:99999;background:#fff;font:11px monospace;max-width:100%';
      document.body.appendChild(d);
    }
    return d;
  }
  var log = [];
  function L(s) { log.push(s); probe().textContent = 'SELFTEST-BEGIN\n' + log.join('\n') + '\nSELFTEST-END'; }

  function run() {
    var i, j, ok = 0, bad = 0;

    /* 1) 组文件 */
    try {
      W.pm.ensure();
      var g = W.pm.groups(), items = 0;
      var names = [];
      for (i = 0; i < g.length; i++) { items += g[i].items.length; names.push(g[i].name + ':' + g[i].items.length); }
      L('GROUPS ' + g.length + ' ITEMS ' + items + ' [' + names.join(' ') + ']');
    } catch (e) { L('FAIL groups ' + e.message); bad++; }

    /* 2) 命令解释器 */
    try {
      var out = [];
      var ctx = { dir: '', drive: 'C', kind: 'cmd', print: function (s) { out.push(s); }, clear: function () { }, exit: function () { } };
      var cmds = ['ver', 'dir', 'cd windows', 'dir', 'cd ..', 'md testdir', 'cd testdir', 'echo hello', 'cd ..', 'tree', 'mem', 'chkdsk'];
      for (i = 0; i < cmds.length; i++) {
        var r0 = W.shell.run(cmds[i], ctx);
        if (r0) out.push(String(r0));
      }
      var text = out.join('\n');
      L('SHELL blocks=' + out.length + ' hasVer=' + (text.indexOf('Windows') >= 0) + ' hasDir=' + (text.indexOf('WINDOWS') >= 0 || text.indexOf('windows') >= 0));
      if (out.length < 5) { bad++; L('FAIL shell too few outputs'); }
    } catch (e) { L('FAIL shell ' + e.message); bad++; }

    /* 3) Python */
    try {
      var pyout = [];
      var r = W.py.run('s = 0\nfor i in range(1, 11):\n    s = s + i\nprint("sum", s)\ndef f(x):\n    return x * 2\nprint(f(21))\nprint(len([1,2,3]))', { print: function (s) { pyout.push(s); }, input: function () { return ''; } });
      L('PY ok=' + r.ok + ' err=' + (r.err || '') + ' out=' + pyout.join('|'));
      if (!r.ok || pyout.join('|').indexOf('sum 55') < 0) { bad++; L('FAIL py'); }
    } catch (e) { L('FAIL py ' + e.message); bad++; }

    /* 4) C++ */
    try {
      var src = '#include <iostream>\nusing namespace std;\nint add(int a, int b){ return a + b; }\nint main(){\n  int i, s = 0;\n  for (i = 1; i <= 10; i++) { s = s + i; }\n  cout << "sum=" << s << " add=" << add(2,3) << endl;\n  return 0;\n}';
      var c = W.cpp.compileRun(src, { input: function () { return ''; } });
      L('CPP ok=' + c.ok + ' out=' + String(c.out || '').replace(/\n/g, ' ') + ' err=' + (c.err || ''));
      if (!c.ok || String(c.out).indexOf('sum=55') < 0) { bad++; L('FAIL cpp'); }
    } catch (e) { L('FAIL cpp ' + e.message); bad++; }

    /* 4b) 编辑器自带的 C++ 示例必须能直接运行 */
    try {
      var d = W.cpp.compileRun(W.CPP_DEMO, { input: function () { return ''; } });
      L('CPPDEMO ok=' + d.ok + ' out=' + String(d.out || '').replace(/\n/g, ' ') + ' err=' + (d.err || ''));
      if (!d.ok || String(d.out).indexOf('1+2+...+10 = 55') < 0) { bad++; L('FAIL cppdemo'); }
    } catch (e2) { L('FAIL cppdemo ' + e2.message); bad++; }

    /* 5) 每个程序都能打开并关闭 */
    var keys = [], k;
    for (k in W.apps) if (W.apps.hasOwnProperty(k)) keys.push(k);
    keys.sort();
    var fails = [];
    for (i = 0; i < keys.length; i++) {
      var w = null;
      try {
        w = W.apps[keys[i]]({ silent: true });
        if (w && w.close) w.close();
        ok++;
      } catch (e) {
        bad++;
        fails.push(keys[i] + ':' + (e && e.message ? e.message : String(e)));
        try { if (w && w.close) w.close(); } catch (e2) { }
      }
    }
    L('APPS total=' + keys.length + ' ok=' + ok + ' fail=' + bad);
    if (fails.length) L('FAILS ' + fails.join(' ;; '));
    L('RESULT ' + (bad === 0 ? 'PASS' : 'FAIL(' + bad + ')'));
    document.title = 'SELFTEST ' + (bad === 0 ? 'PASS' : 'FAIL ' + bad);
  }

  window.addEventListener('load', function () {
    setTimeout(function () {
      if (String(location.hash).replace('#', '') !== 'selftest') return;
      try { run(); } catch (e) { L('FATAL ' + (e && e.message ? e.message : String(e))); document.title = 'SELFTEST FATAL'; }
    }, 500);
  });
})();