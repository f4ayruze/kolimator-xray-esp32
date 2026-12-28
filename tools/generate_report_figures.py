"""
Generator Ilustrasi Teknis Resolusi Tinggi (2x Supersampled LANCZOS)
untuk Laporan Skripsi/Makalah Prototipe Kolimator X-Ray Berbasis ESP32.
Seluruh gambar berlatar putih bersih akademik agar tajam saat dicetak di kertas A4.
"""
import math
import pathlib
from PIL import Image, ImageDraw, ImageFont

OUT_DIR = pathlib.Path(__file__).resolve().parent.parent / "draft_ai" / "assets"
OUT_DIR.mkdir(parents=True, exist_ok=True)

SCALE = 2  # 2x supersampling untuk garis anti-alias setajam vektor


def get_font(bold=False, mono=False, size=18):
    sz = int(size * SCALE)
    candidates = []
    if mono:
        candidates = [r"C:\Windows\Fonts\consolab.ttf" if bold else r"C:\Windows\Fonts\consola.ttf"]
    elif bold:
        candidates = [r"C:\Windows\Fonts\arialbd.ttf", r"C:\Windows\Fonts\calibrib.ttf"]
    else:
        candidates = [r"C:\Windows\Fonts\arial.ttf", r"C:\Windows\Fonts\calibri.ttf"]
    for c in candidates:
        if pathlib.Path(c).exists():
            return ImageFont.truetype(c, sz)
    return ImageFont.load_default()


def new_canvas(w=1100, h=560):
    img = Image.new("RGB", (w * SCALE, h * SCALE), "#FFFFFF")
    draw = ImageDraw.Draw(img)
    # Bingkai tipis akademik
    pad = 8 * SCALE
    draw.rounded_rectangle(
        [pad, pad, w * SCALE - pad, h * SCALE - pad],
        radius=14 * SCALE,
        fill="#F8FAFC",
        outline="#CBD5E1",
        width=2 * SCALE,
    )
    return img, draw, w, h


def save_aa(img, filename, w, h):
    final = img.resize((w, h), Image.Resampling.LANCZOS)
    final.save(OUT_DIR / filename, "PNG", optimize=True)
    print("SAVED:", filename)


def S(val):
    return int(round(val * SCALE))


def draw_arrow(draw, x1, y1, x2, y2, color="#1E293B", width=3, head=11):
    draw.line([S(x1), S(y1), S(x2), S(y2)], fill=color, width=S(width))
    ang = math.atan2(y2 - y1, x2 - x1)
    hx1 = x2 - head * math.cos(ang - math.pi / 6)
    hy1 = y2 - head * math.sin(ang - math.pi / 6)
    hx2 = x2 - head * math.cos(ang + math.pi / 6)
    hy2 = y2 - head * math.sin(ang + math.pi / 6)
    draw.polygon([(S(x2), S(y2)), (S(hx1), S(hy1)), (S(hx2), S(hy2))], fill=color)


# ==============================================================================
# 1. GAMBAR 2.1: KONSTRUKSI BALOK KOLIMATOR & URUTAN DAUN KARDUS 1-2-3-4
# ==============================================================================
def make_fig_2_1():
    img, d, w, h = new_canvas(1120, 540)
    f_b = get_font(bold=True, size=18)
    f_m = get_font(bold=True, mono=True, size=15)
    f_r = get_font(size=15)
    f_s = get_font(size=13)

    # Kiri: Potongan Memanjang Balok Kolimator
    d.rounded_rectangle([S(45), S(75), S(685), S(455)], radius=S(12), fill="#0F172A", outline="#334155", width=S(3))
    # Bukaan Lubang Keluar di dinding kanan balok
    d.line([S(685), S(180), S(685), S(350)], fill="#E0F2FE", width=S(6))

    # Sorot kerucut cahaya putih dari LED Senter
    d.polygon(
        [(S(152), S(240)), (S(685), S(182)), (S(685), S(348)), (S(152), S(290))],
        fill="#E0F2FE",
    )
    d.polygon(
        [(S(685), S(195)), (S(765), S(172)), (S(765), S(358)), (S(685), S(335))],
        fill="#BAE6FD",
    )

    # Modul LED Putih / Senter di dalam kiri
    d.rounded_rectangle([S(68), S(215), S(115), S(315)], radius=S(6), fill="#475569", outline="#94A3B8", width=S(2))
    d.polygon([(S(115), S(218)), (S(148), S(202)), (S(148), S(328)), (S(115), S(312))], fill="#94A3B8", outline="#E2E8F0", width=S(2))
    d.ellipse([S(141), S(204), S(157), S(326)], fill="#FFFFFF", outline="#38BDF8", width=S(3))
    d.text((S(132), S(175)), "LED Putih / Senter", fill="#F8FAFC", font=f_b, anchor="mm")
    d.text((S(122), S(342)), "(Sorot Langsung)", fill="#CBD5E1", font=f_s, anchor="mm")

    # 4 Stasiun Berjarak (1 Atas, 2 Kanan, 3 Kiri, 4 Bawah)
    stations = [
        (242, "1 · ATAS", "(Depan LED)", 118, 198, "#C89D6C", True),
        (356, "2 · KANAN", "(Dekat Atas)", 148, 255, "#B58552", True),
        (470, "3 · KIRI", "(Samping Kiri)", 275, 382, "#C89D6C", False),
        (584, "4 · BAWAH", "(Dekat Lubang)", 332, 412, "#B58552", False),
    ]
    for cx, title, sub, y1, y2, col, top_servo in stations:
        # Daun Kardus
        d.rectangle([S(cx - 7), S(y1), S(cx + 7), S(y2)], fill=col, outline="#78502B", width=S(2))
        sy = 96 if top_servo else 404
        d.rounded_rectangle([S(cx - 46), S(sy), S(cx + 46), S(sy + 30)], radius=S(5), fill="#1D4ED8", outline="#60A5FA", width=S(2))
        d.text((S(cx), S(sy + 15)), title, fill="#FFFFFF", font=get_font(bold=True, mono=True, size=13), anchor="mm")
        lbl_y = sy - 11 if top_servo else sy + 41
        d.text((S(cx), S(lbl_y)), sub, fill="#93C5FD", font=get_font(size=12), anchor="mm")

    # Panah Jarak (Space) antar-stasiun
    for x_a, x_b in [(248, 347), (363, 462), (478, 577)]:
        draw_arrow(d, x_a + 10, 478, x_b - 10, 478, "#334155", 2, 8)
        draw_arrow(d, x_b - 10, 478, x_a + 10, 478, "#334155", 2, 8)
        d.text((S((x_a + x_b) / 2), S(496)), "Jarak Aman", fill="#475569", font=f_s, anchor="mm")

    d.text((S(365), S(44)), "A. Potongan Samping Balok Kolimator (Sorot Kiri → Kanan)", fill="#0F172A", font=f_b, anchor="mm")
    d.text((S(705), S(156)), "Lubang\nKolimator", fill="#0F766E", font=f_b, anchor="lm")

    # Kanan: Tampak Depan Lubang Kolimator & 4 Daun Kardus
    d.text((S(935), S(44)), "B. Tampak Lubang Keluar", fill="#0F172A", font=f_b, anchor="mm")
    d.rounded_rectangle([S(795), S(115), S(1075), S(395)], radius=S(12), fill="#1E293B", outline="#334155", width=S(3))
    # Cahaya putih tengah
    d.rectangle([S(855), S(175), S(1015), S(335)], fill="#FFFFFF", outline="#0284C7", width=S(2))
    # 4 Daun Kardus mengelilingi bukaan
    d.rectangle([S(815), S(135), S(1055), S(182)], fill="#B58552", outline="#78502B", width=S(2))  # 1 Atas
    d.rectangle([S(815), S(328), S(1055), S(375)], fill="#B58552", outline="#78502B", width=S(2))  # 4 Bawah
    d.rectangle([S(1008), S(182), S(1055), S(328)], fill="#C89D6C", outline="#78502B", width=S(2))  # 2 Kanan
    d.rectangle([S(815), S(182), S(862), S(328)], fill="#C89D6C", outline="#78502B", width=S(2))  # 3 Kiri

    # Crosshair
    d.line([S(862), S(255), S(1008), S(255)], fill="#0284C7", width=S(2))
    d.line([S(935), S(182), S(935), S(328)], fill="#0284C7", width=S(2))
    d.text((S(935), S(158)), "#1 Kardus Atas", fill="#FFFFFF", font=f_s, anchor="mm")
    d.text((S(935), S(352)), "#4 Kardus Bawah", fill="#FFFFFF", font=f_s, anchor="mm")
    d.text((S(935), S(432)), "4 Bilah Kardus Kedap Cahaya\nMembentuk Lapang Persegi", fill="#334155", font=f_r, anchor="mm")

    save_aa(img, "fig_2_1_kolimator_kardus.png", w, h)


# ==============================================================================
# 2. GAMBAR 2.2: MIKROKONTROLER ESP32 DEVKITC V4 & PEMETAAN PIN
# ==============================================================================
def make_fig_2_2():
    img, d, w, h = new_canvas(1100, 560)
    f_title = get_font(bold=True, size=19)
    f_b = get_font(bold=True, size=15)
    f_m = get_font(bold=True, mono=True, size=14)
    f_s = get_font(size=13.5)

    d.text((S(550), S(42)), "Modul Mikrokontroler ESP32 DevKitC V4 & Pemetaan Pin Kolimator", fill="#0F172A", font=f_title, anchor="mm")

    # PCB ESP32 di Tengah (Lebar 350 px agar label pin tidak mengenai shield RF)
    bx1, by1, bx2, by2 = 375, 82, 725, 505
    d.rounded_rectangle([S(bx1), S(by1), S(bx2), S(by2)], radius=S(14), fill="#111827", outline="#334155", width=S(3))
    # Modul Kaleng RF ESP32-WROOM-32
    d.rounded_rectangle([S(476), S(124), S(624), S(285)], radius=S(8), fill="#CBD5E1", outline="#64748B", width=S(2))
    d.rectangle([S(482), S(94), S(618), S(124)], fill="#1E293B", outline="#475569", width=S(2))
    d.text((S(550), S(109)), "ANTENA WI-FI 2.4GHz", fill="#38BDF8", font=get_font(bold=True, mono=True, size=10), anchor="mm")
    d.text((S(550), S(188)), "ESP32", fill="#0F172A", font=get_font(bold=True, mono=True, size=17), anchor="mm")
    d.text((S(550), S(214)), "WROOM-32", fill="#0F172A", font=get_font(bold=True, mono=True, size=14), anchor="mm")
    d.text((S(550), S(242)), "Dual-Core 32-Bit", fill="#334155", font=get_font(size=12), anchor="mm")
    d.text((S(550), S(262)), "ADC 12-Bit", fill="#334155", font=get_font(size=12), anchor="mm")

    # Chip CP2102 & Port USB
    d.rectangle([S(518), S(345), S(582), S(402)], fill="#1E293B", outline="#64748B", width=S(2))
    d.text((S(550), S(373)), "USB\nUART", fill="#94A3B8", font=get_font(mono=True, size=11), anchor="mm")
    d.rounded_rectangle([S(505), S(472), S(595), S(520)], radius=S(5), fill="#94A3B8", outline="#475569", width=S(2))
    d.text((S(550), S(496)), "USB-C / Micro", fill="#0F172A", font=get_font(bold=True, size=12), anchor="mm")

    # Pin Header Kiri (Input & LED)
    left_pins = [
        (145, "3V3", "Tegangan Referensi Potensio (3,3 V)", "#DC2626"),
        (205, "GPIO 34", "Potensiometer Kanan-Kiri (ADC1_CH6)", "#D97706"),
        (265, "GPIO 35", "Potensiometer Atas-Bawah (ADC1_CH7)", "#7C3AED"),
        (325, "GPIO 32", "Tombol Fisik Uji LED (INPUT_PULLUP)", "#0284C7"),
        (385, "GPIO 26", "Output Kontrol Lampu LED Putih / Senter", "#059669"),
        (445, "GND", "Ground Bersama Input & Indikator", "#1E293B"),
    ]
    for py, pin_lbl, desc, col in left_pins:
        d.ellipse([S(bx1 + 12), S(py - 8), S(bx1 + 28), S(py + 8)], fill="#FACC15", outline="#854D0E", width=S(2))
        d.text((S(bx1 + 38), S(py)), pin_lbl, fill="#F8FAFC", font=f_m, anchor="lm")
        d.line([S(335), S(py), S(bx1 + 12), S(py)], fill=col, width=S(3))
        d.rounded_rectangle([S(45), S(py - 20), S(335), S(py + 20)], radius=S(7), fill="#FFFFFF", outline=col, width=S(2))
        d.text((S(190), S(py)), desc, fill="#0F172A", font=f_s, anchor="mm")

    # Pin Header Kanan (4 Servo Menghadap Kanan & Power 5V)
    right_pins = [
        (145, "GPIO 21", "PWM Servo #1 Atas (Depan LED · Sesuai)", "#059669"),
        (205, "GPIO 19", "PWM Servo #2 Samping Kanan (Dibalik)", "#0284C7"),
        (265, "GPIO 18", "PWM Servo #3 Samping Kiri (Sesuai)", "#2563EB"),
        (325, "GPIO 22", "PWM Servo #4 Bawah (Dekat Lubang · Dibalik)", "#0D9488"),
        (385, "5V / VIN", "Masukan Catu Daya 5 V DC (Step-Down)", "#DC2626"),
        (445, "GND", "Ground Bersama Catu Daya & 4 Servo", "#1E293B"),
    ]
    for py, pin_lbl, desc, col in right_pins:
        d.ellipse([S(bx2 - 26), S(py - 8), S(bx2 - 10), S(py + 8)], fill="#FACC15", outline="#854D0E", width=S(2))
        d.text((S(bx2 - 34), S(py)), pin_lbl, fill="#F8FAFC", font=get_font(bold=True, mono=True, size=12.5), anchor="rm")
        d.line([S(bx2 - 10), S(py), S(756), S(py)], fill=col, width=S(3))
        d.rounded_rectangle([S(756), S(py - 20), S(1068), S(py + 20)], radius=S(7), fill="#FFFFFF", outline=col, width=S(2))
        d.text((S(912), S(py)), desc, fill="#0F172A", font=get_font(size=12.5), anchor="mm")

    save_aa(img, "fig_2_2_esp32.png", w, h)


# ==============================================================================
# 3. GAMBAR 2.3: MOTOR SERVO 180 DERAJAT & ORIENTASI MENGHADAP KANAN
# ==============================================================================
def make_fig_2_3():
    img, d, w, h = new_canvas(1100, 500)
    f_title = get_font(bold=True, size=19)
    f_b = get_font(bold=True, size=16)
    f_m = get_font(bold=True, mono=True, size=14)
    f_r = get_font(size=14)

    d.text((S(550), S(40)), "Karakteristik Motor Servo 180° & Konfigurasi Pasangan Menghadap Kanan", fill="#0F172A", font=f_title, anchor="mm")

    # Panel Kiri: Anatomi Fisik Servo Menghadap Kanan & Kabel PWM
    d.rounded_rectangle([S(45), S(75), S(525), S(455)], radius=S(12), fill="#FFFFFF", outline="#CBD5E1", width=S(2))
    d.text((S(285), S(104)), "A. Konstruksi Motor Servo Menghadap Kanan", fill="#0F172A", font=f_b, anchor="mm")

    # Kabel 3 warna (digeser ke kanan agar label kiri memiliki ruang lega)
    d.line([S(172), S(245), S(225), S(245)], fill="#F59E0B", width=S(5))
    d.line([S(172), S(262), S(225), S(262)], fill="#DC2626", width=S(5))
    d.line([S(172), S(279), S(225), S(279)], fill="#475569", width=S(5))
    d.text((S(166), S(243)), "PWM (Oranye)", fill="#B45309", font=get_font(size=11.5), anchor="rm")
    d.text((S(166), S(262)), "VCC +5V (Merah)", fill="#DC2626", font=get_font(size=11.5), anchor="rm")
    d.text((S(166), S(281)), "GND (Hitam)", fill="#334155", font=get_font(size=11.5), anchor="rm")

    # Bodi Servo Biru Menghadap Kanan
    d.rounded_rectangle([S(206), S(215), S(424), S(236)], radius=S(4), fill="#1E3A8A")
    d.rounded_rectangle([S(225), S(182), S(405), S(315)], radius=S(10), fill="#2563EB", outline="#1E40AF", width=S(3))
    d.text((S(296), S(238)), "MOTOR SERVO", fill="#FFFFFF", font=get_font(bold=True, size=14.5), anchor="mm")
    d.text((S(296), S(268)), "ARAH BODI →", fill="#FEF08A", font=get_font(bold=True, mono=True, size=13), anchor="mm")

    # Poros Gear di Kanan + Horn
    cx, cy = 372, 248
    d.ellipse([S(cx - 21), S(cy - 21), S(cx + 21), S(cy + 21)], fill="#E2E8F0", outline="#475569", width=S(2))
    d.rounded_rectangle([S(cx - 9), S(cy - 90), S(cx + 9), S(cy + 12)], radius=S(8), fill="#F8FAFC", outline="#0F172A", width=S(2))
    d.ellipse([S(cx - 5), S(cy - 5), S(cx + 5), S(cy + 5)], fill="#0F172A")
    draw_arrow(d, cx + 14, cy - 75, cx + 72, cy - 22, "#059669", 3, 10)
    d.text((S(468), S(162)), "Rotasi Tuas\n0° s.d. 90°", fill="#059669", font=get_font(bold=True, size=14), anchor="mm")

    # Info Pulsa PWM di bawah
    d.rounded_rectangle([S(64), S(348), S(506), S(432)], radius=S(8), fill="#F1F5F9", outline="#CBD5E1", width=S(2))
    d.text((S(285), S(372)), "Sinyal Kontrol PWM 50 Hz (Periode T = 20 ms)", fill="#0F172A", font=get_font(bold=True, size=14.5), anchor="mm")
    d.text((S(285), S(404)), "0°=544 µs  |  45°=1008 µs  |  90°=1472 µs  |  180°=2400 µs", fill="#1E40AF", font=get_font(bold=True, mono=True, size=11.5), anchor="mm")

    # Panel Kanan: Perbandingan Servo Sesuai Arah vs Servo Dibalik
    d.rounded_rectangle([S(555), S(75), S(1055), S(455)], radius=S(12), fill="#FFFFFF", outline="#CBD5E1", width=S(2))
    d.text((S(805), S(104)), "B. Pasangan Servo Menghadap Kanan (0°–90°)", fill="#0F172A", font=f_b, anchor="mm")

    # Sub-box 1: Sesuai Arah (#1 Atas & #3 Kiri)
    d.rounded_rectangle([S(585), S(138), S(1025), S(275)], radius=S(10), fill="#EFF6FF", outline="#93C5FD", width=S(2))
    d.text((S(605), S(164)), "1. Servo Sesuai Arah (#1 Atas & #3 Kiri)", fill="#1E3A8A", font=f_b, anchor="lm")
    d.text((S(605), S(196)), "Rumus Sudut :  θ_servo = θ_tutup  (0° → 90°)", fill="#0F172A", font=f_m, anchor="lm")
    d.text((S(605), S(226)), "• Saat Buka Penuh (θ = 0°)   → Posisi Servo = 0°", fill="#334155", font=f_r, anchor="lm")
    d.text((S(605), S(252)), "• Saat Tutup Penuh (θ = 90°) → Posisi Servo = 90°", fill="#334155", font=f_r, anchor="lm")

    # Sub-box 2: Dibalik (#2 Kanan & #4 Bawah)
    d.rounded_rectangle([S(585), S(298), S(1025), S(435)], radius=S(10), fill="#ECFEFF", outline="#67E8F9", width=S(2))
    d.text((S(605), S(324)), "2. Servo Dibalik (#2 Samping Kanan & #4 Bawah)", fill="#0E7490", font=f_b, anchor="lm")
    d.text((S(605), S(356)), "Rumus Sudut :  θ_balik = 90° − θ_tutup  (90° → 0°)", fill="#0F172A", font=f_m, anchor="lm")
    d.text((S(605), S(386)), "• Saat Buka Penuh (θ = 0°)   → Posisi Servo = 90°", fill="#334155", font=f_r, anchor="lm")
    d.text((S(605), S(412)), "• Saat Tutup Penuh (θ = 90°) → Posisi Servo = 0°", fill="#334155", font=f_r, anchor="lm")

    save_aa(img, "fig_2_3_servo.png", w, h)


# ==============================================================================
# 4. GAMBAR 2.4: LAMPU LED PUTIH / LAMPU LED SENTER SOROT LANGSUNG
# ==============================================================================
def make_fig_2_4():
    img, d, w, h = new_canvas(1100, 460)
    f_title = get_font(bold=True, size=19)
    f_b = get_font(bold=True, size=15.5)
    f_r = get_font(size=14)
    f_m = get_font(bold=True, mono=True, size=13.5)

    d.text((S(550), S(40)), "Modul Lampu LED Putih / Reflektor LED Senter Sebagai Indikator Lapang Sinar-X", fill="#0F172A", font=f_title, anchor="mm")

    # Ilustrasi Modul Reflektor LED Senter di Kiri-Tengah
    d.rounded_rectangle([S(55), S(80), S(640), S(415)], radius=S(12), fill="#0F172A", outline="#334155", width=S(2))

    # Sorot Cahaya Putih Terfokus
    d.polygon([(S(292), S(190)), (S(615), S(115)), (S(615), S(380)), (S(292), S(305))], fill="#E0F2FE")
    d.polygon([(S(292), S(212)), (S(615), S(158)), (S(615), S(338)), (S(292), S(284))], fill="#FFFFFF")

    # Heatsink & Reflektor Senter
    for i in range(5):
        yy = 178 + i * 28
        d.rectangle([S(95), S(yy), S(132), S(yy + 16)], fill="#64748B", outline="#94A3B8", width=S(1))
    d.rounded_rectangle([S(132), S(172), S(215), S(324)], radius=S(8), fill="#475569", outline="#CBD5E1", width=S(2))
    d.polygon([(S(215), S(175)), (S(288), S(148)), (S(288), S(348)), (S(215), S(321))], fill="#94A3B8", outline="#F8FAFC", width=S(2))
    # Emitter Chip Putih & Lensa
    d.ellipse([S(276), S(148), S(304), S(348)], fill="#FFFFFF", outline="#38BDF8", width=S(3))

    # Pin Anoda (+) & Katoda (-)
    d.line([S(68), S(225), S(95), S(225)], fill="#DC2626", width=S(4))
    d.line([S(68), S(272), S(95), S(272)], fill="#38BDF8", width=S(4))
    d.text((S(174), S(248)), "BODY &\nDRIVER", fill="#F8FAFC", font=f_m, anchor="mm")
    d.text((S(475), S(248)), "BERKAS CAHAYA PUTIH\nTERARAH (6000K–6500K)", fill="#0369A1", font=f_b, anchor="mm")
    d.text((S(348), S(392)), "Dipasang di Dalam Sisi Kiri Balok — Menyorot Lurus Tanpa Cermin 45°", fill="#CBD5E1", font=f_r, anchor="mm")

    # Skema Rangkaian Kontrol GPIO 26 di Kanan
    d.rounded_rectangle([S(665), S(80), S(1045), S(415)], radius=S(12), fill="#FFFFFF", outline="#CBD5E1", width=S(2))
    d.text((S(855), S(112)), "Rangkaian Pengendali LED Putih", fill="#0F172A", font=f_b, anchor="mm")

    boxes = [
        (165, "Pin GPIO 26 ESP32 / Sakelar Website", "#EFF6FF", "#2563EB"),
        (245, "Resistor Pembatas / Modul Driver / Relay", "#FEF3C7", "#D97706"),
        (325, "Lampu LED Putih / Senter Kolimator", "#ECFDF5", "#059669"),
    ]
    for cy, txt, bg, bd in boxes:
        d.rounded_rectangle([S(695), S(cy - 24), S(1015), S(cy + 24)], radius=S(8), fill=bg, outline=bd, width=S(2))
        d.text((S(855), S(cy)), txt, fill="#0F172A", font=f_r, anchor="mm")
    draw_arrow(d, 855, 189, 855, 221, "#334155", 2.5, 9)
    draw_arrow(d, 855, 269, 855, 301, "#334155", 2.5, 9)
    d.text((S(855), S(382)), "Standar Iluminasi Lapang: IEC 60601-2-54", fill="#475569", font=f_s if "f_s" in locals() else get_font(size=13), anchor="mm")

    save_aa(img, "fig_2_4_led_putih_senter.png", w, h)


# ==============================================================================
# 5. GAMBAR 2.5: POTENSIOMETER PUTAR ANALOG 3-TERMINAL & PEMBAGI TEGANGAN
# ==============================================================================
def make_fig_2_5():
    img, d, w, h = new_canvas(1100, 460)
    f_title = get_font(bold=True, size=19)
    f_b = get_font(bold=True, size=16)
    f_m = get_font(bold=True, mono=True, size=14)
    f_r = get_font(size=14)

    d.text((S(550), S(40)), "Komponen Potensiometer Putar Linear (B10K) & Rangkaian Pembagi Tegangan ADC1", fill="#0F172A", font=f_title, anchor="mm")

    # Kiri: Ilustrasi Fisik Potensiometer
    d.rounded_rectangle([S(50), S(80), S(520), S(415)], radius=S(12), fill="#FFFFFF", outline="#CBD5E1", width=S(2))
    d.text((S(285), S(110)), "A. Bentuk Fisik & 3 Kaki Terminal", fill="#0F172A", font=f_b, anchor="mm")

    cx, cy = 285, 225
    d.ellipse([S(cx - 72), S(cy - 72), S(cx + 72), S(cy + 72)], fill="#334155", outline="#0F172A", width=S(3))
    d.ellipse([S(cx - 46), S(cy - 46), S(cx + 46), S(cy + 46)], fill="#94A3B8", outline="#1E293B", width=S(2))
    d.line([S(cx), S(cy), S(cx + 30), S(cy - 30)], fill="#0F172A", width=S(5))
    d.text((S(cx), S(cy - 88)), "0° (0 V) ──────► 90° (3,3 V)", fill="#1E40AF", font=f_m, anchor="mm")

    # 3 Kaki Terminal dengan jarak label lega
    pins = [
        (cx - 56, cx - 132, "Pin 1 (VCC)", "3,3 V ESP32", "#DC2626"),
        (cx, cx, "Pin 2 (SIG)", "GPIO 34 / 35", "#D97706"),
        (cx + 56, cx + 132, "Pin 3 (GND)", "GND ESP32", "#1E293B"),
    ]
    for px, lx, p1, p2, col in pins:
        d.rectangle([S(px - 8), S(cy + 68), S(px + 8), S(cy + 110)], fill="#CBD5E1", outline="#475569", width=S(2))
        d.ellipse([S(px - 4), S(cy + 96), S(px + 4), S(cy + 104)], fill="#FFFFFF", outline="#475569")
        d.line([S(px), S(cy + 110), S(lx), S(cy + 126)], fill=col, width=S(2))
        d.text((S(lx), S(cy + 140)), p1, fill=col, font=get_font(bold=True, size=12.5), anchor="mm")
        d.text((S(lx), S(cy + 160)), p2, fill="#475569", font=get_font(size=12), anchor="mm")

    # Kanan: Skema Konversi Tegangan ke ADC 12-Bit ESP32
    d.rounded_rectangle([S(550), S(80), S(1050), S(415)], radius=S(12), fill="#FFFFFF", outline="#CBD5E1", width=S(2))
    d.text((S(800), S(110)), "B. Konversi Pembagi Tegangan ke ADC 12-Bit", fill="#0F172A", font=f_b, anchor="mm")

    steps = [
        (175, "Putaran Mekanik Knop Potensiometer", " Sudut Putar Manual Pengguna", "#EFF6FF", "#3B82F6"),
        (255, "Tegangan Analog Keluaran (V_out)", "Rentang Kontinu: 0,00 V s.d. 3,30 V DC", "#FEF3C7", "#D97706"),
        (335, "Kanal ADC1 ESP32 (GPIO 34 & GPIO 35)", "Nilai Digital 12-Bit: 0 s.d. 4095 → Sudut 0°–90°", "#ECFDF5", "#059669"),
    ]
    for sy, t1, t2, bg, bd in steps:
        d.rounded_rectangle([S(585), S(sy - 28), S(1015), S(sy + 28)], radius=S(9), fill=bg, outline=bd, width=S(2))
        d.text((S(800), S(sy - 9)), t1, fill="#0F172A", font=f_b, anchor="mm")
        d.text((S(800), S(sy + 13)), t2, fill="#334155", font=f_r, anchor="mm")
    draw_arrow(d, 800, 203, 800, 227, "#334155", 2.5, 9)
    draw_arrow(d, 800, 283, 800, 307, "#334155", 2.5, 9)

    save_aa(img, "fig_2_5_potensiometer.png", w, h)


# ==============================================================================
# 6. GAMBAR 2.6: CATU DAYA 12V DC & MODUL STEP-DOWN BUCK CONVERTER 5V
# ==============================================================================
def make_fig_2_6():
    img, d, w, h = new_canvas(1100, 430)
    f_title = get_font(bold=True, size=19)
    f_b = get_font(bold=True, size=16)
    f_m = get_font(bold=True, mono=True, size=14)
    f_r = get_font(size=14)

    d.text((S(550), S(42)), "Arsitektur Distribusi Catu Daya 12 V DC dan Konverter Step-Down 5 V", fill="#0F172A", font=f_title, anchor="mm")

    # Blok 1: Adaptor 12V DC
    d.rounded_rectangle([S(60), S(140), S(310), S(310)], radius=S(12), fill="#1E293B", outline="#0F172A", width=S(3))
    d.text((S(185), S(200)), "ADAPTOR DC", fill="#F8FAFC", font=f_b, anchor="mm")
    d.text((S(185), S(232)), "12 V DC", fill="#38BDF8", font=get_font(bold=True, mono=True, size=20), anchor="mm")
    d.text((S(185), S(266)), "Sumber Daya Utama", fill="#CBD5E1", font=f_r, anchor="mm")

    # Blok 2: Modul Step-Down Buck Converter
    d.rounded_rectangle([S(405), S(130), S(695), S(320)], radius=S(12), fill="#065F46", outline="#047857", width=S(3))
    d.ellipse([S(435), S(160), S(485), S(210)], fill="#94A3B8", outline="#334155", width=S(2))
    d.ellipse([S(615), S(160), S(665), S(210)], fill="#94A3B8", outline="#334155", width=S(2))
    d.rectangle([S(518), S(158), S(582), S(212)], fill="#1E293B", outline="#475569", width=S(2))
    d.text((S(550), S(252)), "STEP-DOWN BUCK DC-DC", fill="#FFFFFF", font=f_b, anchor="mm")
    d.text((S(550), S(284)), "IN: 12 V  ───►  OUT: 5,0 V Stabil", fill="#A7F3D0", font=f_m, anchor="mm")

    draw_arrow(d, 310, 225, 405, 225, "#DC2626", 4, 12)
    d.text((S(357), S(202)), "+12 V", fill="#DC2626", font=f_m, anchor="mm")

    # Blok 3A: Ke 4 Motor Servo
    d.rounded_rectangle([S(795), S(95), S(1045), S(210)], radius=S(10), fill="#EFF6FF", outline="#2563EB", width=S(2))
    d.text((S(920), S(136)), "Rel Daya 4 Motor Servo", fill="#1E3A8A", font=f_b, anchor="mm")
    d.text((S(920), S(170)), "5 V DC (Servo #1, #2, #3, #4)", fill="#334155", font=f_r, anchor="mm")

    # Blok 3B: Ke ESP32 & Rangkaian Kontrol
    d.rounded_rectangle([S(795), S(240), S(1045), S(355)], radius=S(10), fill="#ECFDF5", outline="#059669", width=S(2))
    d.text((S(920), S(281)), "Mikrokontroler ESP32 & LED", fill="#065F46", font=f_b, anchor="mm")
    d.text((S(920), S(315)), "Pin 5V/VIN → Regulator 3,3 V", fill="#334155", font=f_r, anchor="mm")

    draw_arrow(d, 695, 185, 795, 152, "#DC2626", 3.5, 11)
    draw_arrow(d, 695, 265, 795, 298, "#059669", 3.5, 11)
    d.text((S(742), S(142)), "+5 V", fill="#DC2626", font=f_m, anchor="mm")
    d.text((S(742), S(308)), "+5 V", fill="#059669", font=f_m, anchor="mm")
    d.text((S(550), S(385)), "Ground (GND) seluruh modul dihubungkan secara terpadu (Common Ground)", fill="#475569", font=f_r, anchor="mm")

    save_aa(img, "fig_2_6_catu_daya_stepdown.png", w, h)


# ==============================================================================
# 7. GAMBAR 3.1: DIAGRAM BLOK ARSITEKTUR SISTEM KOLIMATOR ESP32 MULTI-DEVICE
# ==============================================================================
def make_fig_3_1():
    img, d, w, h = new_canvas(1120, 520)
    f_title = get_font(bold=True, size=19)
    f_b = get_font(bold=True, size=15.5)
    f_r = get_font(size=13.5)
    f_m = get_font(bold=True, mono=True, size=13)

    d.text((S(560), S(40)), "Diagram Blok Sistem Prototipe Kolimator X-Ray Berbasis ESP32 & Website Multi-Device", fill="#0F172A", font=f_title, anchor="mm")

    # BLOK INPUT (Kiri)
    in_boxes = [
        (130, "Potensiometer 1 (Atas-Bawah)", "Input Analog ADC1 (GPIO 35)", "#EFF6FF", "#2563EB"),
        (240, "Potensiometer 2 (Kanan-Kiri)", "Input Analog ADC1 (GPIO 34)", "#EFF6FF", "#2563EB"),
        (350, "Tombol Tekan Uji Fisik", "Input Digital (GPIO 32)", "#F0FDF4", "#16A34A"),
        (450, "Website Multi-Device (HP & Laptop)", "Potensio Virtual & Sakelar LED (Wi-Fi/MQTT/HTTP)", "#FEF3C7", "#D97706"),
    ]
    for cy, t1, t2, bg, bd in in_boxes:
        d.rounded_rectangle([S(38), S(cy - 38), S(362), S(cy + 38)], radius=S(10), fill=bg, outline=bd, width=S(2))
        d.text((S(200), S(cy - 11)), t1, fill="#0F172A", font=get_font(bold=True, size=14.5), anchor="mm")
        d.text((S(200), S(cy + 14)), t2, fill="#334155", font=get_font(size=12), anchor="mm")

    # BLOK PROSES ESP32 (Tengah)
    d.rounded_rectangle([S(425), S(145), S(695), S(395)], radius=S(14), fill="#0F172A", outline="#0284C7", width=S(3))
    d.text((S(560), S(190)), "MIKROKONTROLER", fill="#38BDF8", font=f_m, anchor="mm")
    d.text((S(560), S(220)), "ESP32 DEVKITC V4", fill="#FFFFFF", font=get_font(bold=True, size=18), anchor="mm")
    d.text((S(560), S(262)), "• Akuisisi ADC 12-Bit (0–4095)", fill="#E2E8F0", font=f_r, anchor="mm")
    d.text((S(560), S(290)), "• Pemetaan Sudut 0°–90° & Inversi", fill="#E2E8F0", font=f_r, anchor="mm")
    d.text((S(560), S(318)), "• Generator 4 Kanal PWM 50 Hz", fill="#E2E8F0", font=f_r, anchor="mm")
    d.text((S(560), S(346)), "• WebServer & Sinkronisasi Cloud", fill="#E2E8F0", font=f_r, anchor="mm")

    # Catu Daya di Atas Tengah
    d.rounded_rectangle([S(415), S(68), S(705), S(116)], radius=S(8), fill="#FEE2E2", outline="#DC2626", width=S(2))
    d.text((S(560), S(92)), "Catu Daya 12V DC + Step-Down 5V", fill="#991B1B", font=get_font(bold=True, size=14.5), anchor="mm")
    draw_arrow(d, 560, 116, 560, 145, "#DC2626", 3, 9)

    # Panah Input -> ESP32
    draw_arrow(d, 355, 130, 425, 205, "#2563EB", 2.8, 10)
    draw_arrow(d, 355, 240, 425, 255, "#2563EB", 2.8, 10)
    draw_arrow(d, 355, 350, 425, 305, "#16A34A", 2.8, 10)
    # Dua arah untuk Website <-> ESP32
    draw_arrow(d, 355, 442, 425, 360, "#D97706", 2.8, 10)
    draw_arrow(d, 425, 375, 355, 458, "#D97706", 2.8, 10)

    # BLOK OUTPUT (Kanan)
    out_boxes = [
        (115, "Servo #1 Atas (GPIO 21)", "Daun Kardus Atas · Sesuai (0°→90°)", "#ECFDF5", "#059669"),
        (202, "Servo #2 Kanan (GPIO 19)", "Daun Kardus Kanan · Dibalik (90°→0°)", "#ECFEFF", "#0891B2"),
        (289, "Servo #3 Kiri (GPIO 18)", "Daun Kardus Kiri · Sesuai (0°→90°)", "#ECFDF5", "#059669"),
        (376, "Servo #4 Bawah (GPIO 22)", "Daun Kardus Bawah · Dibalik (90°→0°)", "#ECFEFF", "#0891B2"),
        (460, "Lampu LED Putih / Senter (GPIO 26)", "Indikator Optik Lapang Sinar-X", "#F8FAFC", "#475569"),
    ]
    for cy, t1, t2, bg, bd in out_boxes:
        d.rounded_rectangle([S(765), S(cy - 34), S(1078), S(cy + 34)], radius=S(10), fill=bg, outline=bd, width=S(2))
        d.text((S(921), S(cy - 10)), t1, fill="#0F172A", font=f_b, anchor="mm")
        d.text((S(921), S(cy + 13)), t2, fill="#334155", font=f_r, anchor="mm")

    for oy, sy in [(115, 195), (202, 235), (289, 275), (376, 315), (460, 355)]:
        draw_arrow(d, 695, sy, 765, oy, "#0F172A", 2.8, 10)

    save_aa(img, "fig_3_1_blok_diagram.png", w, h)


# ==============================================================================
# 8. GAMBAR 3.2: SKEMA PENGKABELAN (WIRING DIAGRAM) LENGKAP SISTEM ESP32
# ==============================================================================
def make_fig_3_2():
    img, d, w, h = new_canvas(1140, 580)
    f_title = get_font(bold=True, size=19)
    f_b = get_font(bold=True, size=15)
    f_m = get_font(bold=True, mono=True, size=13)
    f_s = get_font(size=12.5)

    d.text((S(570), S(38)), "Skema Pengkabelan (Wiring Diagram) Prototipe Kolimator X-Ray ESP32", fill="#0F172A", font=f_title, anchor="mm")

    # ESP32 Central Board
    d.rounded_rectangle([S(430), S(88), S(690), S(478)], radius=S(12), fill="#111827", outline="#334155", width=S(3))
    d.text((S(560), S(112)), "ESP32 DEVKITC V4", fill="#38BDF8", font=get_font(bold=True, mono=True, size=15), anchor="mm")

    # Rel Daya 5V & GND Bawah
    d.rounded_rectangle([S(390), S(505), S(1085), S(552)], radius=S(8), fill="#FEF2F2", outline="#DC2626", width=S(2))
    d.text((S(738), S(528)), "REL CATU DAYA +5 V DC & COMMON GND (DARI MODUL STEP-DOWN 12 V → 5 V)", fill="#991B1B", font=f_m, anchor="mm")
    d.line([S(560), S(475), S(560), S(505)], fill="#DC2626", width=S(4))

    # Komponen Sisi Kiri (2 Potensiometer, Tombol Uji, LED Putih/Senter)
    left_mods = [
        (145, "Potensiometer Kanan-Kiri", "VCC→3V3 | SIG→GPIO 34 | GND", "#D97706", "34"),
        (245, "Potensiometer Atas-Bawah", "VCC→3V3 | SIG→GPIO 35 | GND", "#7C3AED", "35"),
        (345, "Tombol Fisik Uji LED", "Pin 1→GPIO 32 | Pin 2→GND", "#0284C7", "32"),
        (445, "Lampu LED Putih / Senter", "Anoda(+)+R220Ω→GPIO 26 | Katoda(-)→GND", "#059669", "26"),
    ]
    for cy, name, pins, col, gpio in left_mods:
        d.rounded_rectangle([S(45), S(cy - 34), S(345), S(cy + 34)], radius=S(9), fill="#FFFFFF", outline=col, width=S(2))
        d.text((S(195), S(cy - 10)), name, fill="#0F172A", font=f_b, anchor="mm")
        d.text((S(195), S(cy + 13)), pins, fill="#475569", font=f_s, anchor="mm")
        d.line([S(345), S(cy), S(430), S(cy)], fill=col, width=S(3.5))
        d.text((S(442), S(cy)), f"GPIO {gpio}", fill="#F8FAFC", font=f_m, anchor="lm")

    # Komponen Sisi Kanan (4 Servo Menghadap Kanan Urutan 1-2-3-4)
    right_servos = [
        (145, "Servo #1 · Atas (Depan LED)", "PWM→GPIO 21 | V+→5V | GND [Sesuai]", "#059669", "21"),
        (238, "Servo #2 · Samping Kanan", "PWM→GPIO 19 | V+→5V | GND [Dibalik]", "#0284C7", "19"),
        (331, "Servo #3 · Samping Kiri", "PWM→GPIO 18 | V+→5V | GND [Sesuai]", "#2563EB", "18"),
        (424, "Servo #4 · Bawah (Dekat Lubang)", "PWM→GPIO 22 | V+→5V | GND [Dibalik]", "#0D9488", "22"),
    ]
    for cy, name, pins, col, gpio in right_servos:
        d.rounded_rectangle([S(780), S(cy - 34), S(1095), S(cy + 34)], radius=S(9), fill="#FFFFFF", outline=col, width=S(2))
        d.text((S(937), S(cy - 10)), name, fill="#0F172A", font=f_b, anchor="mm")
        d.text((S(937), S(cy + 13)), pins, fill="#475569", font=f_s, anchor="mm")
        d.line([S(690), S(cy), S(780), S(cy)], fill=col, width=S(3.5))
        d.text((S(678), S(cy)), f"GPIO {gpio}", fill="#F8FAFC", font=f_m, anchor="rm")
        # Garis cabang suplai 5V ke rel bawah
        d.line([S(1075), S(cy + 34), S(1075), S(505)], fill="#DC2626", width=S(2))

    save_aa(img, "fig_3_2_wiring_esp32.png", w, h)


if __name__ == "__main__":
    make_fig_2_1()
    make_fig_2_2()
    make_fig_2_3()
    make_fig_2_4()
    make_fig_2_5()
    make_fig_2_6()
    make_fig_3_1()
    make_fig_3_2()
    print("ALL 8 TECHNICAL FIGURES GENERATED SUCCESSFULLY!")
