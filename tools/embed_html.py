import pathlib

root = pathlib.Path(__file__).resolve().parent.parent
html = (root / "web" / "index.html").read_text(encoding="utf-8")
assert ')KOLIMATOR_HTML"' not in html

header = (
    "#pragma once\n"
    "#include <Arduino.h>\n\n"
    'const char INDEX_HTML[] PROGMEM = R"KOLIMATOR_HTML(\n'
    + html
    + '\n)KOLIMATOR_HTML";\n'
)

(root / "include").mkdir(exist_ok=True)
(root / "include" / "web_dashboard.h").write_text(header, encoding="utf-8")

main_cpp = (root / "src" / "main.cpp").read_text(encoding="utf-8")
standalone_ino = main_cpp.replace(
    '#include "web_dashboard.h"',
    "// Website HTML tertanam langsung di PROGMEM ESP32:\n"
    'const char INDEX_HTML[] PROGMEM = R"KOLIMATOR_HTML(\n'
    + html
    + '\n)KOLIMATOR_HTML";',
)

# 1. File .ino mandiri lengkap dengan HTML di dalamnya untuk Hardware ESP32 Asli (Arduino IDE)
(root / "arduino_ide_esp32").mkdir(exist_ok=True)
(root / "arduino_ide_esp32" / "arduino_ide_esp32.ino").write_text(
    standalone_ino, encoding="utf-8"
)

# 2. File sketch.ino yang RINGKAS & RAPI khusus untuk copy-paste cepat ke Wokwi Web (wokwi.com)
wokwi_compact = main_cpp.replace('#include "web_dashboard.h"\n', "").replace(
    'webServer.send_P(200, "text/html; charset=utf-8", INDEX_HTML);',
    'webServer.send(200, "application/json", buatJsonState());',
)
(root / "sketch.ino").write_text(wokwi_compact, encoding="utf-8")

print("SUCCESS: Updated web_dashboard.h, arduino_ide_esp32.ino (embedded HTML), and compact sketch.ino (for Wokwi Web)")
