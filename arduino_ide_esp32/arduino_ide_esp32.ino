#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
// Website HTML tertanam langsung di PROGMEM ESP32:
const char INDEX_HTML[] PROGMEM = R"KOLIMATOR_HTML(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>Kolimator X-Ray ESP32 — Simulasi Urutan Servo 1-2-3-4 (0°–90°)</title>
  <link rel="preconnect" href="https://fonts.googleapis.com" />
  <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin />
  <link href="https://fonts.googleapis.com/css2?family=Fira+Code:wght@400;500;600;700&family=Fira+Sans:wght@400;500;600;700&display=swap" rel="stylesheet" />
  <style>
    :root {
      --bg-page: #0a0f1d;
      --bg-surface: #111827;
      --bg-card: #161f33;
      --bg-elevated: #1e293b;
      --border: #283548;
      --border-hover: #3b4d6b;
      --text-primary: #f1f5f9;
      --text-secondary: #cbd5e1;
      --text-muted: #8896ab;
      --blue: #38bdf8;
      --blue-soft: rgba(56, 189, 248, 0.14);
      --emerald: #34d399;
      --emerald-soft: rgba(52, 211, 153, 0.14);
      --amber: #facc15;
      --font-sans: 'Fira Sans', system-ui, -apple-system, sans-serif;
      --font-mono: 'Fira Code', ui-monospace, Consolas, monospace;
    }

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
    }

    html, body {
      min-height: 100%;
      background: var(--bg-page);
      color: var(--text-primary);
      font-family: var(--font-sans);
      font-size: 14px;
      line-height: 1.45;
      -webkit-font-smoothing: antialiased;
    }

    button, input, select {
      font-family: inherit;
    }

    button:focus-visible, input:focus-visible, select:focus-visible, summary:focus-visible {
      outline: 2px solid var(--blue);
      outline-offset: 2px;
    }

    .workspace {
      max-width: 1220px;
      margin: 0 auto;
      padding: 16px 18px;
      min-height: 100vh;
      display: flex;
      flex-direction: column;
      gap: 14px;
    }

    .topbar {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      flex-wrap: wrap;
      background: var(--bg-surface);
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 10px 16px;
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 11px;
    }

    .brand-icon {
      width: 34px;
      height: 34px;
      border-radius: 9px;
      background: linear-gradient(135deg, #0284c7, #1d4ed8);
      display: grid;
      place-items: center;
      color: #fff;
      flex-shrink: 0;
    }

    .brand-text h1 {
      font-size: 0.98rem;
      font-weight: 700;
      letter-spacing: -0.01em;
    }

    .brand-text span {
      font-size: 0.75rem;
      color: var(--text-muted);
    }

    .conn-chip {
      display: inline-flex;
      align-items: center;
      gap: 7px;
      padding: 6px 12px;
      border-radius: 999px;
      font-size: 0.76rem;
      font-weight: 600;
      background: var(--bg-card);
      border: 1px solid var(--border);
      color: var(--text-secondary);
      cursor: pointer;
      transition: border-color 150ms ease, background 150ms ease;
    }

    .conn-chip:hover {
      border-color: var(--blue);
    }

    .conn-chip .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: #64748b;
    }

    .conn-chip.standby .dot {
      background: var(--blue);
    }

    .conn-chip.live {
      background: var(--emerald-soft);
      border-color: rgba(52, 211, 153, 0.45);
      color: #6ee7b7;
    }

    .conn-chip.live .dot {
      background: var(--emerald);
      box-shadow: 0 0 8px var(--emerald);
    }

    .main-grid {
      flex: 1;
      display: grid;
      grid-template-columns: minmax(0, 1.42fr) minmax(330px, 0.9fr);
      gap: 14px;
      align-items: stretch;
    }

    /* ==================== LEFT: 3D & DIAGRAM STAGE ==================== */
    .stage-card {
      background: var(--bg-surface);
      border: 1px solid var(--border);
      border-radius: 16px;
      display: flex;
      flex-direction: column;
      overflow: hidden;
      min-height: 545px;
    }

    .stage-header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      padding: 10px 14px;
      border-bottom: 1px solid var(--border);
      flex-wrap: wrap;
    }

    .segmented-tabs {
      display: inline-flex;
      background: var(--bg-page);
      border: 1px solid var(--border);
      border-radius: 9px;
      padding: 3px;
      gap: 3px;
    }

    .seg-btn {
      background: transparent;
      border: none;
      color: var(--text-muted);
      font-size: 0.78rem;
      font-weight: 600;
      padding: 6px 12px;
      border-radius: 6px;
      cursor: pointer;
      transition: all 150ms ease;
    }

    .seg-btn:hover {
      color: var(--text-primary);
    }

    .seg-btn.active {
      background: var(--bg-elevated);
      color: var(--blue);
    }

    .aperture-pill {
      font-family: var(--font-mono);
      font-size: 0.76rem;
      color: var(--text-secondary);
      background: var(--bg-card);
      border: 1px solid var(--border);
      padding: 5px 10px;
      border-radius: 8px;
      display: inline-flex;
      align-items: center;
      gap: 7px;
    }

    .aperture-pill .beam-dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: #475569;
    }

    .aperture-pill .beam-dot.on {
      background: #ffffff;
      box-shadow: 0 0 9px #ffffff, 0 0 15px var(--blue);
    }

    .stage-viewport {
      position: relative;
      flex: 1;
      display: flex;
      align-items: center;
      justify-content: center;
      background: radial-gradient(circle at 50% 50%, #131d33 0%, #090e1a 82%);
      overflow: hidden;
    }

    #view3DContainer {
      position: absolute;
      inset: 0;
      display: block;
    }

    #view3DContainer canvas {
      width: 100% !important;
      height: 100% !important;
      display: block;
      cursor: grab;
    }

    #view3DContainer canvas:active {
      cursor: grabbing;
    }

    /* Floating 3D Pin Labels (1-2-3-4) */
    .pin-3d {
      position: absolute;
      left: 0;
      top: 0;
      transform: translate(-50%, -50%);
      background: rgba(15, 23, 42, 0.88);
      border: 1px solid rgba(56, 189, 248, 0.45);
      color: #e2e8f0;
      font-family: var(--font-mono);
      font-size: 10.5px;
      font-weight: 600;
      padding: 2px 7px;
      border-radius: 6px;
      pointer-events: none;
      white-space: nowrap;
      z-index: 4;
    }

    .pin-3d.led-pin {
      border-color: rgba(248, 250, 252, 0.75);
      color: #ffffff;
    }

    /* KATALOG KOMPONEN DI DALAM STAGE (GAMBAR -> TABEL -> PENJELASAN) */
    #viewCompContainer {
      width: 100%;
      height: 100%;
      max-height: 540px;
      display: none;
      overflow-y: auto;
      padding: 16px;
      flex-direction: column;
      gap: 16px;
    }

    .comp-card {
      background: rgba(17, 24, 39, 0.92);
      border: 1px solid var(--border);
      border-radius: 13px;
      padding: 15px;
      display: flex;
      flex-direction: column;
      gap: 11px;
    }

    .comp-card h3 {
      font-size: 0.92rem;
      color: var(--blue);
      font-weight: 700;
    }

    .comp-fig {
      background: #0b1222;
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 12px;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 6px;
    }

    .comp-fig img {
      width: 100%;
      max-width: 340px;
      max-height: 220px;
      object-fit: contain;
      border-radius: 8px;
      background: #ffffff;
      padding: 4px;
    }

    .comp-fig figcaption {
      font-size: 0.72rem;
      color: var(--text-muted);
      font-style: italic;
    }

    .comp-table {
      width: 100%;
      border-collapse: collapse;
      font-size: 0.75rem;
    }

    .comp-table th, .comp-table td {
      border: 1px solid var(--border);
      padding: 6px 9px;
      text-align: left;
    }

    .comp-table th {
      background: var(--bg-elevated);
      color: var(--text-primary);
      width: 38%;
    }

    .comp-table td {
      color: var(--text-secondary);
    }

    .comp-desc {
      font-size: 0.79rem;
      color: var(--text-secondary);
      line-height: 1.58;
      text-align: justify;
    }

    .pin-3d.hole-pin {
      border-color: rgba(52, 211, 153, 0.55);
      color: #6ee7b7;
    }

    #view2DContainer {
      width: 100%;
      height: 100%;
      display: none;
      align-items: center;
      justify-content: center;
      padding: 12px;
    }

    #collimatorSvg {
      width: 100%;
      max-width: 680px;
      height: auto;
      max-height: 475px;
      user-select: none;
    }

    .stage-tools-overlay {
      position: absolute;
      bottom: 10px;
      left: 12px;
      right: 12px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      pointer-events: none;
      gap: 8px;
      z-index: 6;
    }

    .stage-hint {
      font-size: 0.72rem;
      color: var(--text-muted);
      background: rgba(10, 15, 29, 0.82);
      border: 1px solid var(--border);
      padding: 4px 9px;
      border-radius: 7px;
      backdrop-filter: blur(4px);
    }

    .stage-actions {
      display: flex;
      gap: 6px;
      pointer-events: auto;
    }

    .mini-tool-btn {
      background: rgba(22, 31, 51, 0.92);
      color: var(--text-secondary);
      border: 1px solid var(--border);
      border-radius: 7px;
      padding: 4px 9px;
      font-size: 0.73rem;
      font-weight: 600;
      cursor: pointer;
    }

    .mini-tool-btn:hover {
      border-color: var(--blue);
      color: var(--text-primary);
    }

    .stage-footer {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      padding: 8px 14px;
      border-top: 1px solid var(--border);
      font-size: 0.73rem;
      color: var(--text-muted);
      background: var(--bg-surface);
    }

    .legend-list {
      display: flex;
      flex-wrap: wrap;
      gap: 11px;
    }

    .legend-chip {
      display: inline-flex;
      align-items: center;
      gap: 5px;
    }

    .swatch {
      width: 10px;
      height: 10px;
      border-radius: 2px;
      display: inline-block;
    }

    /* ==================== RIGHT: CLEAN STREAMLINED CONSOLE ==================== */
    .console-col {
      display: flex;
      flex-direction: column;
      gap: 12px;
    }

    .panel {
      background: var(--bg-surface);
      border: 1px solid var(--border);
      border-radius: 15px;
      padding: 14px 15px;
    }

    .panel-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      margin-bottom: 11px;
    }

    .panel-label {
      font-size: 0.75rem;
      font-weight: 700;
      text-transform: uppercase;
      letter-spacing: 0.05em;
      color: var(--text-muted);
    }

    .axes-stack {
      display: flex;
      flex-direction: column;
      gap: 11px;
    }

    .axis-block {
      background: var(--bg-card);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 12px 13px;
      display: flex;
      flex-direction: column;
      gap: 9px;
    }

    .axis-top {
      display: flex;
      align-items: baseline;
      justify-content: space-between;
      gap: 8px;
    }

    .axis-name {
      font-size: 0.85rem;
      font-weight: 700;
      color: var(--text-primary);
    }

    .axis-name small {
      font-weight: 500;
      color: var(--text-muted);
      font-size: 0.73rem;
      margin-left: 4px;
    }

    .axis-readout {
      display: flex;
      align-items: baseline;
      gap: 8px;
    }

    .deg-number {
      font-family: var(--font-mono);
      font-size: 1.6rem;
      font-weight: 700;
      line-height: 1;
      color: var(--blue);
    }

    .deg-number.vert {
      color: var(--emerald);
    }

    .mm-sub {
      font-family: var(--font-mono);
      font-size: 0.74rem;
      color: var(--text-muted);
    }

    .pot-inline {
      display: grid;
      grid-template-columns: 46px 1fr;
      gap: 11px;
      align-items: center;
    }

    .mini-knob {
      width: 46px;
      height: 46px;
      border-radius: 50%;
      background: radial-gradient(circle at 35% 30%, #2d3c56, #0d1424 78%);
      border: 1.5px solid var(--border-hover);
      position: relative;
      cursor: ns-resize;
      touch-action: none;
    }

    .mini-knob:hover {
      border-color: var(--blue);
    }

    .mini-knob-needle {
      position: absolute;
      inset: 0;
      transform: rotate(-135deg);
    }

    .mini-knob-needle::after {
      content: '';
      position: absolute;
      top: 5px;
      left: 50%;
      transform: translateX(-50%);
      width: 3px;
      height: 11px;
      border-radius: 2px;
      background: var(--blue);
    }

    .mini-knob.vert .mini-knob-needle::after {
      background: var(--emerald);
    }

    .slider-wrap {
      display: flex;
      flex-direction: column;
      gap: 6px;
    }

    input[type="range"].clean-slider {
      -webkit-appearance: none;
      appearance: none;
      width: 100%;
      height: 8px;
      background: var(--bg-elevated);
      border-radius: 999px;
      cursor: pointer;
    }

    input[type="range"].clean-slider::-webkit-slider-thumb {
      -webkit-appearance: none;
      appearance: none;
      width: 19px;
      height: 19px;
      border-radius: 50%;
      background: var(--blue);
      border: 2px solid #fff;
      box-shadow: 0 1px 6px rgba(0, 0, 0, 0.45);
      cursor: pointer;
    }

    input[type="range"].clean-slider.vert::-webkit-slider-thumb {
      background: var(--emerald);
    }

    .servo-meta-line {
      display: flex;
      justify-content: space-between;
      font-family: var(--font-mono);
      font-size: 0.7rem;
      color: var(--text-muted);
    }

    .servo-meta-line strong {
      color: var(--text-secondary);
      font-weight: 600;
    }

    .servo-meta-line .inv-val {
      color: var(--blue);
    }

    .quick-bar {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      margin-top: 11px;
      padding-top: 11px;
      border-top: 1px solid var(--border);
      flex-wrap: wrap;
    }

    .preset-pills {
      display: flex;
      gap: 5px;
    }

    .p-pill {
      background: var(--bg-card);
      border: 1px solid var(--border);
      color: var(--text-secondary);
      border-radius: 7px;
      padding: 4px 9px;
      font-family: var(--font-mono);
      font-size: 0.73rem;
      font-weight: 600;
      cursor: pointer;
      transition: all 140ms ease;
    }

    .p-pill:hover {
      border-color: var(--blue);
      color: var(--text-primary);
    }

    .chk-inline {
      display: inline-flex;
      align-items: center;
      gap: 6px;
      font-size: 0.76rem;
      color: var(--text-secondary);
      cursor: pointer;
      user-select: none;
    }

    .chk-inline input {
      width: 15px;
      height: 15px;
      accent-color: var(--blue);
      cursor: pointer;
    }

    .led-btn {
      width: 100%;
      min-height: 46px;
      border-radius: 11px;
      border: 1px solid var(--border-hover);
      background: var(--bg-card);
      color: var(--text-primary);
      font-size: 0.86rem;
      font-weight: 700;
      cursor: pointer;
      display: inline-flex;
      align-items: center;
      justify-content: center;
      gap: 9px;
      transition: all 160ms ease;
    }

    .led-btn:hover {
      border-color: #ffffff;
    }

    .led-btn.on {
      background: linear-gradient(180deg, #ffffff, #dbeafe);
      color: #0f172a;
      border-color: #ffffff;
      box-shadow: 0 0 20px rgba(255, 255, 255, 0.42);
    }

    details.adv-panel {
      background: var(--bg-surface);
      border: 1px solid var(--border);
      border-radius: 14px;
      overflow: hidden;
    }

    details.adv-panel summary {
      list-style: none;
      padding: 11px 15px;
      font-size: 0.79rem;
      font-weight: 600;
      color: var(--text-secondary);
      cursor: pointer;
      display: flex;
      align-items: center;
      justify-content: space-between;
      user-select: none;
    }

    details.adv-panel summary::-webkit-details-marker {
      display: none;
    }

    .adv-body {
      padding: 12px 15px 14px;
      border-top: 1px solid var(--border);
      display: flex;
      flex-direction: column;
      gap: 10px;
      font-size: 0.75rem;
      color: var(--text-muted);
    }

    .field-line {
      display: flex;
      align-items: center;
      gap: 7px;
    }

    .field-line label {
      min-width: 92px;
      color: var(--text-secondary);
    }

    .field-line input, .field-line select {
      flex: 1;
      background: var(--bg-page);
      border: 1px solid var(--border);
      color: var(--text-primary);
      padding: 5px 9px;
      border-radius: 7px;
      font-size: 0.74rem;
      font-family: var(--font-mono);
    }

    .action-btn {
      background: var(--bg-elevated);
      color: var(--text-primary);
      border: 1px solid var(--border-hover);
      padding: 5px 10px;
      border-radius: 7px;
      font-size: 0.74rem;
      font-weight: 600;
      cursor: pointer;
      white-space: nowrap;
    }

    .action-btn:hover {
      border-color: var(--blue);
      color: var(--blue);
    }

    .mini-log {
      background: var(--bg-page);
      border: 1px solid var(--border);
      border-radius: 8px;
      padding: 7px 9px;
      font-family: var(--font-mono);
      font-size: 0.7rem;
      height: 66px;
      overflow-y: auto;
      display: flex;
      flex-direction: column;
      gap: 2px;
    }

    .order-box {
      background: rgba(22, 31, 51, 0.7);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 9px 12px;
      font-size: 0.74rem;
      color: var(--text-secondary);
      line-height: 1.5;
    }

    .order-box code {
      font-family: var(--font-mono);
      color: var(--blue);
    }

    .topbar-actions {
      display: flex;
      align-items: center;
      gap: 8px;
      flex-wrap: wrap;
    }

    .qr-btn {
      display: inline-flex;
      align-items: center;
      gap: 6px;
      padding: 6px 12px;
      border-radius: 999px;
      font-size: 0.76rem;
      font-weight: 700;
      background: linear-gradient(135deg, rgba(2, 132, 199, 0.22), rgba(37, 99, 235, 0.22));
      border: 1px solid rgba(56, 189, 248, 0.48);
      color: #7dd3fc;
      cursor: pointer;
      transition: all 150ms ease;
    }

    .qr-btn:hover {
      background: rgba(56, 189, 248, 0.24);
      color: #fff;
    }

    /* MODAL MULTI-DEVICE & QR CODE HP */
    .modal-backdrop {
      position: fixed;
      inset: 0;
      background: rgba(5, 10, 20, 0.76);
      backdrop-filter: blur(5px);
      display: none;
      align-items: center;
      justify-content: center;
      padding: 16px;
      z-index: 60;
    }

    .modal-backdrop.open {
      display: flex;
    }

    .modal-card {
      width: 100%;
      max-width: 460px;
      background: var(--bg-surface);
      border: 1px solid var(--border-hover);
      border-radius: 16px;
      padding: 18px;
      display: flex;
      flex-direction: column;
      gap: 13px;
      box-shadow: 0 20px 50px rgba(0, 0, 0, 0.6);
    }

    .modal-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
    }

    .modal-head h2 {
      font-size: 0.96rem;
      font-weight: 700;
    }

    .close-btn {
      background: var(--bg-card);
      border: 1px solid var(--border);
      color: var(--text-secondary);
      width: 30px;
      height: 30px;
      border-radius: 8px;
      cursor: pointer;
      font-weight: 700;
    }

    .qr-box-wrap {
      display: flex;
      align-items: center;
      gap: 14px;
      background: var(--bg-card);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 12px;
    }

    #qrCanvasBox {
      width: 118px;
      height: 118px;
      background: #ffffff;
      padding: 7px;
      border-radius: 10px;
      display: grid;
      place-items: center;
      flex-shrink: 0;
    }

    #qrCanvasBox img, #qrCanvasBox canvas {
      max-width: 100%;
      height: auto;
      display: block;
    }

    .qr-info {
      display: flex;
      flex-direction: column;
      gap: 6px;
      font-size: 0.76rem;
      color: var(--text-secondary);
    }

    .url-copy-group {
      display: flex;
      flex-direction: column;
      gap: 8px;
    }

    .url-item {
      display: flex;
      flex-direction: column;
      gap: 4px;
    }

    .url-item span {
      font-size: 0.72rem;
      color: var(--text-muted);
      font-weight: 600;
    }

    .url-copy-row {
      display: flex;
      gap: 6px;
    }

    .url-copy-row input {
      flex: 1;
      background: var(--bg-page);
      border: 1px solid var(--border);
      color: var(--blue);
      padding: 6px 9px;
      border-radius: 7px;
      font-family: var(--font-mono);
      font-size: 0.73rem;
    }

    .device-pills-row {
      display: flex;
      flex-wrap: wrap;
      gap: 6px;
      align-items: center;
      font-size: 0.73rem;
      color: var(--text-muted);
      padding-top: 4px;
      border-top: 1px solid var(--border);
    }

    .dev-tag {
      background: var(--emerald-soft);
      border: 1px solid rgba(52, 211, 153, 0.35);
      color: #6ee7b7;
      padding: 2px 8px;
      border-radius: 999px;
      font-size: 0.71rem;
      font-weight: 600;
    }

    @media (max-width: 960px) {
      .main-grid {
        grid-template-columns: 1fr;
      }
      .stage-card {
        min-height: 360px;
      }
    }

    @media (max-width: 560px) {
      .workspace {
        padding: 10px;
        gap: 10px;
      }
      .stage-card {
        min-height: 310px;
      }
      .qr-box-wrap {
        flex-direction: column;
        text-align: center;
      }
    }
  </style>
</head>
<body>
  <div class="workspace">
    <header class="topbar">
      <div class="brand">
        <div class="brand-icon" aria-hidden="true">
          <svg width="19" height="19" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1">
            <rect x="3" y="3" width="18" height="18" rx="3" />
            <line x1="12" y1="3" x2="12" y2="21" />
            <line x1="3" y1="12" x2="21" y2="12" />
            <circle cx="12" cy="12" r="3" />
          </svg>
        </div>
        <div class="brand-text">
          <h1>Kolimator X-Ray ESP32</h1>
          <span>LED Putih / Senter Sorot Langsung · Urutan Servo Berjarak 1 (Atas) → 2 (Kanan) → 3 (Kiri) → 4 (Bawah)</span>
        </div>
      </div>

      <div class="topbar-actions">
        <button type="button" class="qr-btn" id="btnOpenMultiModal">
          <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" aria-hidden="true">
            <circle cx="18" cy="5" r="3" />
            <circle cx="6" cy="12" r="3" />
            <circle cx="18" cy="19" r="3" />
            <line x1="8.59" y1="13.51" x2="15.42" y2="17.49" />
            <line x1="15.41" y1="6.51" x2="8.59" y2="10.49" />
          </svg>
          <span id="txtMultiBtn">Bagikan Link</span>
        </button>

        <button type="button" class="conn-chip standby" id="btnConnBadge">
          <span class="dot"></span>
          <span id="connText">Online 24/7 · Cloud Sync</span>
        </button>
      </div>
    </header>

    <main class="main-grid">
      <!-- ==================== KIRI: VISUALISASI BALOK 3D & SKEMA URUTAN 1-2-3-4 ==================== -->
      <section class="stage-card" aria-label="Visualisasi Kolimator X-Ray">
        <div class="stage-header">
          <div class="segmented-tabs" role="tablist">
            <button type="button" class="seg-btn active" id="tab3D" role="tab" aria-selected="true">
              3D Balok Sorot (1-2-3-4)
            </button>
            <button type="button" class="seg-btn" id="tab2D" role="tab" aria-selected="false">
              Skema &amp; Lubang
            </button>
            <button type="button" class="seg-btn" id="tabComp" role="tab" aria-selected="false">
              Deskripsi Komponen
            </button>
          </div>

          <div class="aperture-pill">
            <span class="beam-dot" id="beamDot"></span>
            <span id="apertureLabel">100 × 100 mm</span>
          </div>
        </div>

        <div class="stage-viewport">
          <!-- 1. TAMPILAN 3D BALOK: LED LANGSUNG DI DALAM -> [1 ATAS] -> [2 KANAN] -> [3 KIRI] -> [4 BAWAH] -> LUBANG -->
          <div id="view3DContainer"></div>

          <!-- 2. SKEMA SUSUNAN BERJARAK (ATAS) + TAMPAK LUBANG KOLIMATOR (BAWAH) -->
          <div id="view2DContainer">
            <svg id="collimatorSvg" viewBox="0 0 720 490" xmlns="http://www.w3.org/2000/svg" role="img" aria-label="Skema Urutan Servo 1-2-3-4 dari LED ke Lubang Kolimator">
              <defs>
                <pattern id="cardH" width="10" height="10" patternUnits="userSpaceOnUse">
                  <rect width="10" height="10" fill="#c79b6b" />
                  <line x1="0" y1="4" x2="10" y2="4" stroke="#ad7e4b" stroke-width="1" />
                </pattern>
                <pattern id="cardV" width="10" height="10" patternUnits="userSpaceOnUse">
                  <rect width="10" height="10" fill="#b78958" />
                  <line x1="4" y1="0" x2="4" y2="10" stroke="#9b6e3f" stroke-width="1" />
                </pattern>
                <radialGradient id="beamGlow2D" cx="50%" cy="50%" r="55%">
                  <stop offset="0%" stop-color="#ffffff" stop-opacity="0.98" />
                  <stop offset="65%" stop-color="#e0f2fe" stop-opacity="0.86" />
                  <stop offset="100%" stop-color="#7dd3fc" stop-opacity="0.45" />
                </radialGradient>
                <clipPath id="holeClip2D">
                  <rect x="446" y="138" width="224" height="224" rx="6" />
                </clipPath>
              </defs>

              <!-- BAGIAN KIRI SVG: POTONGAN MEMANJANG BALOK (URUTAN BERJARAK DARI LED -> 1 -> 2 -> 3 -> 4 -> LUBANG) -->
              <text x="210" y="28" text-anchor="middle" fill="#94a3b8" font-family="Fira Code, monospace" font-size="11" font-weight="600">
                SUSUNAN BERJARAK DI DALAM BALOK (KIRI → KANAN)
              </text>

              <!-- Dinding Balok Memanjang -->
              <rect x="24" y="54" width="372" height="392" rx="12" fill="#0d1526" stroke="#334155" stroke-width="2" />
              <!-- Lubang Keluar di Dinding Kanan Balok -->
              <line x1="396" y1="155" x2="396" y2="345" stroke="#0d1526" stroke-width="5" />
              <text x="388" y="145" text-anchor="end" fill="#6ee7b7" font-family="Fira Code, monospace" font-size="9.5" font-weight="700">LUBANG →</text>

              <!-- Sorot Cahaya Putih Langsung dari LED Senter di Dalam (Kiri ke Kanan) -->
              <polygon id="svgSideBeam" points="86,230 396,162 396,338 86,270" fill="#f8fafc" opacity="0.06" />

              <!-- LED Putih / Senter Langsung di Dalam (Tanpa Cermin) -->
              <g transform="translate(38, 208)">
                <rect x="0" y="8" width="22" height="68" rx="4" fill="#475569" />
                <rect x="22" y="16" width="16" height="52" rx="3" fill="#94a3b8" />
                <ellipse id="svgLedDirect" cx="41" cy="42" rx="7" ry="22" fill="#475569" stroke="#94a3b8" stroke-width="1.5" />
                <text x="22" y="-4" text-anchor="middle" fill="#f8fafc" font-family="Fira Code, monospace" font-size="9.5" font-weight="700">LED PUTIH</text>
              </g>

              <!-- STASIUN 1: DEPAN LED PAS -> SERVO 1 & KARDUS ATAS (Menutup Atas ke Bawah) -->
              <g transform="translate(122, 66)">
                <rect x="-14" y="0" width="44" height="24" rx="4" fill="#1d4ed8" stroke="#60a5fa" stroke-width="1.3" />
                <text x="8" y="15" text-anchor="middle" fill="#fff" font-family="Fira Code, monospace" font-size="9" font-weight="700">1·ATAS</text>
                <rect id="sideCard1" x="4" y="24" width="8" height="92" fill="url(#cardV)" stroke="#78502b" stroke-width="1.2" />
              </g>

              <!-- STASIUN 2: DEKAT ATAS -> SERVO 2 & KARDUS SAMPING KANAN -->
              <g transform="translate(194, 96)">
                <rect x="-18" y="0" width="52" height="24" rx="4" fill="#1e3a8a" stroke="#38bdf8" stroke-width="1.4" />
                <text x="8" y="15" text-anchor="middle" fill="#bae6fd" font-family="Fira Code, monospace" font-size="9" font-weight="700">2·KANAN</text>
                <rect id="sideCard2" x="4" y="58" width="8" height="105" fill="url(#cardH)" stroke="#78502b" stroke-width="1.2" opacity="0.88" />
              </g>

              <!-- STASIUN 3: BERJARAK -> SERVO 3 & KARDUS SAMPING KIRI -->
              <g transform="translate(266, 376)">
                <rect x="-16" y="0" width="48" height="24" rx="4" fill="#1d4ed8" stroke="#60a5fa" stroke-width="1.3" />
                <text x="8" y="15" text-anchor="middle" fill="#fff" font-family="Fira Code, monospace" font-size="9" font-weight="700">3·KIRI</text>
                <rect id="sideCard3" x="4" y="-128" width="8" height="105" fill="url(#cardH)" stroke="#78502b" stroke-width="1.2" opacity="0.88" />
              </g>

              <!-- STASIUN 4: TERAKHIR DEKAT LUBANG -> SERVO 4 & KARDUS BAWAH (Menutup Bawah ke Atas) -->
              <g transform="translate(338, 410)">
                <rect x="-18" y="0" width="52" height="24" rx="4" fill="#1e3a8a" stroke="#38bdf8" stroke-width="1.4" />
                <text x="8" y="15" text-anchor="middle" fill="#bae6fd" font-family="Fira Code, monospace" font-size="9" font-weight="700">4·BAWAH</text>
                <rect id="sideCard4" x="4" y="-92" width="8" height="92" fill="url(#cardV)" stroke="#78502b" stroke-width="1.2" />
              </g>

              <!-- Keterangan Jarak Antar Servo -->
              <text x="210" y="468" text-anchor="middle" fill="#8896ab" font-family="Fira Code, monospace" font-size="9.5">
                Urutan Berjarak: LED → [1: Atas] → [2: Kanan] → [3: Kiri] → [4: Bawah] → Lubang
              </text>

              <!-- BAGIAN KANAN SVG: TAMPAK DEPAN LUBANG KELUAR KOLIMATOR -->
              <text x="558" y="28" text-anchor="middle" fill="#94a3b8" font-family="Fira Code, monospace" font-size="11" font-weight="600">
                HASIL BUKAAN DI LUBANG KOLIMATOR
              </text>

              <rect x="432" y="124" width="252" height="252" rx="12" fill="#162033" stroke="#3b4d6b" stroke-width="2" />
              <g clip-path="url(#holeClip2D)">
                <rect x="446" y="138" width="224" height="224" fill="#090e1a" />
                <rect id="svgBeam" x="446" y="138" width="224" height="224" fill="url(#beamGlow2D)" opacity="0.06" />

                <line x1="446" y1="250" x2="670" y2="250" stroke="#38bdf8" stroke-width="1" stroke-dasharray="4,4" opacity="0.6" />
                <line x1="558" y1="138" x2="558" y2="362" stroke="#38bdf8" stroke-width="1" stroke-dasharray="4,4" opacity="0.6" />

                <!-- 1: Atas, 2: Kanan, 3: Kiri, 4: Bawah -->
                <rect id="shTop" x="446" y="26" width="224" height="112" fill="url(#cardV)" stroke="#6e4723" stroke-width="1.6" />
                <rect id="shRight" x="670" y="138" width="112" height="224" fill="url(#cardH)" stroke="#78502b" stroke-width="1.6" />
                <rect id="shLeft" x="334" y="138" width="112" height="224" fill="url(#cardH)" stroke="#78502b" stroke-width="1.6" />
                <rect id="shBottom" x="446" y="362" width="224" height="112" fill="url(#cardV)" stroke="#6e4723" stroke-width="1.6" />

                <rect id="svgApertureRect" x="446" y="138" width="224" height="224" fill="none" stroke="#ffffff" stroke-width="1.5" stroke-dasharray="4,3" />
              </g>

              <text id="svgHoleSummary" x="558" y="404" text-anchor="middle" fill="#cbd5e1" font-family="Fira Code, monospace" font-size="10.5">
                Lapang: 100 × 100 mm
              </text>
            </svg>
          </div>

          <!-- 3. DESKRIPSI KOMPONEN ALAT DENGAN FOTO FISIK ASLI (GAMBAR ASLI -> TABEL -> PENJELASAN) -->
          <div id="viewCompContainer" aria-label="Deskripsi Komponen Fisik Asli Prototipe Kolimator">
            <!-- 1. ESP32 -->
            <article class="comp-card">
              <h3>1. Mikrokontroler ESP32 (ESP32 DevKit / ESP-WROOM-32)</h3>
              <figure class="comp-fig">
                <img src="images/real_esp32.jpg" alt="Foto Asli Modul Mikrokontroler ESP32 DevKit" loading="lazy" />
                <figcaption>Gambar 1. Bentuk Fisik Asli Modul Mikrokontroler ESP32</figcaption>
              </figure>
              <table class="comp-table">
                <tr><th>Prosesor &amp; Memori</th><td>Xtensa Dual-Core 32-bit LX6 (240 MHz) · 520 KB SRAM · 4 MB Flash</td></tr>
                <tr><th>Tegangan &amp; Pin ADC1</th><td>Logika 3,3 V DC · ADC 12-Bit (0–4095) pada GPIO 34 &amp; GPIO 35</td></tr>
                <tr><th>Alokasi Pin Aktuator</th><td>GPIO 21 (#1 Atas), GPIO 19 (#2 Kanan), GPIO 18 (#3 Kiri), GPIO 22 (#4 Bawah), GPIO 26 (LED Putih)</td></tr>
                <tr><th>Konektivitas</th><td>Wi-Fi 2,4 GHz (WebServer Lokal &amp; Sinkronisasi Multi-Device HP/Laptop)</td></tr>
              </table>
              <p class="comp-desc">
                Mikrokontroler ESP32 berperan sebagai pusat kendali utama prototipe kolimator X-Ray. ESP32 membaca tegangan analog dari dua potensiometer pada kanal ADC1 12-bit (tetap aktif saat Wi-Fi menyala), menghitung sudut penutupan 0°–90° beserta inversi pasangan servo, membangkitkan empat sinyal PWM 50 Hz, dan menghubungkan alat ke antarmuka website di HP maupun laptop.
              </p>
            </article>

            <!-- 2. Lampu LED Putih / Senter -->
            <article class="comp-card">
              <h3>2. Lampu LED Putih / Lampu LED Senter (Indikator Lapang Penyinaran)</h3>
              <figure class="comp-fig">
                <img src="images/real_led_putih_senter.jpg" alt="Foto Asli Lampu LED Putih dan Lampu LED Senter" loading="lazy" />
                <figcaption>Gambar 2. Bentuk Fisik Asli Lampu LED Putih (Kiri) dan Lampu LED Senter Reflektor (Kanan)</figcaption>
              </figure>
              <table class="comp-table">
                <tr><th>Jenis Sumber Cahaya</th><td>Lampu LED Putih Terang / Reflektor LED Senter (Cool White 6000K–6500K)</td></tr>
                <tr><th>Posisi Pemasangan</th><td>Dipasang langsung di bagian dalam kiri box, menyorot lurus ke lubang tanpa cermin 45°</td></tr>
                <tr><th>Pin Kontrol ESP32</th><td>Output GPIO 26 &amp; Tombol Uji Fisik GPIO 32 / Sakelar Website</td></tr>
              </table>
              <p class="comp-desc">
                Lampu LED putih atau modul LED senter berfungsi memproyeksikan berkas cahaya putih terarah sebagai penunjuk visual luas lapang penyinaran sinar-X (light localizer) sebelum eksposi. Pemasangan sorot langsung dari bagian dalam box menuju deretan daun kardus menghasilkan batas bayangan kolimasi yang tajam pada bidang objek.
              </p>
            </article>

            <!-- 3. Motor Servo -->
            <article class="comp-card">
              <h3>3. Motor Servo 180° (4 Unit Menghadap Kanan · Urutan 1–2–3–4)</h3>
              <figure class="comp-fig">
                <img src="images/real_servo.jpg" alt="Foto Asli Motor Servo TowerPro SG90 180 Derajat" loading="lazy" />
                <figcaption>Gambar 3. Bentuk Fisik Asli Aktuator Motor Servo 180° beserta Tuas Horn dan Kabel PWM</figcaption>
              </figure>
              <table class="comp-table">
                <tr><th>Sinyal Kontrol &amp; Daya</th><td>PWM 50 Hz (544 µs – 2400 µs) · Tegangan Suplai 5,0 V DC</td></tr>
                <tr><th>Rentang Sudut Kerja</th><td>0° (Buka Penuh) s.d. 90° (Tutup Penuh) · Seluruh Bodi Menghadap Kanan (→)</td></tr>
                <tr><th>Urutan Berjarak 1–2–3–4</th><td>#1 Atas (Sesuai), #2 Kanan (Dibalik), #3 Kiri (Sesuai), #4 Bawah (Dibalik)</td></tr>
              </table>
              <p class="comp-desc">
                Empat unit motor servo menggerakkan keempat daun penutup kardus. Karena keempat servo dipasang seragam menghadap ke kanan, setiap pasangan sumbu menggunakan kombinasi gerak sesuai arah (0°→90°) dan gerak dibalik (90°→0°), serta dipasang berjarak dari depan LED hingga lubang keluar agar tuas tidak saling bertabrakan.
              </p>
            </article>

            <!-- 4. Kardus Daun Penutup (Shutter) -->
            <article class="comp-card">
              <h3>4. Kardus Tebal (4 Daun Penutup / Shutter Kolimator Otomatis)</h3>
              <figure class="comp-fig">
                <img src="images/real_kardus.jpg" alt="Foto Asli Material Kardus Bergelombang" loading="lazy" />
                <figcaption>Gambar 4. Bentuk Fisik Asli Material Kardus Bergelombang untuk Daun Penutup (Shutter)</figcaption>
              </figure>
              <table class="comp-table">
                <tr><th>Material Bilah</th><td>Kardus Bergelombang Tebal (Corrugated Kraft Cardboard) Kedap Cahaya</td></tr>
                <tr><th>Jumlah &amp; Konfigurasi</th><td>4 Daun Penutup (Atas, Samping Kanan, Samping Kiri, dan Bawah)</td></tr>
                <tr><th>Fungsi pada Kolimator</th><td>Memblokir cahaya LED putih di luar bukaan untuk menyimulasikan bilah kolimator X-Ray</td></tr>
              </table>
              <p class="comp-desc">
                Lembaran kardus bergelombang digunakan sebagai material keempat daun penutup otomatis karena sifatnya yang kedap cahaya tampak (opaque), ringan bagi torsi motor servo, serta mudah dipotong presisi membentuk bukaan lapang penyinaran persegi.
              </p>
            </article>

            <!-- 5. Box Rangka Utama -->
            <article class="comp-card">
              <h3>5. Box / Kotak Rangka Utama Kolimator</h3>
              <figure class="comp-fig">
                <img src="images/real_box.jpg" alt="Foto Asli Box Rangka Utama Kolimator" loading="lazy" />
                <figcaption>Gambar 5. Bentuk Fisik Asli Box Balok Rangka Utama Rumah Kolimator</figcaption>
              </figure>
              <table class="comp-table">
                <tr><th>Bentuk Konstruksi</th><td>Box Balok Memanjang Horizontal dengan Lubang Persegi Keluar di Sisi Samping Kanan</td></tr>
                <tr><th>Fungsi Mekanis &amp; Optik</th><td>Rumah dudukan lampu LED putih/senter, 4 motor servo berjarak 1–2–3–4, dan peredam cahaya liar</td></tr>
              </table>
              <p class="comp-desc">
                Box berbentuk balok berfungsi sebagai rumah pelindung (enclosure) yang menyatukan dudukan lampu LED putih di sisi dalam, ruang lintasan keempat daun kardus berjarak 1–2–3–4, serta lubang bukaan (aperture) keluarnya sorot berkas cahaya ke arah samping.
              </p>
            </article>

            <!-- 6. Potensiometer & 7. Step-Down -->
            <article class="comp-card">
              <h3>6. Potensiometer Putar Analog (B10K) &amp; Modul Step-Down Buck Converter 5V</h3>
              <figure class="comp-fig" style="flex-direction:row;justify-content:center;flex-wrap:wrap;gap:12px">
                <img src="images/real_potensiometer.jpg" alt="Foto Asli Potensiometer Putar 3 Pin" style="max-width:155px" loading="lazy" />
                <img src="images/real_stepdown.jpg" alt="Foto Asli Modul Step-Down LM2596" style="max-width:175px" loading="lazy" />
                <figcaption style="width:100%;text-align:center">Gambar 6. Bentuk Fisik Asli Potensiometer Putar (Kiri) dan Modul Step-Down LM2596 (Kanan)</figcaption>
              </figure>
              <table class="comp-table">
                <tr><th>Potensiometer Fisik</th><td>2× Potensiometer Putar Linear 10 kΩ (3,3 V — GPIO 35 Atas-Bawah &amp; GPIO 34 Kanan-Kiri)</td></tr>
                <tr><th>Modul Catu Daya</th><td>Step-Down DC-DC Buck Converter (LM2596) penurun tegangan Adaptor 12 V menjadi 5,0 V</td></tr>
              </table>
              <p class="comp-desc">
                Dua potensiometer putar berfungsi mengatur bukaan sumbu kolimator secara manual di alat fisik yang tersinkron dua arah dengan potensiometer virtual di website, sedangkan modul step-down 5,0 V menjaga kestabilan suplai arus keempat motor servo agar ESP32 tidak mengalami penurunan tegangan (reset).
              </p>
            </article>
          </div>

          <!-- OVERLAY KONTROL 3D -->
          <div class="stage-tools-overlay" id="overlay3DTools">
            <span class="stage-hint">Seret: Putar · Scroll: Zoom · LED Langsung di Dalam → 1 → 2 → 3 → 4 → Lubang</span>
            <div class="stage-actions">
              <button type="button" class="mini-tool-btn" id="btnToggleLabels">Label: ON</button>
              <button type="button" class="mini-tool-btn" id="btnToggleCover">Casing Transparan</button>
              <button type="button" class="mini-tool-btn" id="btnReset3DCam">Reset Kamera</button>
            </div>
          </div>
        </div>

        <div class="stage-footer">
          <div class="legend-list">
            <span class="legend-chip"><span class="swatch" style="background:#ffffff;border:1px solid #94a3b8"></span> LED Putih / Senter (Sorot Langsung)</span>
            <span class="legend-chip"><span class="swatch" style="background:#c79b6b"></span> 1: Atas · 2: Kanan · 3: Kiri · 4: Bawah</span>
            <span class="legend-chip"><span class="swatch" style="background:#f8fafc"></span> Sesuai</span>
            <span class="legend-chip"><span class="swatch" style="background:#38bdf8"></span> Dibalik</span>
          </div>
          <span id="sourceFooterText" style="font-family:var(--font-mono)">Input: WEB</span>
        </div>
      </section>

      <!-- ==================== KANAN: KONTROL DERAJAT 0°-90° & LED ==================== -->
      <aside class="console-col" aria-label="Kontrol Kolimator">
        <div class="panel">
          <div class="panel-head">
            <span class="panel-label">Penutupan &amp; Potensiometer (0° – 90°)</span>
            <span id="areaOpenBadge" style="font-family:var(--font-mono);font-size:0.74rem;color:var(--text-muted)">Bukaan 100%</span>
          </div>

          <div class="axes-stack">
            <!-- PASANGAN ATAS (#1) & BAWAH (#4) -->
            <div class="axis-block">
              <div class="axis-top">
                <span class="axis-name">Atas &amp; Bawah <small>(Servo #1 Depan LED &amp; #4 Dekat Lubang)</small></span>
                <div class="axis-readout">
                  <span class="mm-sub" id="txtMmV">100 mm</span>
                  <span class="deg-number vert" id="txtDegV">0°</span>
                </div>
              </div>

              <div class="pot-inline">
                <div class="mini-knob vert" id="knobV" tabindex="0" role="slider" aria-label="Knop Potensiometer Atas Bawah" aria-valuemin="0" aria-valuemax="90" aria-valuenow="0">
                  <div class="mini-knob-needle" id="needleV"></div>
                </div>
                <div class="slider-wrap">
                  <input type="range" id="sliderV" class="clean-slider vert" min="0" max="90" step="1" value="0" aria-label="Slider Derajat Atas dan Bawah" />
                  <div class="servo-meta-line">
                    <span>#1 Atas (Sesuai →): <strong id="valV1">0°</strong></span>
                    <span>#4 Bawah (Dibalik →): <strong class="inv-val" id="valV2">90°</strong></span>
                  </div>
                </div>
              </div>
            </div>

            <!-- PASANGAN SAMPING KANAN (#2) & KIRI (#3) -->
            <div class="axis-block">
              <div class="axis-top">
                <span class="axis-name">Kanan &amp; Kiri <small>(Servo #2 Dekat Atas &amp; #3 Samping Kiri)</small></span>
                <div class="axis-readout">
                  <span class="mm-sub" id="txtMmH">100 mm</span>
                  <span class="deg-number" id="txtDegH">0°</span>
                </div>
              </div>

              <div class="pot-inline">
                <div class="mini-knob" id="knobH" tabindex="0" role="slider" aria-label="Knop Potensiometer Kanan Kiri" aria-valuemin="0" aria-valuemax="90" aria-valuenow="0">
                  <div class="mini-knob-needle" id="needleH"></div>
                </div>
                <div class="slider-wrap">
                  <input type="range" id="sliderH" class="clean-slider" min="0" max="90" step="1" value="0" aria-label="Slider Derajat Kanan dan Kiri" />
                  <div class="servo-meta-line">
                    <span>#2 Kanan (Dibalik →): <strong class="inv-val" id="valH2">90°</strong></span>
                    <span>#3 Kiri (Sesuai →): <strong id="valH1">0°</strong></span>
                  </div>
                </div>
              </div>
            </div>
          </div>

          <div class="quick-bar">
            <div class="preset-pills">
              <button type="button" class="p-pill" data-deg="0">0° Buka</button>
              <button type="button" class="p-pill" data-deg="30">30°</button>
              <button type="button" class="p-pill" data-deg="45">45°</button>
              <button type="button" class="p-pill" data-deg="65">65°</button>
              <button type="button" class="p-pill" data-deg="90">90° Tutup</button>
            </div>

            <label class="chk-inline">
              <input type="checkbox" id="chkLockHV" />
              <span>Simetris</span>
            </label>
          </div>
        </div>

        <!-- RINGKASAN URUTAN MEKANIK 1-2-3-4 -->
        <div class="order-box">
          <strong>Urutan Posisi dari LED ke Lubang:</strong><br />
          <code>1</code> Atas (depan LED) → <code>2</code> Kanan (samping dekat atas) → <code>3</code> Kiri (samping kiri) → <code>4</code> Bawah (dekat lubang keluar).
        </div>

        <!-- SAKELAR LED PUTIH / SENTER -->
        <div class="panel">
          <div class="panel-head" style="margin-bottom:9px">
            <span class="panel-label">Lampu LED Putih / Senter (Pin 26)</span>
            <label class="chk-inline" style="font-size:0.73rem">
              <input type="checkbox" id="chkAuto30s" />
              <span id="txtTimerLed">Auto 30s</span>
            </label>
          </div>

          <button type="button" class="led-btn" id="btnLed" aria-pressed="false">
            <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" aria-hidden="true">
              <circle cx="12" cy="12" r="4.5" />
              <path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M4.93 19.07l1.41-1.41M17.66 6.34l1.41-1.41" />
            </svg>
            <span id="txtBtnLed">Tekan Nyalakan LED Putih: OFF</span>
          </button>
        </div>

        <!-- SINKRONISASI WOKWI / ESP32 -->
        <details class="adv-panel" id="advDetails">
          <summary>
            <span>Sinkronisasi Wokwi / ESP32 &amp; Opsi Teknis</span>
            <span style="color:var(--blue);font-size:0.73rem">Buka ▾</span>
          </summary>
          <div class="adv-body">
            <div class="field-line">
              <label for="selInvert">Inversi Servo</label>
              <select id="selInvert">
                <option value="90" selected>90° − θ (Rentang 90° → 0°)</option>
                <option value="180">180° − θ (Cermin 180° → 90°)</option>
              </select>
            </div>

            <div class="field-line">
              <label for="inpMqttTopic">Kanal Wokwi</label>
              <input id="inpMqttTopic" type="text" value="kolimator/umpku2026/xray" />
              <button type="button" class="action-btn" id="btnSyncMqtt">Reconnect</button>
            </div>

            <div class="field-line">
              <label for="inpEspHttp">HTTP ESP32</label>
              <input id="inpEspHttp" type="text" placeholder="http://192.168.4.1 atau localhost:8180" />
              <button type="button" class="action-btn" id="btnPollHttp">Hubungkan</button>
            </div>

            <div class="field-line">
              <label>USB Serial</label>
              <button type="button" class="action-btn" id="btnUsbSerial" style="flex:1">
                Sambungkan Kabel USB ESP32 (WebSerial)
              </button>
            </div>

            <div class="mini-log" id="logBox" aria-live="polite"></div>
          </div>
        </details>
      </aside>
    </main>
  </div>

  <!-- MODAL BAGIKAN LINK LANGSUNG (TANPA SCAN, TANPA WIFI SAMA, AKTIF 24/7 WALAU LAPTOP MATI) -->
  <div class="modal-backdrop" id="multiModal" role="dialog" aria-modal="true" aria-labelledby="multiModalTitle">
    <div class="modal-card">
      <div class="modal-head">
        <h2 id="multiModalTitle">Bagikan Link Akses Langsung (HP &amp; Laptop)</h2>
        <button type="button" class="close-btn" id="btnCloseMultiModal" aria-label="Tutup">✕</button>
      </div>

      <div style="font-size:0.78rem;color:var(--text-secondary);line-height:1.5">
        Kirim link di bawah ke <strong>WhatsApp / Telegram / Browser HP atau Laptop mana pun</strong>. Siapa pun yang mengklik link tersebut <strong>langsung masuk tanpa perlu scan</strong>, tidak harus satu Wi-Fi, dan kendali sudut 0°–90° serta LED langsung tersinkron bersama via Cloud!
      </div>

      <div class="url-copy-group">
        <div class="url-item">
          <span>Link Akses Langsung (Klik untuk Salin atau Bagikan)</span>
          <div class="url-copy-row">
            <input type="text" id="inpPublicUrl" readonly value="Menyiapkan link..." />
            <button type="button" class="action-btn" id="btnCopyPublic">Salin Link</button>
          </div>
        </div>

        <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:2px">
          <button type="button" class="action-btn" id="btnShareWa" style="flex:1;background:rgba(34,197,94,0.16);border-color:rgba(34,197,94,0.45);color:#6ee7b7;padding:8px 12px">
            Kirim ke WhatsApp
          </button>
          <button type="button" class="action-btn" id="btnNativeShare" style="flex:1;padding:8px 12px">
            Bagikan ke Aplikasi Lain
          </button>
        </div>

        <div class="url-item" id="backupUrlRow" style="display:none">
          <span>Link Alternatif</span>
          <div class="url-copy-row">
            <input type="text" id="inpBackupUrl" readonly value="" />
            <button type="button" class="action-btn" id="btnCopyBackup">Salin</button>
          </div>
        </div>

        <div class="url-item" id="lanUrlRow" style="display:none">
          <span>Link Jaringan Lokal</span>
          <div class="url-copy-row">
            <input type="text" id="inpLanUrl" readonly value="" />
            <button type="button" class="action-btn" id="btnCopyLan">Salin</button>
          </div>
        </div>
      </div>

      <details style="font-size:0.74rem;color:var(--text-muted)">
        <summary style="cursor:pointer;user-select:none">Tampilkan QR Code (Opsional)</summary>
        <div class="qr-box-wrap" style="margin-top:8px">
          <div id="qrCanvasBox" aria-label="QR Code Opsional"></div>
          <div class="qr-info">
            <span>Opsional jika ingin membuka lewat kamera tanpa menyalin link.</span>
          </div>
        </div>
      </details>

      <div class="device-pills-row" id="deviceListRow">
        <span>Perangkat Online:</span>
        <span class="dev-tag">Cloud Sync Aktif</span>
      </div>
    </div>
  </div>

  <script src="https://cdnjs.cloudflare.com/ajax/libs/qrcodejs/1.0.0/qrcode.min.js"></script>
  <script src="https://unpkg.com/mqtt@5.10.1/dist/mqtt.min.js"></script>
  <script src="https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js"></script>

  <script>
    (function () {
      'use strict';

      const state = {
        degH: 0,           // Penutupan Kanan (#2) & Kiri (#3): 0..90
        degV: 0,           // Penutupan Atas (#1) & Bawah (#4): 0..90
        led: false,
        inv180: false,
        source: 'WEB',
        espOnline: false,
        timerSec: 0,
        solidCover: false,
        showLabels: true
      };

      const $ = (id) => document.getElementById(id);

      const el = {
        btnConnBadge: $('btnConnBadge'),
        connText: $('connText'),
        advDetails: $('advDetails'),
        tab3D: $('tab3D'),
        tab2D: $('tab2D'),
        tabComp: $('tabComp'),
        view3DContainer: $('view3DContainer'),
        view2DContainer: $('view2DContainer'),
        viewCompContainer: $('viewCompContainer'),
        overlay3DTools: $('overlay3DTools'),
        btnToggleLabels: $('btnToggleLabels'),
        btnToggleCover: $('btnToggleCover'),
        btnReset3DCam: $('btnReset3DCam'),
        beamDot: $('beamDot'),
        apertureLabel: $('apertureLabel'),
        sourceFooterText: $('sourceFooterText'),
        areaOpenBadge: $('areaOpenBadge'),
        txtDegH: $('txtDegH'),
        txtDegV: $('txtDegV'),
        txtMmH: $('txtMmH'),
        txtMmV: $('txtMmV'),
        sliderH: $('sliderH'),
        sliderV: $('sliderV'),
        knobH: $('knobH'),
        knobV: $('knobV'),
        needleH: $('needleH'),
        needleV: $('needleV'),
        valH1: $('valH1'),
        valH2: $('valH2'),
        valV1: $('valV1'),
        valV2: $('valV2'),
        chkLockHV: $('chkLockHV'),
        btnLed: $('btnLed'),
        txtBtnLed: $('txtBtnLed'),
        chkAuto30s: $('chkAuto30s'),
        txtTimerLed: $('txtTimerLed'),
        selInvert: $('selInvert'),
        inpMqttTopic: $('inpMqttTopic'),
        btnSyncMqtt: $('btnSyncMqtt'),
        inpEspHttp: $('inpEspHttp'),
        btnPollHttp: $('btnPollHttp'),
        btnUsbSerial: $('btnUsbSerial'),
        logBox: $('logBox'),

        // 2D SVG Elements
        svgSideBeam: $('svgSideBeam'),
        svgLedDirect: $('svgLedDirect'),
        sideCard1: $('sideCard1'),
        sideCard2: $('sideCard2'),
        sideCard3: $('sideCard3'),
        sideCard4: $('sideCard4'),
        shLeft: $('shLeft'),
        shRight: $('shRight'),
        shTop: $('shTop'),
        shBottom: $('shBottom'),
        svgApertureRect: $('svgApertureRect'),
        svgBeam: $('svgBeam'),
        svgHoleSummary: $('svgHoleSummary')
      };

      const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));

      function logEvent(tag, text) {
        const t = new Date().toLocaleTimeString('id-ID', { hour12: false });
        const row = document.createElement('div');
        row.textContent = `[${t}] ${tag}: ${text}`;
        el.logBox.prepend(row);
        while (el.logBox.children.length > 25) el.logBox.removeChild(el.logBox.lastChild);
      }

      function computeAngles() {
        const h1 = state.degH; // #3 Kiri (Sesuai: 0 -> 90)
        const h2 = state.inv180 ? (180 - state.degH) : (90 - state.degH); // #2 Kanan (Dibalik: 90 -> 0)
        const v1 = state.degV; // #1 Atas (Sesuai: 0 -> 90)
        const v2 = state.inv180 ? (180 - state.degV) : (90 - state.degV); // #4 Bawah (Dibalik: 90 -> 0)
        const mmH = Math.round(((90 - state.degH) / 90) * 100);
        const mmV = Math.round(((90 - state.degV) / 90) * 100);
        return { h1, h2, v1, v2, mmH, mmV };
      }

      // ==================== RENDER UI & 2D DIAGRAM ====================
      function renderAll() {
        const { h1, h2, v1, v2, mmH, mmV } = computeAngles();

        el.txtDegH.textContent = `${state.degH}°`;
        el.txtDegV.textContent = `${state.degV}°`;
        el.txtMmH.textContent = `${mmH} mm`;
        el.txtMmV.textContent = `${mmV} mm`;

        el.valH1.textContent = `${h1}°`;
        el.valH2.textContent = `${h2}°`;
        el.valV1.textContent = `${v1}°`;
        el.valV2.textContent = `${v2}°`;

        el.sliderH.value = state.degH;
        el.sliderV.value = state.degV;

        el.needleH.style.transform = `rotate(${-135 + (state.degH / 90) * 270}deg)`;
        el.needleV.style.transform = `rotate(${-135 + (state.degV / 90) * 270}deg)`;
        el.knobH.setAttribute('aria-valuenow', state.degH);
        el.knobV.setAttribute('aria-valuenow', state.degV);

        const openPct = Math.round(((90 - state.degH) / 90) * ((90 - state.degV) / 90) * 100);
        el.areaOpenBadge.textContent = `Bukaan ${openPct}%`;
        el.apertureLabel.textContent = `${mmH} × ${mmV} mm`;
        el.beamDot.classList.toggle('on', state.led);
        el.sourceFooterText.textContent = `Input: ${state.source}`;

        el.btnLed.classList.toggle('on', state.led);
        el.btnLed.setAttribute('aria-pressed', String(state.led));
        el.txtBtnLed.textContent = state.led
          ? 'LED Putih / Senter: MENYALA (ON)'
          : 'Tekan Nyalakan LED Putih: OFF';

        el.selInvert.value = state.inv180 ? '180' : '90';

        // Update 2D Skema Memanjang (Kiri) & Lubang Kolimator (Kanan: 446..670, 138..362 -> setengah = 112)
        const dH = (state.degH / 90) * 112;
        const dV = (state.degV / 90) * 112;
        const lx = 446 + dH;
        const rx = 670 - dH;
        const ty = 138 + dV;
        const by = 362 - dV;

        el.shTop.setAttribute('y', ty - 112);
        el.shBottom.setAttribute('y', by);
        el.shLeft.setAttribute('x', lx - 112);
        el.shRight.setAttribute('x', rx);

        el.svgApertureRect.setAttribute('x', lx);
        el.svgApertureRect.setAttribute('y', ty);
        el.svgApertureRect.setAttribute('width', Math.max(0, rx - lx));
        el.svgApertureRect.setAttribute('height', Math.max(0, by - ty));
        el.svgBeam.setAttribute('opacity', state.led ? '0.9' : '0.06');
        el.svgHoleSummary.textContent = `Lapang Lubang: ${mmH} × ${mmV} mm`;

        // Potongan Samping (Urutan 1 Atas -> 2 Kanan -> 3 Kiri -> 4 Bawah)
        const sideDropV = (state.degV / 90) * 92;
        el.sideCard1.setAttribute('y', (24 + sideDropV).toFixed(1));
        el.sideCard4.setAttribute('y', (-92 - sideDropV).toFixed(1));

        const topBeamY = 162 + (state.degV / 90) * 88;
        const botBeamY = 338 - (state.degV / 90) * 88;
        el.svgSideBeam.setAttribute('points', `86,232 396,${topBeamY.toFixed(1)} 396,${botBeamY.toFixed(1)} 86,268`);
        el.svgSideBeam.setAttribute('opacity', state.led ? '0.42' : '0.04');
        el.svgLedDirect.setAttribute('fill', state.led ? '#ffffff' : '#475569');
        el.svgLedDirect.setAttribute('stroke', state.led ? '#bae6fd' : '#64748b');
      }

      // ==================== 3D BALOK: LED LANGSUNG DI DALAM & SERVO BERJARAK 1-2-3-4 ====================
      let threeApi = null;

      function initStaggered3DBox() {
        if (threeApi || typeof window.THREE === 'undefined') return;

        const container = el.view3DContainer;
        const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
        renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
        container.appendChild(renderer.domElement);

        const scene = new THREE.Scene();
        const camera = new THREE.PerspectiveCamera(38, 1, 0.1, 300);

        scene.add(new THREE.HemisphereLight(0xffffff, 0x475569, 1.05));
        const dLight = new THREE.DirectionalLight(0xffffff, 0.88);
        dLight.position.set(12, 24, 18);
        scene.add(dLight);

        const grid = new THREE.GridHelper(56, 28, 0x334155, 0x1e293b);
        grid.material.transparent = true;
        grid.material.opacity = 0.42;
        scene.add(grid);

        const mkMat = (color, opts) => new THREE.MeshStandardMaterial(Object.assign({
          color, roughness: 0.55, metalness: 0.15
        }, opts || {}));

        function addBox(w, h, d, mat, x, y, z, parent) {
          const mesh = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), mat);
          mesh.position.set(x, y, z);
          (parent || scene).add(mesh);
          return mesh;
        }

        // 1. BALOK KOLIMATOR MEMANJANG (Panjang X = 18 [-10 s.d. +8], Tinggi Y = 7.2 [0..7.2], Lebar Z = 11.4 [-5.7..+5.7])
        // Pusat sorot sinar horizontal: Y = 3.6, Z = 0, menyorot lurus dari X = -7.6 (LED) menuju X = +8.0 (Lubang Keluar)
        const BEAM_Y = 3.6;
        const matBase = mkMat(0x162032, { roughness: 0.85 });
        const matFrontHoleWall = mkMat(0x1e293b, { roughness: 0.78 });
        const matAcrylic = mkMat(0x1e293b, { roughness: 0.65, transparent: true, opacity: 0.18, depthWrite: false });
        const matSolid = mkMat(0x1e293b, { roughness: 0.8, transparent: true, opacity: 0.72 });

        // Alas bawah & Dinding belakang kiri
        addBox(18, 0.28, 11.4, matBase, -1.0, 0.14, 0);
        addBox(0.28, 7.2, 11.4, matBase, -9.86, 3.6, 0);

        // Dinding samping & tutup atas transparan
        const wallSideR = addBox(18, 7.2, 0.2, matAcrylic, -1.0, 3.6, -5.6);
        const wallSideL = addBox(18, 7.2, 0.2, matAcrylic, -1.0, 3.6, 5.6);
        const wallTop = addBox(18, 0.22, 11.4, matAcrylic, -1.0, 7.1, 0);

        // DINDING DEPAN KANAN DENGAN LUBANG PERSEGI KOLIMATOR (X = +7.88, Lubang tengah ukuran 4.6 x 4.6 pada Y=3.6, Z=0)
        // Dibentuk dari 4 panel mengelilingi lubang persegi agar benar-benar berlubang tembus cahaya!
        addBox(0.26, 1.3, 11.4, matFrontHoleWall, 7.88, 6.55, 0); // Atas lubang
        addBox(0.26, 1.3, 11.4, matFrontHoleWall, 7.88, 0.65, 0); // Bawah lubang
        addBox(0.26, 4.6, 3.4, matFrontHoleWall, 7.88, 3.6, -4.0); // Kanan lubang
        addBox(0.26, 4.6, 3.4, matFrontHoleWall, 7.88, 3.6, 4.0);  // Kiri lubang

        // Bingkai lis lubang keluar kolimator
        const holeFrame = new THREE.LineSegments(
          new THREE.EdgesGeometry(new THREE.BoxGeometry(0.3, 4.6, 4.6)),
          new THREE.LineBasicMaterial({ color: 0x34d399 })
        );
        holeFrame.position.set(7.9, BEAM_Y, 0);
        scene.add(holeFrame);

        const outerEdges = new THREE.LineSegments(
          new THREE.EdgesGeometry(new THREE.BoxGeometry(18, 7.2, 11.4)),
          new THREE.LineBasicMaterial({ color: 0x38bdf8 })
        );
        outerEdges.position.set(-1.0, 3.6, 0);
        scene.add(outerEdges);

        // 2. LED LANGSUNG DI DALAM BALOK (TANPA CERMIN! Menghadap lurus ke kanan +X menyorot ke tutup kolimator)
        const matMetal = mkMat(0x94a3b8, { metalness: 0.75, roughness: 0.3 });
        // Dudukan & Heatsink vertikal di X = -8.2, Y = 3.6, Z = 0
        addBox(0.9, 3.6, 0.5, mkMat(0x334155), -8.3, 1.9, 0); // Tiang penyangga LED dari alas
        addBox(0.45, 2.8, 2.8, matMetal, -8.1, BEAM_Y, 0);
        for (let i = -2; i <= 2; i++) {
          addBox(0.45, 2.8, 0.14, matMetal, -8.52, BEAM_Y, i * 0.56);
        }

        const ledCoreMat = new THREE.MeshStandardMaterial({
          color: 0xffffff,
          emissive: 0xf8fafc,
          emissiveIntensity: 0
        });
        // Kubah/COB LED menghadap lurus ke samping kanan (+X)
        const ledEmitter = new THREE.Mesh(new THREE.CylinderGeometry(1.1, 1.1, 0.24, 28), ledCoreMat);
        ledEmitter.rotation.z = -Math.PI / 2;
        ledEmitter.position.set(-7.75, BEAM_Y, 0);
        scene.add(ledEmitter);

        // Board ESP32 di sudut kiri belakang alas agar rapi
        addBox(3.6, 0.22, 2.1, mkMat(0x0f172a), -7.6, 0.4, -3.9);

        // =========================================================================
        // 3. SUSUNAN 4 SERVO & 4 DAUN KARDUS BERJARAK (ADA SPACE: URUTAN 1 - 2 - 3 - 4)
        // Arah Sorot Sinar: dari LED (X = -7.7) ---> menuju Lubang Keluar (X = +7.9)
        // Coordinate Z: Z negatif (-) = Sisi Kanan sorot, Z positif (+) = Sisi Kiri sorot
        //
        // POSISI 1 (X = -4.2, Di Depan LED Pas): ATAS   -> Menutup bagian Atas (turun ke bawah)
        // POSISI 2 (X = -0.8, Dekat yang Atas) : KANAN  -> Di Samping Kanan, menutup bagian Kanan
        // POSISI 3 (X = +2.6, Berjarak)        : KIRI   -> Di Samping Kiri, menutup bagian Kiri
        // POSISI 4 (X = +6.0, Dekat Lubang)    : BAWAH  -> Menutup dari Bawah ke Atas
        // =========================================================================
        const X_STAGE_1 = -4.2; // #1 Atas (Depan LED pas)
        const X_STAGE_2 = -0.8; // #2 Kanan (Samping kanan, dekat yang atas)
        const X_STAGE_3 =  2.6; // #3 Kiri (Samping kiri, berjarak dari #2)
        const X_STAGE_4 =  6.0; // #4 Bawah (Terakhir, dekat lubang keluar X=+7.9)

        const matCardA = mkMat(0xc89d6c, { roughness: 0.85, metalness: 0.04 });
        const matCardB = mkMat(0xb38452, { roughness: 0.85, metalness: 0.04 });
        const matServo = mkMat(0x2563eb, { roughness: 0.42 });
        const matHornNormal = mkMat(0xf8fafc, { roughness: 0.3 });
        const matHornInv = mkMat(0x38bdf8, { roughness: 0.3 });

        function buildServoRightFacing(x, y, z, isInverted) {
          addBox(1.45, 1.0, 1.65, matServo, x, y, z);
          const pivot = new THREE.Group();
          pivot.position.set(x + 0.78, y, z); // Poros di sisi kanan (+X)
          addBox(0.12, 0.16, 1.2, isInverted ? matHornInv : matHornNormal, 0, 0, 0.4, pivot);
          scene.add(pivot);
          return pivot;
        }

        // STASIUN 1: ATAS (Depan LED pas, X = -4.2) — Servo di Atas + Daun Kardus Atas
        const srv1_Top = buildServoRightFacing(X_STAGE_1 - 0.85, 6.25, 0, false);
        const card1_Top = addBox(0.18, 2.5, 5.2, matCardB, X_STAGE_1, 6.0, 0);

        // STASIUN 2: SAMPING KANAN (Dekat yang Atas, X = -0.8, Sisi Kanan Z = -4.2)
        const srv2_Right = buildServoRightFacing(X_STAGE_2 - 0.85, BEAM_Y, -4.35, true);
        const card2_Right = addBox(0.18, 5.0, 2.5, matCardA, X_STAGE_2, BEAM_Y, -3.55);

        // STASIUN 3: SAMPING KIRI (Berjarak berikutnya, X = +2.6, Sisi Kiri Z = +4.2)
        const srv3_Left = buildServoRightFacing(X_STAGE_3 - 0.85, BEAM_Y, 4.35, false);
        const card3_Left = addBox(0.18, 5.0, 2.5, matCardA, X_STAGE_3, BEAM_Y, 3.55);

        // STASIUN 4: BAWAH (Terakhir dekat Lubang, X = +6.0) — Servo di Bawah + Daun Kardus Bawah
        const srv4_Bottom = buildServoRightFacing(X_STAGE_4 - 0.85, 0.95, 0, true);
        const card4_Bottom = addBox(0.18, 2.5, 5.2, matCardB, X_STAGE_4, 1.2, 0);

        // 4. SOROT CAHAYA LANGSUNG DARI LED DALAM MELEWATI STASIUN 1 -> 2 -> 3 -> 4 -> LUBANG -> LAYAR KANAN
        function makeBeamMesh(color, maxOp) {
          const g = new THREE.BufferGeometry();
          g.setAttribute('position', new THREE.BufferAttribute(new Float32Array(24), 3));
          const ix = [];
          for (let i = 0; i < 4; i++) {
            const j = (i + 1) % 4;
            ix.push(i, j, j + 4, i, j + 4, i + 4);
          }
          g.setIndex(ix);
          const m = new THREE.MeshBasicMaterial({
            color,
            transparent: true,
            opacity: 0,
            side: THREE.DoubleSide,
            depthWrite: false
          });
          const mesh = new THREE.Mesh(g, m);
          mesh.renderOrder = 2;
          mesh.userData.maxOp = maxOp;
          scene.add(mesh);
          return mesh;
        }

        // Vertices Asymmetric Frustum: [yTop, yBot, zLeft(+), zRight(-)] pada x0 dan x1
        function setAsymBeam(mesh, x0, yT0, yB0, zL0, zR0, x1, yT1, yB1, zL1, zR1) {
          const p = mesh.geometry.attributes.position;
          // 4 titik di x0
          p.setXYZ(0, x0, yT0, zL0);
          p.setXYZ(1, x0, yT0, zR0);
          p.setXYZ(2, x0, yB0, zR0);
          p.setXYZ(3, x0, yB0, zL0);
          // 4 titik di x1
          p.setXYZ(4, x1, yT1, zL1);
          p.setXYZ(5, x1, yT1, zR1);
          p.setXYZ(6, x1, yB1, zR1);
          p.setXYZ(7, x1, yB1, zL1);
          p.needsUpdate = true;
          mesh.geometry.computeBoundingSphere();
        }

        // Sorot cahaya putih/senter di dalam balok (dari LED X=-7.6 menuju Lubang X=+7.9) & Sorot keluar menuju Layar (X=+15.5)
        const beamPre = makeBeamMesh(0xf8fafc, 0.24);
        const beamInternal = makeBeamMesh(0xe0f2fe, 0.30);
        const beamExit = makeBeamMesh(0xffffff, 0.42);

        // Layar Proyeksi Target di Samping Kanan Luar Lubang (X = +15.6)
        addBox(0.24, 10.0, 10.0, mkMat(0x1e293b, { roughness: 0.75 }), 15.6, 3.8, 0);
        const patchMat = new THREE.MeshBasicMaterial({
          color: 0xffffff,
          transparent: true,
          opacity: 0.04
        });
        const patchMesh = new THREE.Mesh(
          new THREE.PlaneGeometry(1, 1).rotateY(-Math.PI / 2),
          patchMat
        );
        patchMesh.position.set(15.46, BEAM_Y, 0);
        scene.add(patchMesh);

        // Crosshair tipis di layar proyeksi
        addBox(0.04, 9.4, 0.05, mkMat(0x334155), 15.47, BEAM_Y, 0);
        addBox(0.04, 0.05, 9.4, mkMat(0x334155), 15.47, BEAM_Y, 0);

        // 5. FLOATING PIN LABELS 1 - 2 - 3 - 4 (Agar urutan berjarak sangat jelas)
        const pinDefs = [
          { text: 'LED Putih / Senter', pos: new THREE.Vector3(-8.1, 5.5, 0), cls: 'pin-3d led-pin' },
          { text: '1 · Atas (Depan LED)', pos: new THREE.Vector3(X_STAGE_1, 7.1, 0), cls: 'pin-3d' },
          { text: '2 · Kanan (Dekat Atas)', pos: new THREE.Vector3(X_STAGE_2, BEAM_Y + 1.1, -4.8), cls: 'pin-3d' },
          { text: '3 · Kiri (Samping Kiri)', pos: new THREE.Vector3(X_STAGE_3, BEAM_Y + 1.1, 4.8), cls: 'pin-3d' },
          { text: '4 · Bawah (Dekat Lubang)', pos: new THREE.Vector3(X_STAGE_4, 0.35, 0), cls: 'pin-3d' },
          { text: 'Lubang Kolimator', pos: new THREE.Vector3(8.0, 6.25, 0), cls: 'pin-3d hole-pin' }
        ];
        const pinEls = pinDefs.map((d) => {
          const div = document.createElement('div');
          div.className = d.cls;
          div.textContent = d.text;
          container.appendChild(div);
          return { el: div, pos: d.pos };
        });

        // Kamera Orbit (Default menampilkan jelas perspektif menyamping Kiri -> Kanan + jarak 1-2-3-4)
        let az = 0.56, elv = 0.36, dist = 36;
        const target = new THREE.Vector3(1.5, 3.5, 0);
        let dragging = false, px = 0, py = 0;

        renderer.domElement.addEventListener('pointerdown', (e) => {
          dragging = true;
          px = e.clientX;
          py = e.clientY;
          renderer.domElement.setPointerCapture(e.pointerId);
        });
        renderer.domElement.addEventListener('pointermove', (e) => {
          if (!dragging) return;
          az -= (e.clientX - px) * 0.008;
          elv = clamp(elv + (e.clientY - py) * 0.008, 0.05, 1.45);
          px = e.clientX;
          py = e.clientY;
        });
        renderer.domElement.addEventListener('pointerup', () => { dragging = false; });
        renderer.domElement.addEventListener('wheel', (e) => {
          e.preventDefault();
          dist = clamp(dist * (1 + e.deltaY * 0.001), 16, 72);
        }, { passive: false });

        function resetCam() {
          az = 0.56;
          elv = 0.36;
          dist = 36;
        }

        function setCoverSolid(solid) {
          const m = solid ? matSolid : matAcrylic;
          wallTop.material = m;
          wallSideL.material = m;
          wallSideR.material = m;
        }

        function resize() {
          const w = container.clientWidth || 640;
          const h = container.clientHeight || 480;
          renderer.setSize(w, h);
          camera.aspect = w / h;
          camera.updateProjectionMatrix();
        }
        new ResizeObserver(resize).observe(container);
        resize();

        let sH = state.degH;
        let sV = state.degV;
        let sLed = state.led ? 1 : 0;

        function animate() {
          requestAnimationFrame(animate);
          if (container.style.display === 'none') return;

          sH += (state.degH - sH) * 0.16;
          sV += (state.degV - sV) * 0.16;
          sLed += ((state.led ? 1 : 0) - sLed) * 0.2;

          // Setengah lebar bukaan lubang (0 deg = 2.2, 90 deg = 0.0 tertutup rapat)
          const halfZ = ((90 - sH) / 90) * 2.2;
          const halfY = ((90 - sV) / 90) * 2.2;

          // Posisi 4 Daun Kardus Berjarak (1 Atas -> 2 Kanan -> 3 Kiri -> 4 Bawah)
          card1_Top.position.y = BEAM_Y + halfY + 1.25;    // #1 menutup dari Atas ke Bawah
          card2_Right.position.z = -(halfZ + 1.25);        // #2 menutup dari Samping Kanan (Z-)
          card3_Left.position.z = (halfZ + 1.25);          // #3 menutup dari Samping Kiri  (Z+)
          card4_Bottom.position.y = BEAM_Y - (halfY + 1.25); // #4 menutup dari Bawah ke Atas

          // Rotasi Horn 4 Servo Mengarah Kanan
          const { h1, h2, v1, v2 } = computeAngles();
          const r = Math.PI / 180;
          srv1_Top.rotation.x = (v1 - 45) * r;
          srv2_Right.rotation.x = (h2 - 45) * r;
          srv3_Left.rotation.x = (h1 - 45) * r;
          srv4_Bottom.rotation.x = (v2 - 45) * r;

          // Berkas cahaya dari LED Dalam (-7.6) -> Stasiun 1 (-4.2) -> Lubang (+7.9) -> Layar (+15.45)
          setAsymBeam(
            beamPre,
            -7.65, BEAM_Y + 0.95, BEAM_Y - 0.95, 0.95, -0.95,
            X_STAGE_1, BEAM_Y + 1.85, BEAM_Y - 1.85, 1.85, -1.85
          );

          const cYTop = BEAM_Y + Math.max(0.02, halfY);
          const cYBot = BEAM_Y - Math.max(0.02, halfY);
          const cZLeft = Math.max(0.02, halfZ);
          const cZRight = -Math.max(0.02, halfZ);

          setAsymBeam(
            beamInternal,
            X_STAGE_1, cYTop, cYBot, cZLeft, cZRight,
            7.9, cYTop, cYBot, cZLeft, cZRight
          );

          const spread = 1.38;
          const pHalfY = Math.max(0.02, halfY * spread);
          const pHalfZ = Math.max(0.02, halfZ * spread);

          setAsymBeam(
            beamExit,
            7.9, cYTop, cYBot, cZLeft, cZRight,
            15.45, BEAM_Y + pHalfY, BEAM_Y - pHalfY, pHalfZ, -pHalfZ
          );

          const openGate = (halfY > 0.03 && halfZ > 0.03) ? 1 : 0;
          ledCoreMat.emissiveIntensity = sLed * 1.6;
          beamPre.material.opacity = sLed * beamPre.userData.maxOp;
          beamInternal.material.opacity = sLed * openGate * beamInternal.userData.maxOp;
          beamExit.material.opacity = sLed * openGate * beamExit.userData.maxOp;

          patchMesh.scale.set(pHalfZ * 2, pHalfY * 2, 1);
          patchMat.opacity = (sLed * openGate) > 0.05 ? (0.8 * sLed) : 0.04;

          camera.position.set(
            target.x + dist * Math.cos(elv) * Math.sin(az),
            target.y + dist * Math.sin(elv),
            target.z + dist * Math.cos(elv) * Math.cos(az)
          );
          camera.lookAt(target);
          renderer.render(scene, camera);

          // Update Posisi Pin Label 1-2-3-4
          const cw = container.clientWidth;
          const ch = container.clientHeight;
          for (const item of pinEls) {
            if (!state.showLabels) {
              item.el.style.display = 'none';
              continue;
            }
            const v = item.pos.clone().project(camera);
            if (v.z > 1) {
              item.el.style.display = 'none';
            } else {
              item.el.style.display = 'block';
              item.el.style.left = `${((v.x * 0.5 + 0.5) * cw).toFixed(1)}px`;
              item.el.style.top = `${((-v.y * 0.5 + 0.5) * ch).toFixed(1)}px`;
            }
          }
        }
        animate();

        threeApi = { resize, resetCam, setCoverSolid };
      }

      // ==================== KONEKSI MULTI-DEVICE (HP <-> LAPTOP <-> ESP32/WOKWI) ====================
      const isMobileDevice = /Android|iPhone|iPad|iPod|Mobile/i.test(navigator.userAgent || '');
      const myDeviceLabel = isMobileDevice ? 'HP' : 'LAPTOP';
      const myClientId = myDeviceLabel + '-' + Math.random().toString(36).slice(2, 8);

      // Dukungan parameter ?room=... agar link bisa dibagikan lintas jaringan
      const urlParams = new URLSearchParams(window.location.search);
      if (urlParams.get('room')) {
        el.inpMqttTopic.value = urlParams.get('room');
      }

      const btnOpenMultiModal = $('btnOpenMultiModal');
      const btnCloseMultiModal = $('btnCloseMultiModal');
      const multiModal = $('multiModal');
      const txtMultiBtn = $('txtMultiBtn');
      const qrCanvasBox = $('qrCanvasBox');
      const inpPublicUrl = $('inpPublicUrl');
      const btnShareWa = $('btnShareWa');
      const btnNativeShare = $('btnNativeShare');
      const backupUrlRow = $('backupUrlRow');
      const inpBackupUrl = $('inpBackupUrl');
      const btnCopyBackup = $('btnCopyBackup');
      const lanUrlRow = $('lanUrlRow');
      const inpLanUrl = $('inpLanUrl');
      const btnCopyPublic = $('btnCopyPublic');
      const btnCopyLan = $('btnCopyLan');
      const deviceListRow = $('deviceListRow');

      // Deteksi apakah berjalan di Cloud Hosting Permanen 24/7 (GitHub Pages / Vercel / Netlify / Firebase / Cloudflare Pages)
      const hostName = window.location.hostname || '';
      const isStaticCloudHost =
        hostName.endsWith('.github.io') ||
        hostName.endsWith('.vercel.app') ||
        hostName.endsWith('.netlify.app') ||
        hostName.endsWith('.web.app') ||
        hostName.endsWith('.firebaseapp.com') ||
        hostName.endsWith('.pages.dev') ||
        hostName.endsWith('.surge.sh');

      // Daftar perangkat aktif via Cloud MQTT Presence (tetap jalan 24/7 walau laptop mati!)
      const cloudPeers = new Map(); // cid -> { dev, ts }
      cloudPeers.set(myClientId, { dev: myDeviceLabel, ts: Date.now() });

      function refreshCloudPeersUI() {
        const now = Date.now();
        for (const [cid, info] of cloudPeers.entries()) {
          if (cid !== myClientId && now - info.ts > 26000) {
            cloudPeers.delete(cid);
          }
        }
        if (serverHubActive) return; // Jika server lokal aktif, biarkan SSE yang mengatur
        const devs = Array.from(cloudPeers.values()).map((p) => p.dev);
        const total = Math.max(1, devs.length);
        txtMultiBtn.textContent = total > 1 ? `Bagikan Link (${total} Online)` : 'Bagikan Link';
        deviceListRow.innerHTML = '<span>Perangkat Online (Cloud 24/7):</span>' +
          devs.map((d) => `<span class="dev-tag">${d}</span>`).join('');
        if (!state.espOnline) {
          setBadge(
            total > 1 ? 'live' : 'standby',
            total > 1 ? `${total} Perangkat Terhubung Live` : 'Online 24/7 · Cloud Sync Aktif'
          );
        }
      }

      let mqttClient = null;
      let brokerIdx = 0;
      const BROKERS = [
        'wss://broker.emqx.io:8084/mqtt',
        'wss://broker.hivemq.com:8884/mqtt'
      ];
      let httpTimer = null;
      let txThrottle = null;
      let serialWriter = null;
      let sseSource = null;
      let serverHubActive = false;
      let connectedDevicesCount = 1;
      let lastRenderedQrUrl = '';

      function renderQrCode(targetUrl) {
        if (!targetUrl || targetUrl === lastRenderedQrUrl) return;
        lastRenderedQrUrl = targetUrl;
        qrCanvasBox.innerHTML = '';
        if (typeof window.QRCode !== 'undefined') {
          new window.QRCode(qrCanvasBox, {
            text: targetUrl,
            width: 104,
            height: 104,
            colorDark: '#0f172a',
            colorLight: '#ffffff',
            correctLevel: window.QRCode.CorrectLevel.M
          });
        } else {
          qrCanvasBox.innerHTML = '<span style="color:#0f172a;font-size:10px;text-align:center">Salin Link di Bawah</span>';
        }
      }

      function updateDevicesUI(devices, count, pubUrl, lanUrls, bkpUrl) {
        connectedDevicesCount = Math.max(1, Number(count) || 1);
        txtMultiBtn.textContent = connectedDevicesCount > 1
          ? `Akses HP (${connectedDevicesCount} Device)`
          : 'Akses HP & Laptop';

        // Utamakan link backup .lhr.life untuk QR jika tersedia & stabil, atau link utama Cloudflare
        const primaryQrLink = bkpUrl || pubUrl;
        if (pubUrl) {
          inpPublicUrl.value = pubUrl;
        } else if (window.location.protocol.startsWith('http') && !window.location.hostname.includes('localhost')) {
          inpPublicUrl.value = window.location.href;
        }

        if (bkpUrl) {
          backupUrlRow.style.display = 'flex';
          inpBackupUrl.value = bkpUrl;
        }

        if (primaryQrLink) {
          renderQrCode(primaryQrLink);
        }

        if (Array.isArray(lanUrls) && lanUrls.length > 0) {
          inpLanUrl.value = lanUrls[0];
          if (!primaryQrLink) renderQrCode(lanUrls[0]);
        } else if (window.location.protocol.startsWith('http')) {
          inpLanUrl.value = window.location.origin;
        }

        if (Array.isArray(devices) && devices.length > 0) {
          deviceListRow.innerHTML = '<span>Perangkat Terhubung:</span>' +
            devices.map((d) => `<span class="dev-tag">${d}</span>`).join('');
        }
      }

      function fetchServerInfo() {
        fetch('/api/info?t=' + Date.now(), { cache: 'no-store' })
          .then((r) => (r.ok ? r.json() : Promise.reject()))
          .then((info) => {
            serverHubActive = true;
            updateDevicesUI(
              info.devices,
              info.connectedCount,
              info.cloudflareUrl || info.publicUrl,
              info.lanUrls,
              info.backupUrl
            );
            if (!info.publicUrl && !info.backupUrl) {
              setTimeout(fetchServerInfo, 2500);
            }
          })
          .catch(() => {
            const fallbackUrl = window.location.href;
            inpPublicUrl.value = fallbackUrl;
            inpLanUrl.value = window.location.origin;
            renderQrCode(fallbackUrl);
            deviceListRow.innerHTML = `<span>Perangkat Ini:</span><span class="dev-tag">${myDeviceLabel}</span><span class="dev-tag">Sync Cloud MQTT</span>`;
          });
      }

      function connectServerSse() {
        if (typeof window.EventSource === 'undefined') return;
        if (sseSource) {
          try { sseSource.close(); } catch (_) {}
        }
        try {
          sseSource = new EventSource(`/api/events?cid=${encodeURIComponent(myClientId)}&dev=${encodeURIComponent(myDeviceLabel)}`);
          sseSource.onopen = () => {
            fetchServerInfo();
          };
          sseSource.onmessage = (ev) => {
            try {
              const msg = JSON.parse(ev.data);
              if (msg.type === 'presence') {
                serverHubActive = true;
                const lanUrls = Array.isArray(msg.lanIps) ? msg.lanIps.map((ip) => `http://${ip}:${msg.port || 8090}`) : [];
                updateDevicesUI(msg.devices, msg.count, msg.publicUrl, lanUrls, msg.backupUrl);
                if (!state.espOnline) {
                  setBadge(
                    msg.count > 1 ? 'live' : 'standby',
                    msg.count > 1 ? `${msg.count} Device Terhubung (HP/Laptop)` : 'Multi-Device Siap · Auto-Sync'
                  );
                }
              } else if (msg.type === 'state') {
                if (msg.sender && msg.sender === myClientId) return;
                applyRemoteState(msg, false);
              }
            } catch (_) {}
          };
          sseSource.onerror = () => {
            // Biarkan EventSource auto-reconnect otomatis saat server restart, atau jadwalkan ulang jika tertutup
            if (sseSource && sseSource.readyState === EventSource.CLOSED) {
              setTimeout(connectServerSse, 3000);
            }
          };
        } catch (_) {}
      }

      btnOpenMultiModal.addEventListener('click', () => {
        multiModal.classList.add('open');
        fetchServerInfo();
      });

      btnCloseMultiModal.addEventListener('click', () => {
        multiModal.classList.remove('open');
      });

      multiModal.addEventListener('click', (e) => {
        if (e.target === multiModal) multiModal.classList.remove('open');
      });

      function copyInputText(inputEl, btnEl) {
        const val = inputEl.value;
        if (!val || val.startsWith('Menyiapkan') || val.startsWith('Mendeteksi')) return;
        navigator.clipboard.writeText(val).then(() => {
          const prev = btnEl.textContent;
          btnEl.textContent = 'Tersalin!';
          setTimeout(() => { btnEl.textContent = prev; }, 1400);
        }).catch(() => {
          inputEl.select();
        });
      }

      function getShareableUrl() {
        const v = (inpPublicUrl.value || '').trim();
        if (v && v.startsWith('http')) return v;
        return window.location.href;
      }

      if (btnShareWa) {
        btnShareWa.addEventListener('click', () => {
          const link = getShareableUrl();
          const text = `Kontrol & Simulasi Kolimator X-Ray ESP32 (Langsung klik, tanpa scan): ${link}`;
          window.open(`https://wa.me/?text=${encodeURIComponent(text)}`, '_blank', 'noopener');
        });
      }

      if (btnNativeShare) {
        btnNativeShare.addEventListener('click', () => {
          const link = getShareableUrl();
          if (navigator.share) {
            navigator.share({
              title: 'Kolimator X-Ray ESP32 Multi-Device',
              text: 'Kendali & Simulasi Kolimator X-Ray ESP32 (HP & Laptop):',
              url: link
            }).catch(() => {});
          } else {
            copyInputText(inpPublicUrl, btnNativeShare);
          }
        });
      }

      btnCopyPublic.addEventListener('click', () => copyInputText(inpPublicUrl, btnCopyPublic));
      if (btnCopyBackup) btnCopyBackup.addEventListener('click', () => copyInputText(inpBackupUrl, btnCopyBackup));
      btnCopyLan.addEventListener('click', () => copyInputText(inpLanUrl, btnCopyLan));

      function setBadge(status, label) {
        el.btnConnBadge.classList.remove('standby', 'live');
        if (status === 'standby') el.btnConnBadge.classList.add('standby');
        if (status === 'live') el.btnConnBadge.classList.add('live');
        el.connText.textContent = label;
      }

      function getMqttTopics() {
        const base = (el.inpMqttTopic.value || 'kolimator/umpku2026/xray').trim().replace(/\/+$/, '');
        return {
          state: `${base}/state`,
          cmd: `${base}/cmd`,
          peer: `${base}/peer`,
          presenceBase: `${base}/presence`,
          presenceWildcard: `${base}/presence/+`
        };
      }

      function getDirectHttpBase() {
        const manual = (el.inpEspHttp.value || '').trim().replace(/\/+$/, '');
        if (manual) return manual;
        if (isStaticCloudHost) return '';
        // Jika dibuka langsung dari WebServer chip ESP32 (port 80 / 8180, bukan server hub Node 8090 / tunnel HTTPS)
        if (
          window.location.protocol === 'http:' &&
          window.location.port !== '8090' &&
          window.location.port !== '5500' &&
          !window.location.hostname.endsWith('.trycloudflare.com')
        ) {
          return window.location.origin;
        }
        return '';
      }

      function applyRemoteState(d, fromEspHardware) {
        if (!d || typeof d !== 'object') return;
        if (d.sender && d.sender === myClientId) return;

        if (typeof d.degH === 'number') state.degH = clamp(Math.round(d.degH), 0, 90);
        if (typeof d.degV === 'number') state.degV = clamp(Math.round(d.degV), 0, 90);
        if (typeof d.led !== 'undefined') state.led = Boolean(Number(d.led));
        if (typeof d.inv180 !== 'undefined') state.inv180 = Boolean(Number(d.inv180));
        if (typeof d.src === 'string') state.source = d.src;

        if (fromEspHardware) {
          if (!state.espOnline) {
            state.espOnline = true;
            logEvent('ESP32', `Terhubung (${d.ip || 'Wokwi/Serial'})`);
          }
          setBadge('live', 'ESP32 + Multi-Device Aktif');
        } else if (!state.espOnline) {
          setBadge('live', `Sinkron Live dari ${state.source || 'Device Lain'}`);
        }
        renderAll();
      }

      function transmitState(immediate) {
        const send = () => {
          const payloadObj = {
            degH: state.degH,
            degV: state.degV,
            led: state.led ? 1 : 0,
            inv180: state.inv180 ? 1 : 0,
            src: myDeviceLabel,
            sender: myClientId
          };
          const payload = JSON.stringify(payloadObj);

          // 1. Kirim ke Cloud MQTT (agar ESP32/Wokwi DAN HP/Laptop beda jaringan ikut bergerak!)
          if (mqttClient && mqttClient.connected) {
            const topics = getMqttTopics();
            mqttClient.publish(topics.cmd, payload);
            mqttClient.publish(topics.peer, payload, { retain: true });
          }

          // 2. Kirim ke Server Hub Multi-Device (jika sedang berjalan via server.js / Tunnel HTTPS)
          if (serverHubActive) {
            fetch('/api/control', {
              method: 'POST',
              headers: { 'Content-Type': 'application/json' },
              body: payload
            }).catch(() => {});
          }

          // 3. Kirim ke HTTP IP ESP32 langsung (jika diatur)
          const httpBase = getDirectHttpBase();
          if (httpBase) {
            fetch(`${httpBase}/api/control`, {
              method: 'POST',
              headers: { 'Content-Type': 'application/json' },
              body: payload
            })
              .then((r) => r.json())
              .then((d) => applyRemoteState(d, true))
              .catch(() => {});
          }

          // 4. Kirim ke USB WebSerial (jika terhubung)
          if (serialWriter) {
            const enc = new TextEncoder();
            serialWriter.write(enc.encode(payload + '\n')).catch(() => {});
          }
        };

        clearTimeout(txThrottle);
        if (immediate) send();
        else txThrottle = setTimeout(send, 40);
      }

      let presenceInterval = null;

      function publishMyCloudPresence() {
        if (!mqttClient || !mqttClient.connected) return;
        const topics = getMqttTopics();
        mqttClient.publish(
          `${topics.presenceBase}/${myClientId}`,
          JSON.stringify({ cid: myClientId, dev: myDeviceLabel, ts: Date.now() })
        );
      }

      function connectMqttBridge() {
        if (typeof window.mqtt === 'undefined') return;
        if (mqttClient) {
          try { mqttClient.end(true); } catch (_) {}
        }
        if (presenceInterval) clearInterval(presenceInterval);

        const url = BROKERS[brokerIdx % BROKERS.length];
        const topics = getMqttTopics();

        mqttClient = window.mqtt.connect(url, {
          clientId: 'Kolimator-' + myClientId,
          clean: true,
          connectTimeout: 5000,
          reconnectPeriod: 4000,
          will: {
            topic: `${topics.presenceBase}/${myClientId}`,
            payload: JSON.stringify({ cid: myClientId, offline: true }),
            qos: 0,
            retain: false
          }
        });

        mqttClient.on('connect', () => {
          mqttClient.subscribe([topics.state, topics.peer, topics.presenceWildcard]);
          publishMyCloudPresence();
          presenceInterval = setInterval(() => {
            publishMyCloudPresence();
            refreshCloudPeersUI();
          }, 8000);
          refreshCloudPeersUI();
          mqttClient.publish(topics.cmd, JSON.stringify({ sync: 1 }));
          logEvent('CLOUD', `Cloud 24/7 aktif (${myDeviceLabel}) — siap tanpa laptop server`);
        });

        mqttClient.on('message', (t, msg) => {
          const topicsNow = getMqttTopics();
          try {
            const parsed = JSON.parse(msg.toString());
            if (t === topicsNow.state) {
              applyRemoteState(parsed, true);
            } else if (t === topicsNow.peer) {
              applyRemoteState(parsed, false);
            } else if (t.startsWith(topicsNow.presenceBase + '/')) {
              if (parsed && parsed.cid) {
                if (parsed.offline) {
                  cloudPeers.delete(parsed.cid);
                } else {
                  const isNewPeer = !cloudPeers.has(parsed.cid) && parsed.cid !== myClientId;
                  cloudPeers.set(parsed.cid, { dev: parsed.dev || 'DEVICE', ts: Date.now() });
                  if (isNewPeer) publishMyCloudPresence();
                }
                refreshCloudPeersUI();
              }
            }
          } catch (_) {}
        });

        mqttClient.on('error', () => { brokerIdx++; });
      }

      el.btnUsbSerial.addEventListener('click', async () => {
        if (!('serial' in navigator)) {
          logEvent('USB', 'Gunakan Chrome/Edge untuk WebSerial');
          return;
        }
        try {
          const port = await navigator.serial.requestPort();
          await port.open({ baudRate: 115200 });
          serialWriter = port.writable.getWriter();
          state.espOnline = true;
          setBadge('live', 'ESP32 Terhubung (USB Serial)');
          transmitState(true);

          const reader = port.readable.getReader();
          const dec = new TextDecoder();
          let buf = '';
          while (true) {
            const { value, done } = await reader.read();
            if (done) break;
            buf += dec.decode(value, { stream: true });
            const lines = buf.split('\n');
            buf = lines.pop();
            for (const line of lines) {
              const trimmed = line.trim();
              if (trimmed.startsWith('{') && trimmed.endsWith('}')) {
                try { applyRemoteState(JSON.parse(trimmed), true); } catch (_) {}
              }
            }
          }
        } catch (_) {}
      });

      // ==================== INTERAKSI UI ====================
      function updateAxisFromUI(axis, val) {
        const v = clamp(Math.round(Number(val) || 0), 0, 90);
        if (el.chkLockHV.checked) {
          state.degH = v;
          state.degV = v;
        } else if (axis === 'H') {
          state.degH = v;
        } else {
          state.degV = v;
        }
        state.source = myDeviceLabel;
        renderAll();
        transmitState(false);
      }

      el.sliderH.addEventListener('input', (e) => updateAxisFromUI('H', e.target.value));
      el.sliderV.addEventListener('input', (e) => updateAxisFromUI('V', e.target.value));

      function bindKnob(knob, axis) {
        let drag = false, sy = 0, sv = 0;
        knob.addEventListener('pointerdown', (e) => {
          drag = true;
          sy = e.clientY;
          sv = axis === 'H' ? state.degH : state.degV;
          knob.setPointerCapture(e.pointerId);
        });
        knob.addEventListener('pointermove', (e) => {
          if (!drag) return;
          updateAxisFromUI(axis, sv + Math.round((sy - e.clientY) * 0.65));
        });
        knob.addEventListener('pointerup', () => { drag = false; });
        knob.addEventListener('pointercancel', () => { drag = false; });
        knob.addEventListener('wheel', (e) => {
          e.preventDefault();
          const cur = axis === 'H' ? state.degH : state.degV;
          updateAxisFromUI(axis, cur + (e.deltaY < 0 ? 2 : -2));
        }, { passive: false });
        knob.addEventListener('keydown', (e) => {
          const cur = axis === 'H' ? state.degH : state.degV;
          if (e.key === 'ArrowUp' || e.key === 'ArrowRight') {
            e.preventDefault();
            updateAxisFromUI(axis, cur + 1);
          } else if (e.key === 'ArrowDown' || e.key === 'ArrowLeft') {
            e.preventDefault();
            updateAxisFromUI(axis, cur - 1);
          }
        });
      }
      bindKnob(el.knobH, 'H');
      bindKnob(el.knobV, 'V');

      document.querySelectorAll('.p-pill').forEach((btn) => {
        btn.addEventListener('click', () => {
          const d = clamp(Number(btn.getAttribute('data-deg')), 0, 90);
          state.degH = d;
          state.degV = d;
          state.source = myDeviceLabel;
          renderAll();
          transmitState(true);
        });
      });

      function toggleLed() {
        state.led = !state.led;
        state.source = myDeviceLabel;
        state.timerSec = (state.led && el.chkAuto30s.checked) ? 30 : 0;
        renderAll();
        transmitState(true);
      }
      el.btnLed.addEventListener('click', toggleLed);

      document.addEventListener('keydown', (e) => {
        if (e.target && (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT')) return;
        if (e.key === 'l' || e.key === 'L') {
          e.preventDefault();
          toggleLed();
        }
      });

      setInterval(() => {
        if (state.led && el.chkAuto30s.checked) {
          if (state.timerSec <= 0) state.timerSec = 30;
          state.timerSec--;
          el.txtTimerLed.textContent = `Auto ${state.timerSec}s`;
          if (state.timerSec <= 0) {
            state.led = false;
            el.txtTimerLed.textContent = 'Auto 30s';
            renderAll();
            transmitState(true);
          }
        } else {
          el.txtTimerLed.textContent = 'Auto 30s';
        }
      }, 1000);

      el.selInvert.addEventListener('change', () => {
        state.inv180 = el.selInvert.value === '180';
        renderAll();
        transmitState(true);
      });

      el.btnConnBadge.addEventListener('click', () => {
        el.advDetails.open = !el.advDetails.open;
      });

      el.btnSyncMqtt.addEventListener('click', () => {
        state.espOnline = false;
        connectMqttBridge();
      });

      el.btnPollHttp.addEventListener('click', () => {
        if (httpTimer) clearInterval(httpTimer);
        const base = getDirectHttpBase();
        if (!base) return;
        const poll = () => {
          fetch(`${base}/api/state`).then((r) => r.json()).then((d) => applyRemoteState(d, true)).catch(() => {});
        };
        poll();
        httpTimer = setInterval(poll, 450);
      });

      function setStageTab(mode) {
        const is3D = mode === '3d';
        const is2D = mode === '2d';
        const isComp = mode === 'comp';

        el.tab3D.classList.toggle('active', is3D);
        el.tab2D.classList.toggle('active', is2D);
        el.tabComp.classList.toggle('active', isComp);
        el.tab3D.setAttribute('aria-selected', String(is3D));
        el.tab2D.setAttribute('aria-selected', String(is2D));
        el.tabComp.setAttribute('aria-selected', String(isComp));

        el.view3DContainer.style.display = is3D ? 'block' : 'none';
        el.view2DContainer.style.display = is2D ? 'flex' : 'none';
        el.viewCompContainer.style.display = isComp ? 'flex' : 'none';
        el.overlay3DTools.style.display = is3D ? 'flex' : 'none';

        if (is3D) {
          initStaggered3DBox();
          if (threeApi) threeApi.resize();
        }
      }

      el.tab3D.addEventListener('click', () => setStageTab('3d'));
      el.tab2D.addEventListener('click', () => setStageTab('2d'));
      el.tabComp.addEventListener('click', () => setStageTab('comp'));

      el.btnToggleLabels.addEventListener('click', () => {
        state.showLabels = !state.showLabels;
        el.btnToggleLabels.textContent = state.showLabels ? 'Label: ON' : 'Label: OFF';
      });

      el.btnToggleCover.addEventListener('click', () => {
        state.solidCover = !state.solidCover;
        el.btnToggleCover.textContent = state.solidCover ? 'Casing Tertutup' : 'Casing Transparan';
        if (threeApi) threeApi.setCoverSolid(state.solidCover);
      });

      el.btnReset3DCam.addEventListener('click', () => {
        if (threeApi) threeApi.resetCam();
      });

      // Boot
      renderAll();
      initStaggered3DBox();

      if (isStaticCloudHost) {
        // Mode Cloud Permanen 24/7 (GitHub Pages / Vercel / Netlify / Firebase): berjalan penuh walau laptop mati!
        inpPublicUrl.value = window.location.href;
        renderQrCode(window.location.href);
        refreshCloudPeersUI();
      } else {
        const autoBase = getDirectHttpBase();
        if (autoBase) {
          el.inpEspHttp.value = autoBase;
          setBadge('live', `ESP32 Lokal (${autoBase})`);
          const poll = () => {
            fetch(`${autoBase}/api/state`).then((r) => r.json()).then((d) => applyRemoteState(d, true)).catch(() => {});
          };
          poll();
          httpTimer = setInterval(poll, 400);
        } else {
          fetchServerInfo();
          connectServerSse();
        }
      }
      connectMqttBridge();
    })();
  </script>
</body>
</html>

)KOLIMATOR_HTML";

// ============================================================================
// PROTOTIPE KOLIMATOR X-RAY OTOMATIS BERBASIS ESP32 (TUTUP KARDUS OTOMATIS)
// Komponen: ESP32 + 4 Servo (Mengarah ke Kanan Semua) + 2 Potensio + 1 LED + Tombol Uji
// Rentang Derajat Penutupan Kolimator: 0 - 90 Derajat (Horizontal & Vertikal)
// Website Dashboard SUDAH TERTANAM LANGSUNG DI DALAM MEMORI FLASH ESP32 (PROGMEM)!
// ============================================================================

// --- KONFIGURASI WIFI ---
// 1. Untuk Simulasi Wokwi: biarkan "Wokwi-GUEST" dan password ""
// 2. Untuk Hardware ESP32 Asli:
//    - Bisa langsung upload tanpa diubah! Jika "Wokwi-GUEST" tidak ditemukan, ESP32 otomatis
//      membuat WiFi Hotspot sendiri: SSID = "Kolimator-XRay-ESP32" | Pass = "12345678"
//      Lalu buka browser ke: http://192.168.4.1
//    - Atau ganti WIFI_SSID & WIFI_PASSWORD di bawah dengan WiFi Rumah / Hotspot HP Anda
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* AP_SSID       = "Kolimator-XRay-ESP32";
const char* AP_PASSWORD   = "12345678";
const int   WIFI_CHANNEL  = 6; // Mempercepat koneksi WiFi virtual Wokwi (<0.5 detik)

// --- KONFIGURASI MQTT LIVE SYNC (Menghubungkan Wokwi <-> Website Real-Time) ---
const char* MQTT_BROKER_1   = "broker.emqx.io";
const char* MQTT_BROKER_2   = "broker.hivemq.com";
const uint16_t MQTT_PORT    = 1883;
const char* TOPIC_STATE     = "kolimator/umpku2026/xray/state";
const char* TOPIC_CMD       = "kolimator/umpku2026/xray/cmd";

// --- DEFINISI PIN ESP32 (Bebas Konflik ADC2 & Strapping Boot) ---
// Sisi Input & Indikator (Header Kiri ESP32)
const int POT_H_PIN    = 34; // Potensiometer Horizontal (ADC1_CH6 - Aman saat WiFi Aktif)
const int POT_V_PIN    = 35; // Potensiometer Vertikal   (ADC1_CH7 - Aman saat WiFi Aktif)
const int BTN_LED_PIN  = 32; // Tombol Tekan Fisik LED di Wokwi (INPUT_PULLUP -> GND)
const int LED_PIN      = 26; // Output LED Kolimator / Modul Relay LED

// Sisi Aktuator 4 Servo Mengarah ke Kanan Semua (Header Kanan ESP32)
const int SERVO_H1_PIN = 18; // Servo Horizontal 1 (Kiri  - Sesuai Arah: 0 -> 90 deg)
const int SERVO_H2_PIN = 19; // Servo Horizontal 2 (Kanan - Dibalik:    90 -> 0 deg / 180 -> 90 deg)
const int SERVO_V1_PIN = 21; // Servo Vertikal 1   (Atas  - Sesuai Arah: 0 -> 90 deg)
const int SERVO_V2_PIN = 22; // Servo Vertikal 2   (Bawah - Dibalik:    90 -> 0 deg / 180 -> 90 deg)

// --- PARAMETER OPERASIONAL KOLIMATOR ---
const int DEG_MIN      = 0;   // 0 derajat penutupan = Kolimator Terbuka Penuh (100 mm)
const int DEG_MAX      = 90;  // 90 derajat penutupan = Kolimator Tertutup Penuh (0 mm)
const int POT_DEADBAND = 58;  // Toleransi noise ADC 12-bit (0..4095) agar Web & Pot tidak bentrok
const int PULSE_MIN_US = 544; // Lebar pulsa minimum presisi servo (0 derajat)
const int PULSE_MAX_US = 2400;// Lebar pulsa maksimum presisi servo (180 derajat)

// --- OBJEK PERANGKAT ---
Servo servoH1;
Servo servoH2;
Servo servoV1;
Servo servoV2;

WiFiClient espWifiClient;
PubSubClient mqttClient(espWifiClient);
WebServer webServer(80);

// --- VARIABEL STATUS SISTEM ---
int degH = 0;                 // Derajat Penutupan Horizontal (0 - 90)
int degV = 0;                 // Derajat Penutupan Vertikal   (0 - 90)
int angleH1 = 0;              // Sudut aktual Servo H1 (Sesuai Arah)
int angleH2 = 90;             // Sudut aktual Servo H2 (Dibalik)
int angleV1 = 0;              // Sudut aktual Servo V1 (Sesuai Arah)
int angleV2 = 90;             // Sudut aktual Servo V2 (Dibalik)
bool ledState = false;        // Status LED Kolimator (OFF / ON)
bool invertMode180 = false;   // false = Dibalik kuadran 90 (90 - deg), true = Dibalik penuh (180 - deg)
String activeSource = "INIT"; // Sumber kontrol terakhir: POT_FISIK, TOMBOL_WOKWI, WEB, SERIAL

int lastRawPotH = -1000;
int lastRawPotV = -1000;
bool potInitialized = false;

// Debounce tombol fisik Wokwi
bool lastBtnReading = HIGH;
bool stableBtnState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_MS = 45;

// Timer koneksi & telemetri
unsigned long lastMqttRetryMs  = 0;
unsigned long lastHeartbeatMs  = 0;
bool useSecondaryBroker        = false;
bool stateDirty                = false;

// ============================================================================
// FUNGSI HELPER KONVERSI & AKTUATOR SERVO (SEMUA SERVO MENGARAH KE KANAN)
// ============================================================================

int derajatKeMicros(int sudut) {
  sudut = constrain(sudut, 0, 180);
  return map(sudut, 0, 180, PULSE_MIN_US, PULSE_MAX_US);
}

int bacaPotStabil(int pin) {
  long total = 0;
  for (int i = 0; i < 16; i++) {
    total += analogRead(pin);
  }
  return (int)(total / 16);
}

void terapkanAktuator() {
  degH = constrain(degH, DEG_MIN, DEG_MAX);
  degV = constrain(degV, DEG_MIN, DEG_MAX);

  // Semua 4 servo fisiknya menghadap ke KANAN:
  // Pasangan Horizontal: H1 sesuai arah (0..90), H2 dibalik agar tutup kardus kanan bergerak berlawanan ke tengah
  angleH1 = degH;
  angleH2 = invertMode180 ? (180 - degH) : (90 - degH);

  // Pasangan Vertikal: V1 sesuai arah (0..90), V2 dibalik agar tutup kardus bawah bergerak berlawanan ke tengah
  angleV1 = degV;
  angleV2 = invertMode180 ? (180 - degV) : (90 - degV);

  servoH1.writeMicroseconds(derajatKeMicros(angleH1));
  servoH2.writeMicroseconds(derajatKeMicros(angleH2));
  servoV1.writeMicroseconds(derajatKeMicros(angleV1));
  servoV2.writeMicroseconds(derajatKeMicros(angleV2));

  digitalWrite(LED_PIN, ledState ? HIGH : LOW);
}

String buatJsonState() {
  int bukaanH_mm = map(90 - degH, 0, 90, 0, 100);
  int bukaanV_mm = map(90 - degV, 0, 90, 0, 100);
  String ipStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();

  String json = "{";
  json += "\"degH\":" + String(degH) + ",";
  json += "\"degV\":" + String(degV) + ",";
  json += "\"h1\":" + String(angleH1) + ",";
  json += "\"h2\":" + String(angleH2) + ",";
  json += "\"v1\":" + String(angleV1) + ",";
  json += "\"v2\":" + String(angleV2) + ",";
  json += "\"led\":" + String(ledState ? 1 : 0) + ",";
  json += "\"inv180\":" + String(invertMode180 ? 1 : 0) + ",";
  json += "\"openH_mm\":" + String(bukaanH_mm) + ",";
  json += "\"openV_mm\":" + String(bukaanV_mm) + ",";
  json += "\"mqtt\":" + String(mqttClient.connected() ? 1 : 0) + ",";
  json += "\"src\":\"" + activeSource + "\",";
  json += "\"ip\":\"" + ipStr + "\",";
  json += "\"uptime\":" + String(millis() / 1000);
  json += "}";
  return json;
}

void cetakStatusSerial() {
  Serial.printf(
    "[%s] Penutupan H:%2d° (H1:%2d° | H2-Balik:%3d°) | V:%2d° (V1:%2d° | V2-Balik:%3d°) | LED:%s\n",
    activeSource.c_str(),
    degH, angleH1, angleH2,
    degV, angleV1, angleV2,
    ledState ? "ON " : "OFF"
  );
}

void kirimStateMqtt() {
  if (mqttClient.connected()) {
    String payload = buatJsonState();
    mqttClient.publish(TOPIC_STATE, payload.c_str(), true);
  }
}

// ============================================================================
// PARSER JSON RINGAN (TANPA LIBRARY TAMBAHAN - ANTI KONFLIK MEMORI)
// ============================================================================

bool ambilIntJson(const String& body, const char* key, int& outVal) {
  String pattern = "\"" + String(key) + "\"";
  int idx = body.indexOf(pattern);
  if (idx < 0) return false;
  int colon = body.indexOf(':', idx + pattern.length());
  if (colon < 0) return false;
  int start = colon + 1;
  while (start < (int)body.length() && (body[start] == ' ' || body[start] == '\t')) start++;
  if (start >= (int)body.length()) return false;

  if (body.substring(start, start + 4) == "true") {
    outVal = 1;
    return true;
  }
  if (body.substring(start, start + 5) == "false") {
    outVal = 0;
    return true;
  }
  int end = start;
  if (body[end] == '-') end++;
  while (end < (int)body.length() && isDigit(body[end])) end++;
  if (end == start) return false;
  outVal = body.substring(start, end).toInt();
  return true;
}

void prosesPerintahJson(const String& payload, const char* defaultSrc) {
  int val = 0;
  bool berubah = false;

  if (ambilIntJson(payload, "sync", val) && val == 1) {
    kirimStateMqtt();
    return;
  }

  if (ambilIntJson(payload, "degH", val)) {
    int targetH = constrain(val, DEG_MIN, DEG_MAX);
    if (targetH != degH) { degH = targetH; berubah = true; }
  }
  if (ambilIntJson(payload, "degV", val)) {
    int targetV = constrain(val, DEG_MIN, DEG_MAX);
    if (targetV != degV) { degV = targetV; berubah = true; }
  }
  if (ambilIntJson(payload, "led", val)) {
    bool targetLed = (val != 0);
    if (targetLed != ledState) { ledState = targetLed; berubah = true; }
  }
  if (ambilIntJson(payload, "ledToggle", val) && val == 1) {
    ledState = !ledState;
    berubah = true;
  }
  if (ambilIntJson(payload, "inv180", val)) {
    bool targetInv = (val != 0);
    if (targetInv != invertMode180) { invertMode180 = targetInv; berubah = true; }
  }

  if (berubah) {
    activeSource = defaultSrc;
    terapkanAktuator();
    cetakStatusSerial();
    kirimStateMqtt();
  }
}

// ============================================================================
// MQTT & HTTP WEBSERVER HANDLERS
// ============================================================================

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  msg.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  prosesPerintahJson(msg, "WEB_MQTT");
}

void tambahHeaderCors() {
  webServer.sendHeader("Access-Control-Allow-Origin", "*");
  webServer.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  webServer.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void setupHttpEndpoints() {
  // Halaman utama "/" menyajikan Website Dashboard Lengkap langsung dari memori Flash ESP32!
  webServer.on("/", HTTP_GET, []() {
    tambahHeaderCors();
    webServer.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  webServer.on("/api/state", HTTP_OPTIONS, []() {
    tambahHeaderCors();
    webServer.send(204);
  });

  webServer.on("/api/state", HTTP_GET, []() {
    tambahHeaderCors();
    webServer.send(200, "application/json", buatJsonState());
  });

  webServer.on("/api/control", HTTP_OPTIONS, []() {
    tambahHeaderCors();
    webServer.send(204);
  });

  webServer.on("/api/control", HTTP_ANY, []() {
    tambahHeaderCors();
    if (webServer.hasArg("plain") && webServer.arg("plain").length() > 0) {
      prosesPerintahJson(webServer.arg("plain"), "WEB_HTTP");
    } else {
      bool changed = false;
      if (webServer.hasArg("h")) { degH = constrain(webServer.arg("h").toInt(), DEG_MIN, DEG_MAX); changed = true; }
      if (webServer.hasArg("v")) { degV = constrain(webServer.arg("v").toInt(), DEG_MIN, DEG_MAX); changed = true; }
      if (webServer.hasArg("led")) { ledState = (webServer.arg("led").toInt() != 0); changed = true; }
      if (webServer.hasArg("toggleLed")) { ledState = !ledState; changed = true; }
      if (webServer.hasArg("inv180")) { invertMode180 = (webServer.arg("inv180").toInt() != 0); changed = true; }
      if (changed) {
        activeSource = "WEB_HTTP";
        terapkanAktuator();
        cetakStatusSerial();
        kirimStateMqtt();
      }
    }
    webServer.send(200, "application/json", buatJsonState());
  });

  webServer.begin();
}

void pastikanMqttTerhubung() {
  if (WiFi.status() != WL_CONNECTED || mqttClient.connected()) return;

  unsigned long now = millis();
  if (now - lastMqttRetryMs < 3500) return;
  lastMqttRetryMs = now;

  const char* broker = useSecondaryBroker ? MQTT_BROKER_2 : MQTT_BROKER_1;
  mqttClient.setServer(broker, MQTT_PORT);
  mqttClient.setCallback(onMqttMessage);
  mqttClient.setBufferSize(512);

  String clientId = "ESP32-Kolimator-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(random(1000, 9999));
  Serial.printf("[MQTT] Menghubungkan ke %s...\n", broker);

  if (mqttClient.connect(clientId.c_str())) {
    Serial.printf("[MQTT] TERHUBUNG ke %s! Topik: %s\n", broker, TOPIC_STATE);
    mqttClient.subscribe(TOPIC_CMD);
    kirimStateMqtt();
  } else {
    Serial.printf("[MQTT] Gagal (rc=%d), mencoba broker cadangan berikutnya...\n", mqttClient.state());
    useSecondaryBroker = !useSecondaryBroker;
  }
}

// ============================================================================
// PEMBACAAN INPUT FISIK (2 POTENSIOMETER, TOMBOL TEKAN WOKWI, & SERIAL)
// ============================================================================

void bacaInputPotensiometer() {
  int rawH = bacaPotStabil(POT_H_PIN);
  int rawV = bacaPotStabil(POT_V_PIN);

  if (!potInitialized) {
    lastRawPotH = rawH;
    lastRawPotV = rawV;
    degH = map(rawH, 0, 4095, DEG_MIN, DEG_MAX);
    degV = map(rawV, 0, 4095, DEG_MIN, DEG_MAX);
    potInitialized = true;
    activeSource = "POT_AWAL";
    terapkanAktuator();
    return;
  }

  bool potChanged = false;

  if (abs(rawH - lastRawPotH) > POT_DEADBAND) {
    lastRawPotH = rawH;
    int newDegH = constrain((int)map(rawH, 0, 4095, DEG_MIN, DEG_MAX), DEG_MIN, DEG_MAX);
    if (newDegH != degH) {
      degH = newDegH;
      potChanged = true;
    }
  }

  if (abs(rawV - lastRawPotV) > POT_DEADBAND) {
    lastRawPotV = rawV;
    int newDegV = constrain((int)map(rawV, 0, 4095, DEG_MIN, DEG_MAX), DEG_MIN, DEG_MAX);
    if (newDegV != degV) {
      degV = newDegV;
      potChanged = true;
    }
  }

  if (potChanged) {
    activeSource = "POT_WOKWI";
    terapkanAktuator();
    cetakStatusSerial();
    stateDirty = true;
  }
}

void bacaTombolTekanWokwi() {
  bool reading = digitalRead(BTN_LED_PIN);
  if (reading != lastBtnReading) {
    lastDebounceTime = millis();
  }
  if ((millis() - lastDebounceTime) > DEBOUNCE_MS) {
    if (reading != stableBtnState) {
      stableBtnState = reading;
      if (stableBtnState == LOW) { // Tombol ditekan (aktif LOW)
        ledState = !ledState;
        activeSource = "TOMBOL_WOKWI";
        terapkanAktuator();
        cetakStatusSerial();
        kirimStateMqtt();
      }
    }
  }
  lastBtnReading = reading;
}

void bacaPerintahSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.startsWith("{")) {
    prosesPerintahJson(cmd, "SERIAL_JSON");
    return;
  }

  cmd.toUpperCase();
  bool changed = false;
  if (cmd.startsWith("H")) {
    degH = constrain(cmd.substring(1).toInt(), DEG_MIN, DEG_MAX);
    changed = true;
  } else if (cmd.startsWith("V")) {
    degV = constrain(cmd.substring(1).toInt(), DEG_MIN, DEG_MAX);
    changed = true;
  } else if (cmd == "LED" || cmd == "L") {
    ledState = !ledState;
    changed = true;
  } else if (cmd == "OPEN") {
    degH = 0; degV = 0; changed = true;
  } else if (cmd == "CLOSE") {
    degH = 90; degV = 90; changed = true;
  } else if (cmd == "STATUS") {
    Serial.println(buatJsonState());
  }

  if (changed) {
    activeSource = "SERIAL";
    terapkanAktuator();
    cetakStatusSerial();
    kirimStateMqtt();
  }
}

// ============================================================================
// SETUP & LOOP UTAMA ESP32
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(150);

  Serial.println("\n============================================================");
  Serial.println("  SISTEM KOLIMATOR X-RAY OTOMATIS ESP32 (TUTUP KARDUS)");
  Serial.println("  4 Servo Mengarah Kanan | Sudut Penutupan: 0 - 90 Derajat");
  Serial.println("============================================================");

  // Konfigurasi resolusi ADC 12-bit (0..4095) & Pin I/O
  analogReadResolution(12);
  pinMode(POT_H_PIN, INPUT);
  pinMode(POT_V_PIN, INPUT);
  pinMode(BTN_LED_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Alokasi 4 Timer PWM Hardware ESP32 untuk 4 Servo
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  servoH1.setPeriodHertz(50);
  servoH2.setPeriodHertz(50);
  servoV1.setPeriodHertz(50);
  servoV2.setPeriodHertz(50);

  servoH1.attach(SERVO_H1_PIN, PULSE_MIN_US, PULSE_MAX_US);
  servoH2.attach(SERVO_H2_PIN, PULSE_MIN_US, PULSE_MAX_US);
  servoV1.attach(SERVO_V1_PIN, PULSE_MIN_US, PULSE_MAX_US);
  servoV2.attach(SERVO_V2_PIN, PULSE_MIN_US, PULSE_MAX_US);

  // Sinkronisasi awal posisi potensiometer
  bacaInputPotensiometer();
  cetakStatusSerial();

  // Koneksi WiFi (Jika SSID adalah Wokwi-GUEST gunakan channel 6 agar cepat di Wokwi)
  WiFi.mode(WIFI_STA);
  if (String(WIFI_SSID) == "Wokwi-GUEST") {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
  } else {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  Serial.printf("[WiFi] Menghubungkan ke '%s'", WIFI_SSID);

  unsigned long startWifi = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startWifi < 4500)) {
    delay(200);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WiFi] TERHUBUNG! Buka Website langsung di IP ESP32: http://");
    Serial.println(WiFi.localIP());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.println("[WiFi] Mode Hotspot Mandiri ESP32 Aktif!");
    Serial.printf("       -> Sambungkan HP/Laptop ke WiFi: %s (Password: %s)\n", AP_SSID, AP_PASSWORD);
    Serial.print("       -> Lalu buka Browser ke: http://");
    Serial.println(WiFi.softAPIP());
  }

  setupHttpEndpoints();
  pastikanMqttTerhubung();
  Serial.println("[READY] Silakan putar Potensio, tekan Tombol LED di Wokwi, atau kendalikan dari Website!");
}

void loop() {
  bacaInputPotensiometer();
  bacaTombolTekanWokwi();
  bacaPerintahSerial();

  webServer.handleClient();

  if (WiFi.status() == WL_CONNECTED) {
    pastikanMqttTerhubung();
    mqttClient.loop();
  }

  // Kirim update MQTT ter-throttle (maks 12x/detik saat potensio diputar cepat) + heartbeat tiap 4 detik
  unsigned long now = millis();
  if (stateDirty && (now - lastHeartbeatMs >= 80)) {
    stateDirty = false;
    lastHeartbeatMs = now;
    kirimStateMqtt();
  } else if (now - lastHeartbeatMs >= 4000) {
    lastHeartbeatMs = now;
    kirimStateMqtt();
  }

  delay(10);
}
