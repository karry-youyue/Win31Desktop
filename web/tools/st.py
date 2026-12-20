# -*- coding: utf-8 -*-
import os, random, subprocess, sys, tempfile, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cdp

CHROME = r"C:\Program Files\Google\Chrome\Application\chrome.exe"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROFILE = os.path.join(tempfile.gettempdir(), "cr_st_%d" % int(time.time()))
cdp.PORT = 9300 + random.randint(100, 600)
url = "file:///" + os.path.join(ROOT, "_test.html").replace("\\", "/") + "#selftest"
p = subprocess.Popen([CHROME, "--headless=new", "--disable-gpu", "--remote-debugging-port=%d" % cdp.PORT,
                      "--user-data-dir=" + PROFILE, "--window-size=1280,900", url],
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
c, t = cdp.connect()
c.call("Page.enable")
txt = ""
for _ in range(60):
    try:
        txt = c.js("(function(){var d=document.getElementById('__probe');return d?d.textContent:''})()") or ""
    except Exception:
        txt = ""
    if "SELFTEST-END" in txt:
        break
    time.sleep(0.5)
print(txt)
c.close()
p.terminate()
sys.exit(0 if "RESULT PASS" in txt else 1)
