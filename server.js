/**
 * Server Multi-Device Real-Time Kolimator X-Ray ESP32
 * - Melayani Website di Localhost (8090), Wi-Fi LAN (0.0.0.0:8090), dan Tunnel HTTPS Publik (Cloudflare)
 * - Menyinkronkan kontrol secara real-time antar HP, Laptop, Tablet, dan ESP32 (via SSE + REST + MQTT)
 */
const http = require('http');
const fs = require('fs');
const path = require('path');
const os = require('os');
const { spawn } = require('child_process');

const PORT = Number(process.env.PORT || 8090);
const WEB_DIR = path.join(__dirname, 'web');

// State bersama lintas perangkat (HP <-> Laptop <-> ESP32)
let sharedState = {
  degH: 0,
  degV: 0,
  led: 0,
  inv180: 0,
  src: 'SERVER',
  sender: 'init',
  seq: 1,
  updatedAt: Date.now()
};

let publicTunnelUrl = '';
let backupTunnelUrl = '';
const sseClients = new Map(); // id -> { res, device, ua }

function getLanIps() {
  const nets = os.networkInterfaces();
  const ips = [];
  for (const name of Object.keys(nets)) {
    for (const net of nets[name] || []) {
      if (net.family === 'IPv4' && !net.internal && !net.address.startsWith('169.254.')) {
        ips.push(net.address);
      }
    }
  }
  return ips;
}

function broadcastSse(eventObj) {
  const payload = `data: ${JSON.stringify(eventObj)}\n\n`;
  for (const [id, client] of sseClients.entries()) {
    try {
      client.res.write(payload);
    } catch (_) {
      sseClients.delete(id);
    }
  }
}

function getDeviceList() {
  const list = [];
  for (const [, c] of sseClients.entries()) {
    list.push(c.device || 'Perangkat');
  }
  return list;
}

function broadcastPresence() {
  broadcastSse({
    type: 'presence',
    count: sseClients.size,
    devices: getDeviceList(),
    publicUrl: publicTunnelUrl || backupTunnelUrl,
    backupUrl: backupTunnelUrl,
    lanIps: getLanIps(),
    port: PORT
  });
}

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.jpeg': 'image/jpeg',
  '.ico': 'image/x-icon'
};

const server = http.createServer((req, res) => {
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type');

  if (req.method === 'OPTIONS') {
    res.writeHead(204);
    res.end();
    return;
  }

  const parsedUrl = new URL(req.url, `http://${req.headers.host || 'localhost'}`);
  const pathname = parsedUrl.pathname;

  // 1. Endpoint Info Akses Multi-Device (URL Publik HTTPS, Backup HTTPS, IP LAN, Jumlah Device)
  if (pathname === '/api/info' && req.method === 'GET') {
    const lanIps = getLanIps();
    res.writeHead(200, {
      'Content-Type': 'application/json; charset=utf-8',
      'Cache-Control': 'no-store, no-cache, must-revalidate'
    });
    res.end(JSON.stringify({
      publicUrl: publicTunnelUrl || backupTunnelUrl,
      cloudflareUrl: publicTunnelUrl,
      backupUrl: backupTunnelUrl,
      lanUrls: lanIps.map((ip) => `http://${ip}:${PORT}`),
      localUrl: `http://localhost:${PORT}`,
      connectedCount: sseClients.size,
      devices: getDeviceList(),
      state: sharedState
    }));
    return;
  }

  // 2. Endpoint Stream Real-Time Server-Sent Events (SSE) untuk HP & Laptop
  if (pathname === '/api/events' && req.method === 'GET') {
    const clientId = parsedUrl.searchParams.get('cid') || Math.random().toString(36).slice(2, 10);
    const deviceName = parsedUrl.searchParams.get('dev') || 'Perangkat Web';

    res.writeHead(200, {
      'Content-Type': 'text/event-stream; charset=utf-8',
      'Cache-Control': 'no-cache, no-transform',
      'Connection': 'keep-alive',
      'X-Accel-Buffering': 'no'
    });

    sseClients.set(clientId, { res, device: deviceName });

    // Kirim state awal ke device yang baru bergabung
    res.write(`data: ${JSON.stringify({ type: 'state', ...sharedState })}\n\n`);
    broadcastPresence();

    req.on('close', () => {
      sseClients.delete(clientId);
      broadcastPresence();
    });
    return;
  }

  // 3. Endpoint GET State (Kompatibel dengan format ESP32)
  if (pathname === '/api/state' && req.method === 'GET') {
    res.writeHead(200, { 'Content-Type': 'application/json; charset=utf-8' });
    res.end(JSON.stringify({
      ...sharedState,
      connectedCount: sseClients.size
    }));
    return;
  }

  // 4. Endpoint POST / GET Control dari HP, Laptop, atau ESP32
  if (pathname === '/api/control') {
    let body = '';
    req.on('data', (chunk) => {
      if (body.length < 8192) body += chunk;
    });
    req.on('end', () => {
      try {
        const incoming = body ? JSON.parse(body) : {};
        if (typeof incoming.degH === 'number') {
          sharedState.degH = Math.max(0, Math.min(90, Math.round(incoming.degH)));
        }
        if (typeof incoming.degV === 'number') {
          sharedState.degV = Math.max(0, Math.min(90, Math.round(incoming.degV)));
        }
        if (typeof incoming.led !== 'undefined') {
          sharedState.led = incoming.led ? 1 : 0;
        }
        if (typeof incoming.ledToggle !== 'undefined' && incoming.ledToggle) {
          sharedState.led = sharedState.led ? 0 : 1;
        }
        if (typeof incoming.inv180 !== 'undefined') {
          sharedState.inv180 = incoming.inv180 ? 1 : 0;
        }
        if (typeof incoming.src === 'string' && incoming.src.trim()) {
          sharedState.src = incoming.src.trim().slice(0, 24);
        }
        if (typeof incoming.sender === 'string') {
          sharedState.sender = incoming.sender.slice(0, 32);
        }
        sharedState.seq += 1;
        sharedState.updatedAt = Date.now();

        broadcastSse({
          type: 'state',
          ...sharedState
        });
      } catch (_) {}

      res.writeHead(200, { 'Content-Type': 'application/json; charset=utf-8' });
      res.end(JSON.stringify(sharedState));
    });
    return;
  }

  // 5. Static File Server dari folder ./web
  let reqFile = pathname === '/' ? '/index.html' : pathname;
  const safePath = path.normalize(path.join(WEB_DIR, reqFile));
  if (!safePath.startsWith(WEB_DIR)) {
    res.writeHead(403);
    res.end('Forbidden');
    return;
  }

  fs.readFile(safePath, (err, content) => {
    if (err) {
      res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
      res.end('Not Found');
      return;
    }
    const ext = path.extname(safePath).toLowerCase();
    res.writeHead(200, {
      'Content-Type': MIME[ext] || 'application/octet-stream',
      'Cache-Control': 'no-cache'
    });
    res.end(content);
  });
});

// Heartbeat SSE setiap 20 detik agar koneksi tunnel Cloudflare & browser HP tetap hidup
setInterval(() => {
  for (const [id, client] of sseClients.entries()) {
    try {
      client.res.write(': keepalive\n\n');
    } catch (_) {
      sseClients.delete(id);
    }
  }
}, 20000);

function startCloudflareTunnel() {
  const candidates = [
    path.join(os.homedir(), '.cloudflared', 'bin', 'cloudflared.exe'),
    'cloudflared'
  ];
  const bin = candidates.find((p) => p === 'cloudflared' || fs.existsSync(p));
  if (!bin) return;

  try {
    const cf = spawn(bin, ['tunnel', '--url', `http://127.0.0.1:${PORT}`, '--no-autoupdate'], {
      stdio: ['ignore', 'pipe', 'pipe'],
      windowsHide: true
    });

    const parseLog = (chunk) => {
      const text = chunk.toString();
      const match = text.match(/https:\/\/[a-z0-9-]+\.trycloudflare\.com/i);
      if (match && match[0] !== publicTunnelUrl) {
        publicTunnelUrl = match[0];
        console.log(`[PUBLIC HTTPS 1 - CLOUDFLARE] ${publicTunnelUrl}`);
        fs.writeFileSync(
          path.join(__dirname, 'PUBLIC_URL.txt'),
          `UTAMA: ${publicTunnelUrl}\nCADANGAN: ${backupTunnelUrl}\n`,
          'utf-8'
        );
        broadcastPresence();
      }
    };

    cf.stdout.on('data', parseLog);
    cf.stderr.on('data', parseLog);
    cf.on('close', () => {
      publicTunnelUrl = '';
      setTimeout(startCloudflareTunnel, 3500);
    });
    cf.on('error', () => {});
  } catch (_) {}
}

function startBackupSshTunnel() {
  // Tunnel HTTPS cadangan (localhost.run via OpenSSH bawaan Windows) jika ISP HP memblokir trycloudflare.com
  try {
    const ssh = spawn(
      'ssh',
      [
        '-o', 'StrictHostKeyChecking=no',
        '-o', 'UserKnownHostsFile=NUL',
        '-o', 'ServerAliveInterval=30',
        '-R', `80:127.0.0.1:${PORT}`,
        'nokey@localhost.run'
      ],
      { stdio: ['ignore', 'pipe', 'pipe'], windowsHide: true }
    );

    const parseSsh = (chunk) => {
      const text = chunk.toString();
      const match = text.match(/https:\/\/[a-z0-9-]+\.lhr\.life/i);
      if (match && match[0] !== backupTunnelUrl) {
        backupTunnelUrl = match[0];
        console.log(`[PUBLIC HTTPS 2 - CADANGAN ANTI-BLOKIR ISP] ${backupTunnelUrl}`);
        fs.writeFileSync(
          path.join(__dirname, 'PUBLIC_URL.txt'),
          `UTAMA: ${publicTunnelUrl}\nCADANGAN: ${backupTunnelUrl}\n`,
          'utf-8'
        );
        broadcastPresence();
      }
    };

    ssh.stdout.on('data', parseSsh);
    ssh.stderr.on('data', parseSsh);
    ssh.on('close', () => {
      backupTunnelUrl = '';
      setTimeout(startBackupSshTunnel, 5000);
    });
    ssh.on('error', () => {});
  } catch (_) {}
}

server.listen(PORT, '0.0.0.0', () => {
  const ips = getLanIps();
  console.log('==============================================================');
  console.log('  SERVER MULTI-DEVICE KOLIMATOR X-RAY ESP32 AKTIF!');
  console.log(`  - Akses Laptop Ini   : http://localhost:${PORT}`);
  ips.forEach((ip) => {
    console.log(`  - Akses Wi-Fi Sama   : http://${ip}:${PORT}`);
  });
  console.log('  - Menyiapkan 2 Jalur Link HTTPS Publik untuk HP...');
  console.log('==============================================================');
  startCloudflareTunnel();
  startBackupSshTunnel();
});
