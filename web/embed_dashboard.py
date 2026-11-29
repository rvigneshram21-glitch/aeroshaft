"""Regenerate include/dashboard_html.h from web/aeroshaft_dashboard.html + web/chat_engine.js.

Run after editing the dashboard:  python web/embed_dashboard.py
"""
from pathlib import Path

here = Path(__file__).resolve().parent
html = (here / "aeroshaft_dashboard.html").read_text(encoding="utf-8")
# Inline the assistant engine so the ESP32 serves a single self-contained page
tag = '<script src="chat_engine.js"></script>'
if tag not in html:
    raise SystemExit("chat_engine.js include tag not found")
engine = (here / "chat_engine.js").read_text(encoding="utf-8")
html = html.replace(tag, "<script>\n" + engine + "\n</script>")
delim = "AEROWEB"
if f"){delim}" in html:
    raise SystemExit(f"Dashboard contains ){delim} - pick another raw-string delimiter")

header = (
    "// Auto-generated from web/aeroshaft_dashboard.html by web/embed_dashboard.py - do not edit.\n"
    "#pragma once\n"
    "#include <pgmspace.h>\n"
    f'const char INDEX_HTML[] PROGMEM = R"{delim}(\n{html}){delim}";\n'
)
out = here.parent / "include" / "dashboard_html.h"
out.write_text(header, encoding="utf-8", newline="\n")
print(f"{out} written ({len(html.encode('utf-8'))} bytes of HTML)")
