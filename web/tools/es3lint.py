# -*- coding: utf-8 -*-
"""ES3 语法体检：把 build 出来的 index.html 里所有 <script> 抠出来，去掉字符串与注释后
检查有没有 IE6/7/8 解析不了的新语法（箭头函数、let/const、模板串、class、展开、可选链等）。"""
import io, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "index.html")
html = io.open(src, encoding="utf-8").read()

scripts = re.findall(r"<script[^>]*>(.*?)</script>", html, re.S)

def strip_code(s):
    """去掉 // 注释、/* */ 注释、字符串、正则字面量，保留换行以便报行号"""
    out = []
    i, n = 0, len(s)
    prev = ""          # 上一个有意义的字符（用来判断 / 是除号还是正则开头）
    while i < n:
        c = s[i]
        nx = s[i + 1] if i + 1 < n else ""
        if c == "/" and nx == "/":
            while i < n and s[i] != "\n":
                i += 1
        elif c == "/" and nx == "*":
            i += 2
            while i < n - 1 and not (s[i] == "*" and s[i + 1] == "/"):
                if s[i] == "\n":
                    out.append("\n")
                i += 1
            i += 2
        elif c in ("'", '"'):
            q = c
            i += 1
            while i < n:
                if s[i] == "\\":
                    i += 2
                    continue
                if s[i] == q:
                    i += 1
                    break
                i += 1
            out.append('""')
            prev = '"'
        elif c == "/" and (prev == "" or prev in "(,=:[!&|?{};+-*%<>~^" or prev == "n"):
            # 正则字面量：扫到未转义、且不在字符组里的 /
            i += 1
            in_class = False
            while i < n:
                ch = s[i]
                if ch == "\\":
                    i += 2
                    continue
                if ch == "[":
                    in_class = True
                elif ch == "]":
                    in_class = False
                elif ch == "/" and not in_class:
                    i += 1
                    break
                elif ch == "\n":
                    break
                i += 1
            out.append("/re/")
            prev = "/"
        else:
            out.append(c)
            if not c.isspace():
                prev = c
            i += 1
    return "".join(out)

BAD = [
    (r"=>", "箭头函数"),
    (r"(?<![\w$.])const\s", "const 声明"),
    (r"(?<![\w$.])let\s", "let 声明"),
    (r"`", "模板字符串"),
    (r"(?<![\w$.])class\s+[A-Za-z_$]", "class 声明"),
    (r"\.\.\.", "展开/剩余参数"),
    (r"\?\.", "可选链"),
    (r"\?\?", "空值合并"),
    (r"(?<![\w$.])async\s", "async 函数"),
    (r"(?<![\w$.])await\s", "await"),
    (r"function\s*\*", "生成器"),
    (r"\bfor\s*\([^)]*\bof\b", "for-of"),
    (r"Object\.assign\s*\(", "Object.assign"),
    (r"Array\.from\s*\(", "Array.from"),
    (r"\.includes\s*\(", "includes"),
    (r"\.startsWith\s*\(", "startsWith"),
    (r"\.padStart\s*\(", "padStart"),
    (r"Promise", "Promise"),
]

total = 0
for idx, body in enumerate(scripts):
    code = strip_code(body)
    for pat, name in BAD:
        for m in re.finditer(pat, code):
            line = code.count("\n", 0, m.start()) + 1
            frag = code[max(0, m.start() - 40):m.start() + 40].replace("\n", " ")
            print("BAD  script#%d 行~%d  [%s]  …%s…" % (idx, line, name, frag.strip()))
            total += 1

print("SCRIPTS %d  FINDINGS %d" % (len(scripts), total))
print("RESULT " + ("PASS" if total == 0 else "FAIL"))
sys.exit(0 if total == 0 else 1)
