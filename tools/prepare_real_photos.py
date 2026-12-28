"""
Menyiapkan foto asli (100% real camera photographs dari Wikimedia Commons, BUKAN AI)
untuk Website (web/images/) dan Laporan Skripsi Word/PDF (draft_ai/assets/real_clean/).
"""
import pathlib
from PIL import Image, ImageOps

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "draft_ai" / "assets" / "real"
OUT_REP = ROOT / "draft_ai" / "assets" / "real_clean"
OUT_WEB = ROOT / "web" / "images"
OUT_REP.mkdir(parents=True, exist_ok=True)
OUT_WEB.mkdir(parents=True, exist_ok=True)


def save_both(im: Image.Image, name: str):
    im.save(OUT_REP / name, "JPEG", quality=90, optimize=True)
    im.save(OUT_WEB / name, "JPEG", quality=88, optimize=True)
    print("PREPARED:", name, im.size)


# 1. ESP32 DevKit Asli: crop hanya papan PCB ESP32 (buang breadboard kosong di bawah) & putar 180 derajat agar teks pin terbaca tegak
esp = Image.open(SRC / "esp32_devkit.jpg").convert("RGB")
w, h = esp.size  # 960 x 1280
esp_crop = esp.crop((int(w * 0.14), int(h * 0.055), int(w * 0.79), int(h * 0.345)))
esp_upright = esp_crop.rotate(180, expand=True)
save_both(esp_upright, "real_esp32.jpg")

# 2. Motor Servo SG90 Asli
servo = Image.open(SRC / "servo_sg90.jpg").convert("RGB")
sw, sh = servo.size
servo_crop = servo.crop((int(sw * 0.16), int(sh * 0.06), int(sw * 0.86), int(sh * 0.90)))
save_both(servo_crop, "real_servo.jpg")

# 3. Lampu LED Putih & Lampu LED Senter Asli (Gabungan 2 Foto Kamera Asli Berdampingan)
led_w = Image.open(SRC / "led_putih.jpg").convert("RGB")
led_f = Image.open(SRC / "led_senter.jpg").convert("RGB")
target_h = 460
lw_resized = ImageOps.fit(led_w, (380, target_h), Image.Resampling.LANCZOS)
lf_resized = ImageOps.fit(led_f, (520, target_h), Image.Resampling.LANCZOS)
combined_led = Image.new("RGB", (380 + 16 + 520, target_h), "#FFFFFF")
combined_led.paste(lw_resized, (0, 0))
combined_led.paste(lf_resized, (380 + 16, 0))
save_both(combined_led, "real_led_putih_senter.jpg")

# 4. Kardus Bergelombang Asli (Daun Penutup / Shutter Kolimator)
kardus = Image.open(SRC / "kardus.jpg").convert("RGB")
save_both(kardus, "real_kardus.jpg")

# 5. Box / Kotak Rangka Utama Kolimator Asli
box = Image.open(SRC / "box_kardus.jpg").convert("RGB")
save_both(box, "real_box.jpg")

# 6. Potensiometer Putar Analog Asli
pot = Image.open(SRC / "potensiometer.jpg").convert("RGB")
save_both(pot, "real_potensiometer.jpg")

# 7. Modul Step-Down Buck Converter LM2596 Asli (crop modul LM2596 bagian atas)
sd = Image.open(SRC / "stepdown_lm2596.jpg").convert("RGB")
sdw, sdh = sd.size
sd_crop = sd.crop((int(sdw * 0.19), int(sdh * 0.03), int(sdw * 0.81), int(sdh * 0.52)))
save_both(sd_crop, "real_stepdown.jpg")
