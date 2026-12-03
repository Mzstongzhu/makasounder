#!/usr/bin/env python3
"""
从 README.md 生成 index.htm（官网）

用法：
    python tools/gen_site.py

改 README.md 后跑一次，官网就同步了，避免两份内容不一致。
"""

import io
import os
import re
import sys
import html

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "README.md")
OUT = os.path.join(ROOT, "index.htm")


def slug(t):
    s = re.sub(r"[^\w\u4e00-\u9fff]+", "-", t.strip().lower())
    return s.strip("-") or "sec"


def inline(s):
    """行内 Markdown → HTML"""
    s = html.escape(s, quote=False)
    s = re.sub(r"`([^`]+)`",
               lambda m: '<code class="language-plaintext highlighter-rouge">%s</code>'
                         % m.group(1), s)
    s = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", s)
    s = re.sub(r"\*([^*]+)\*", r"<em>\1</em>", s)
    s = re.sub(r"~~([^~]+)~~",
               r'<span style="text-decoration: line-through">\1</span>', s)
    s = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", r'<a href="\2">\1</a>', s)
    return s


def parse(text):
    lines = text.split("\n")
    blocks, toc = [], []
    i = 0
    while i < len(lines):
        ln = lines[i]
        st = ln.strip()
        if not st:
            i += 1
            continue

        # 代码块
        if st.startswith("```"):
            lang = st[3:].strip()
            i += 1
            buf = []
            while i < len(lines) and not lines[i].strip().startswith("```"):
                buf.append(lines[i])
                i += 1
            i += 1
            blocks.append(("code", (lang, "\n".join(buf))))
            continue

        # 标题
        m = re.match(r"^(#{1,4})\s+(.*)$", st)
        if m:
            level, title = len(m.group(1)), m.group(2).strip()
            sid = slug(title)
            if level <= 3:
                toc.append((level, sid, title))
            blocks.append(("h%d" % level, (sid, title)))
            i += 1
            continue

        # 引用块
        if st.startswith(">"):
            buf = []
            while i < len(lines) and lines[i].strip().startswith(">"):
                buf.append(lines[i].strip().lstrip(">").strip())
                i += 1
            blocks.append(("quote", buf))
            continue

        # 表格
        if st.startswith("|") and i + 1 < len(lines) and \
                re.match(r"^\|[\s:|-]+\|$", lines[i + 1].strip()):
            header = [c.strip() for c in st.strip("|").split("|")]
            i += 2
            rows = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                rows.append([c.strip() for c in lines[i].strip().strip("|").split("|")])
                i += 1
            blocks.append(("table", (header, rows)))
            continue

        # 列表
        if re.match(r"^(\s*)([-*]|\d+\.)\s+", ln):
            items = []
            while i < len(lines):
                cur = lines[i]
                if not cur.strip():
                    if i + 1 < len(lines) and \
                            re.match(r"^(\s*)([-*]|\d+\.)\s+", lines[i + 1]):
                        i += 1
                        continue
                    break
                mm = re.match(r"^(\s*)([-*]|\d+\.)\s+(.*)$", cur)
                if not mm:
                    if items and cur.startswith("  "):
                        items[-1] = (items[-1][0], items[-1][1],
                                     items[-1][2] + " " + cur.strip())
                        i += 1
                        continue
                    break
                items.append((len(mm.group(1)), mm.group(2).endswith("."),
                              mm.group(3).strip()))
                i += 1
            blocks.append(("list", items))
            continue

        # 段落
        buf = []
        while i < len(lines) and lines[i].strip() and not re.match(
                r"^(#{1,4}\s|```|>|\||\s*([-*]|\d+\.)\s)", lines[i]):
            buf.append(lines[i].strip())
            i += 1
        blocks.append(("p", " ".join(buf)))
    return blocks, toc


def render_body(blocks):
    out = []
    for kind, payload in blocks:
        if kind in ("h1", "h2", "h3", "h4"):
            sid, title = payload
            out.append('        <%s id="%s">%s</%s>\n' % (kind, sid, inline(title), kind))
        elif kind == "p":
            out.append("        <p>%s</p>\n" % inline(payload))
        elif kind == "quote":
            inner = "\n".join("          <p>%s</p>" % inline(x) for x in payload if x)
            out.append("        <blockquote>\n%s\n        </blockquote>\n" % inner)
        elif kind == "code":
            lang, code = payload
            out.append('        <pre><code class="language-%s">%s</code></pre>\n'
                       % (lang or "plaintext", html.escape(code)))
        elif kind == "table":
            header, rows = payload
            o = ["        <table>", "          <thead>", "            <tr>"]
            for h in header:
                o.append("              <th>%s</th>" % inline(h))
            o += ["            </tr>", "          </thead>", "          <tbody>"]
            for r in rows:
                o.append("            <tr>")
                for c in r:
                    o.append("              <td>%s</td>" % inline(c))
                o.append("            </tr>")
            o += ["          </tbody>", "        </table>"]
            out.append("\n".join(o) + "\n")
        elif kind == "list":
            o, stack = [], []
            for indent, ordered, txt in payload:
                level = indent // 2
                tag = "ol" if ordered else "ul"
                while len(stack) > level:
                    o.append("  " * (len(stack) + 3) + "</%s>" % stack.pop())
                while len(stack) < level:
                    o.append("  " * (len(stack) + 3) + "<%s>" % tag)
                    stack.append(tag)
                pad = "  " * (len(stack) + 3)
                o.append("%s<li>%s</li>" % (pad, inline(txt)))
            while stack:
                o.append("  " * (len(stack) + 3) + "</%s>" % stack.pop())
            out.append("\n".join(o) + "\n")
    return "\n".join(out)


def render_toc(toc):
    sections = []
    for level, sid, title in toc:
        if level == 1:
            continue
        if level == 2:
            sections.append((sid, title, []))
        elif level == 3 and sections:
            sections[-1][2].append((sid, title))

    lines = []
    for sid, title, kids in sections:
        t = html.escape(title)
        if kids:
            lines.append('            <li><a href="#%s">%s</a>' % (sid, t))
            lines.append("              <ul>")
            for ksid, ktitle in kids:
                lines.append('                <li><a href="#%s">%s</a></li>'
                             % (ksid, html.escape(ktitle)))
            lines.append("              </ul>")
            lines.append("            </li>")
        else:
            lines.append('            <li><a href="#%s">%s</a></li>' % (sid, t))
    return "\n".join(lines)


TEMPLATE = """<!DOCTYPE html>
<html lang="zh-CN">
  <head>
    <meta charset="UTF-8">
    <meta http-equiv="X-UA-Compatible" content="IE=edge">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>MAKASOUNDER | makasounder</title>
    <meta name="description" content="轻量音乐播放器（离线版 + 在线版 + Minecraft 模组版）">
    <meta property="og:title" content="MAKASOUNDER" />
    <meta property="og:locale" content="zh_CN" />
    <meta property="og:description" content="轻量音乐播放器（离线版 + 在线版 + Minecraft 模组版）" />
    <link rel="canonical" href="https://sounder.makazs.xyz/" />
    <meta property="og:url" content="https://sounder.makazs.xyz/" />
    <meta property="og:site_name" content="makasounder" />
    <meta property="og:type" content="website" />
    <meta name="twitter:card" content="summary" />
    <meta property="twitter:title" content="MAKASOUNDER" />
    <style>
      *, *::before, *::after { box-sizing: border-box; }
      html { scroll-behavior: smooth; }
      body {
        margin: 0;
        font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial,
                     "PingFang SC", "Microsoft YaHei", sans-serif;
        color: #1f2328;
        line-height: 1.7;
        background: #fff;
      }
      .page-wrap {
        display: flex;
        align-items: flex-start;
        gap: 40px;
        width: 100%;
        max-width: 1216px;
        margin: 0 auto;
        padding: 32px 16px 48px;
      }
      .toc {
        flex: 0 0 232px;
        width: 232px;
        position: sticky;
        top: 24px;
        max-height: calc(100vh - 48px);
        overflow-y: auto;
        overscroll-behavior: contain;
        scrollbar-gutter: stable;
        padding: 10px 12px 10px 0;
        border-right: 1px solid #eaecef;
        font-size: 13px;
        line-height: 1.6;
      }
      .toc-title {
        margin: 0 0 8px;
        padding-left: 8px;
        font-size: 12px;
        font-weight: 600;
        letter-spacing: .08em;
        text-transform: uppercase;
        color: #8b949e;
      }
      .toc ul { margin: 0; padding: 0; list-style: none; }
      .toc li { margin: 0; }
      .toc a {
        display: block;
        padding: 3px 8px;
        color: #57606a;
        text-decoration: none;
        border-radius: 4px;
        line-height: 1.5;
        word-break: break-word;
        transition: color .12s ease, background-color .12s ease;
      }
      .toc a:hover { color: #0969da; background-color: #f6f8fa; }
      .toc a.is-active { color: #0969da; background-color: #eef4ff; font-weight: 600; }
      .toc ul ul a { padding-left: 20px; font-size: 12.5px; color: #6e7781; }

      .content { flex: 1 1 auto; min-width: 0; max-width: 100%; }
      .content h1, .content h2, .content h3, .content h4 {
        margin-top: 28px;
        margin-bottom: 16px;
        font-weight: 600;
        line-height: 1.3;
      }
      .content h1 { font-size: 2em; border-bottom: 1px solid #eaecef; padding-bottom: .3em; }
      .content h2 { font-size: 1.5em; border-bottom: 1px solid #eaecef; padding-bottom: .3em; }
      .content h3 { font-size: 1.25em; }
      .content h4 { font-size: 1em; }
      .content p { margin: 0 0 16px; }
      .content a { color: #0969da; text-decoration: none; }
      .content a:hover { text-decoration: underline; }
      .content blockquote {
        margin: 0 0 16px;
        padding: 0 1em;
        color: #59636e;
        border-left: .25em solid #d1d9e0;
      }
      .content blockquote p { margin: 8px 0; }
      .content ul, .content ol { margin: 0 0 16px; padding-left: 2em; }
      .content li { margin: 4px 0; }
      .content li > ul, .content li > ol { margin: 4px 0; }
      .content code {
        padding: .2em .4em;
        margin: 0;
        font-size: 85%;
        background-color: rgba(129,139,152,.12);
        border-radius: 6px;
        font-family: ui-monospace, SFMono-Regular, "SF Mono", Menlo, Consolas, monospace;
      }
      .content pre {
        margin: 0 0 16px;
        padding: 16px;
        overflow: auto;
        font-size: 85%;
        line-height: 1.45;
        background-color: #f6f8fa;
        border-radius: 6px;
      }
      .content pre code { padding: 0; background: transparent; font-size: 100%; white-space: pre; }
      .content table {
        display: block;
        width: 100%;
        width: max-content;
        max-width: 100%;
        overflow: auto;
        margin: 0 0 16px;
        border-spacing: 0;
        border-collapse: collapse;
      }
      .content table th, .content table td { padding: 6px 13px; border: 1px solid #d1d9e0; }
      .content table th { font-weight: 600; background: #f6f8fa; }
      .content table tr:nth-child(2n) { background-color: #f6f8fa; }

      @media (max-width: 900px) {
        .page-wrap { flex-direction: column; gap: 16px; }
        .toc {
          position: static;
          flex: 0 0 auto;
          width: 100%;
          max-height: none;
          border-right: 0;
          border-bottom: 1px solid #eaecef;
          padding: 0 0 12px;
        }
      }
    </style>
  </head>
  <body>
    <div class="page-wrap">
      <aside class="toc">
        <nav>
          <p class="toc-title">目录</p>
          <ul>
__TOC__
          </ul>
        </nav>
      </aside>
      <main class="content markdown-body">
__BODY__
      </main>
    </div>
  </body>
</html>
"""


def main():
    text = io.open(SRC, encoding="utf-8").read()
    blocks, toc = parse(text)
    page = TEMPLATE.replace("__TOC__", render_toc(toc)) \
                   .replace("__BODY__", render_body(blocks))
    io.open(OUT, "w", encoding="utf-8").write(page)
    print("written %s (%d chars)" % (OUT, len(page)))


if __name__ == "__main__":
    main()
