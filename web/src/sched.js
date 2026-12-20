/* ==========================================================================
   Win31Web · sched.js  统一空闲任务队列与输入节流（清单第 70 / 71 项）

   为什么自己写：原来各程序各自 setInterval，窗口关掉忘了 clear 就一直跑，
   帧与帧之间也互相抢时间。这里给一个统一的调度器：
     · 所有周期任务登记在 W.idle 里，按 key 去重，关窗口时 un(key) 即可；
     · 每帧只跑“到期”的任务，并有 10ms 预算，超预算就下一帧继续；
     · 没有任务到期时用 setTimeout 睡到下一个到期点，不白烧 CPU。
   输入节流 W.throttle 把高频 move / 重绘合成每 ms 一次，W.debounce 用于
   输入停顿后再落盘。ES3 语法（IE6 也能跑）。
   ========================================================================== */
W.idle = (function () {

  var tasks = [];
  var timer = null;
  var stats = { ticks: 0, runs: 0, maxMs: 0, skipped: 0 };

  function now() { return new Date().getTime(); }

  function schedule(fn, ms) {
    if (typeof requestAnimationFrame === 'function') return requestAnimationFrame(fn);
    return setTimeout(fn, ms || 16);
  }

  function indexOfKey(key) {
    var i;
    for (i = 0; i < tasks.length; i++) if (tasks[i].key === key) return i;
    return -1;
  }

  function nextDue() {
    var i, t, d, min = -1;
    for (i = 0; i < tasks.length; i++) {
      t = tasks[i];
      if (t.dead) continue;
      d = t.last + t.ms - now();
      if (min < 0 || d < min) min = d;
    }
    return min;
  }

  function pump() {
    var t0 = now(), budget = 10, i, t, s, cost, ran = 0;
    stats.ticks++;
    for (i = 0; i < tasks.length; i++) {
      t = tasks[i];
      if (t.dead) continue;
      if (t0 - t.last < t.ms) continue;
      s = now();
      t.last = t0;
      try {
        t.fn();
      } catch (e) {
        /* 单个任务出错不该拖死整个调度器 */
        t.err = String(e && e.message ? e.message : e);
        t.dead = (t.ms <= 0);          /* 一次性任务出错即丢弃，周期任务保留待修复 */
      }
      cost = now() - s;
      if (W.cpu) W.cpu.addBusy(cost);
      if (cost > stats.maxMs) stats.maxMs = cost;
      stats.runs++;
      ran++;
      budget -= cost;
      if (budget <= 0) break;
    }
    return ran;
  }

  function loop() {
    timer = null;
    pump();
    if (!tasks.length) return;
    var d = nextDue();
    if (d <= 4) timer = schedule(loop, 16);
    else timer = setTimeout(loop, Math.min(d, 500));
  }

  function wake() {
    if (timer != null) return;
    if (!tasks.length) return;
    timer = schedule(loop, 16);
  }

  function un(key) {
    var i = indexOfKey(key);
    if (i >= 0) { tasks.splice(i, 1); return true; }
    return false;
  }

  return {
    /* 周期任务：key 相同则覆盖（换实现不会叠加两份） */
    every: function (key, ms, fn) {
      ms = Math.max(16, parseInt(ms, 10) || 16);
      un(key);
      tasks.push({ key: key, ms: ms, fn: fn, last: now() - ms });
      wake();
      return key;
    },
    /* 一次性任务：延时 ms 后跑一次 */
    after: function (ms, fn, key) {
      key = key || ('once.' + now() + '.' + Math.random());
      un(key);
      tasks.push({ key: key, ms: Math.max(0, parseInt(ms, 10) || 0), fn: fn, last: now() });
      wake();
      return key;
    },
    un: un,
    has: function (key) { return indexOfKey(key) >= 0; },
    keys: function () {
      var out = [], i;
      for (i = 0; i < tasks.length; i++) out.push(tasks[i].key);
      return out;
    },
    /* 统计：给系统监视器 / 自测用 */
    stats: function () {
      var s = { tasks: tasks.length, ticks: stats.ticks, runs: stats.runs, maxMs: stats.maxMs, keys: '' };
      s.keys = this.keys().join(',');
      return s;
    },
    /* 立刻跑一遍到期的任务（测试与“立刻刷新”用） */
    flush: function () { return pump(); },
    stop: function () {
      if (timer != null) {
        if (typeof cancelAnimationFrame === 'function') { try { cancelAnimationFrame(timer); } catch (e) { } }
        clearTimeout(timer);
        timer = null;
      }
    }
  };
})();

/* ---------- 输入节流 / 防抖（清单第 71 项） ----------
   W.throttle(fn, ms)      ：高频调用合并成每 ms 最多一次（首调立即执行）
   W.throttle.key(k,fn,ms) ：同一个 key 全站共享一个节流器（多处触发也不叠加）
   W.debounce(fn, ms)      ：停止调用 ms 后才执行（落盘/搜索用）
*/
W.throttle = function (fn, ms) {
  ms = Math.max(0, parseInt(ms, 10) || 16);
  var last = 0, timer = null, args = null;
  function run() {
    timer = null;
    last = new Date().getTime();
    fn.apply(null, args || []);
  }
  return function () {
    args = arguments;
    var gap = new Date().getTime() - last;
    if (gap >= ms) { last = new Date().getTime(); fn.apply(null, args); }
    else if (!timer) timer = setTimeout(run, ms - gap);
  };
};
W.throttle.registry = {};
W.throttle.key = function (key, fn, ms) {
  if (!W.throttle.registry[key]) W.throttle.registry[key] = W.throttle(fn, ms);
  return W.throttle.registry[key];
};

W.debounce = function (fn, ms) {
  ms = Math.max(0, parseInt(ms, 10) || 200);
  var timer = null, args = null;
  return function () {
    args = arguments;
    if (timer) clearTimeout(timer);
    timer = setTimeout(function () { timer = null; fn.apply(null, args || []); }, ms);
  };
};

/* ---------- 主线程占用估算（清单第 5 项） ----------
   没有真正的 CPU 计数器可用，这里用两个可测的量折算：
     · busy：所有空闲队列任务实际执行掉的毫秒数；
     · lost：采样间隔里“掉帧”多出来的时间（本应 ~250ms 一次心跳，多出来的算忙）。
   load = (busy + lost) / span，0~100。任务列表每行按“该窗口活动占比”分摊。
*/
W.cpu = {
  busy: 0,
  span: 0,
  frames: 0,
  lost: 0,
  _last: 0,
  addBusy: function (ms) { this.busy += (ms > 0 ? ms : 0); },
  tick: function () {
    var t = new Date().getTime();
    if (this._last) {
      var dt = t - this._last;
      if (dt > 0) {
        this.span += dt;
        this.frames++;
        if (dt > 400) this.lost += (dt - 250);
      }
    }
    this._last = t;
    return this.load();
  },
  load: function () {
    var s = this.span || 1;
    var v = Math.round((this.busy + this.lost) * 100 / s);
    return v < 0 ? 0 : (v > 100 ? 100 : v);
  },
  reset: function () { this.busy = 0; this.span = 0; this.frames = 0; this.lost = 0; this._last = 0; },
  stats: function () {
    return {
      load: this.load(), busy: Math.round(this.busy), lost: Math.round(this.lost),
      span: Math.round(this.span), frames: this.frames
    };
  }
};
/* 250ms 心跳：W.idle 自己跑一个任务来量间隔，不另起定时器 */
W.idle.every('cpu.tick', 250, function () { W.cpu.tick(); });
