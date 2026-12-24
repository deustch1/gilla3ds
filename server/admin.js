// Banning + phone-friendly admin page.  It sits on top of worker.js, which stays as it is.
import base, { Room as BaseRoom, Registry as BaseRegistry } from "./worker.js";

const FOREVER = 0xffffffff;
const DURATIONS = [["3600", "1 hour"], ["86400", "1 day"], ["604800", "1 week"], ["2592000", "30 days"], ["forever", "Forever"]];
const ACTIONS = ["unban", "mod", "unmod", ...DURATIONS.map((d) => d[0])];
const registry = (env) => env.REGISTRY.get(env.REGISTRY.idFromName("main"));
const ask = async (env, path, body) =>
  (await registry(env).fetch("https://reg" + path, { method: "POST", body: JSON.stringify(body) })).json();

export class Registry extends BaseRegistry {
  constructor(state) {
    super(state);
    this.sql.exec("CREATE TABLE IF NOT EXISTS bans (id INTEGER PRIMARY KEY, until INTEGER NOT NULL, offline INTEGER NOT NULL)");
    this.sql.exec("CREATE TABLE IF NOT EXISTS mods (id INTEGER PRIMARY KEY)");
  }

  async fetch(request) {
    const path = new URL(request.url).pathname;
    if (path === "/bancheck") {                       // seconds left for one console (0 = not banned)
      const { dev } = await request.json();
      const r = this.sql.exec("SELECT b.until, b.offline FROM bans b JOIN players p ON p.id = b.id WHERE p.dev = ?", dev).toArray()[0];
      let secs = 0;
      if (r) secs = r.until === 0 ? FOREVER : Math.max(0, Math.ceil((r.until - Date.now()) / 1000));
      const mod = this.sql.exec("SELECT m.id FROM mods m JOIN players p ON p.id = m.id WHERE p.dev = ?", dev).toArray().length > 0;
      return Response.json({ secs, offline: secs ? r.offline : 0, mod });
    }
    if (path === "/ban") {
      const { id, time, offline } = await request.json();
      if (time === "mod") this.sql.exec("INSERT OR IGNORE INTO mods (id) VALUES (?)", id);
      else if (time === "unmod") this.sql.exec("DELETE FROM mods WHERE id = ?", id);
      else if (time === "unban") this.sql.exec("DELETE FROM bans WHERE id = ?", id);
      else {
        const until = time === "forever" ? 0 : Date.now() + Number(time) * 1000;
        this.sql.exec("INSERT OR REPLACE INTO bans (id, until, offline) VALUES (?, ?, ?)", id, until, offline ? 1 : 0);
      }
      return Response.json({ ok: true });
    }
    if (path === "/players") {
      return Response.json(this.sql.exec("SELECT p.id, p.name, p.last, b.until, b.offline, m.id AS mod FROM players p " +
        "LEFT JOIN mods m ON m.id = p.id LEFT JOIN bans b ON b.id = p.id ORDER BY p.last DESC LIMIT 1000").toArray());
    }
    return super.fetch(request);
  }
}

export class Room extends BaseRoom {
  // 'K' offline seconds(4 bytes): tells the game it is banned (0 seconds = not banned)
  sendBan(p, ban) {
    const out = new Uint8Array(6);
    out[0] = 0x4b;
    out[1] = ban.offline;
    new DataView(out.buffer).setUint32(2, ban.secs, true);
    try { p.ws.send(out); } catch (e) {}
  }

  kick(p, ban) {
    if (p.banned) return;
    p.banned = true;
    this.play &= ~(1 << p.id);
    this.sendBan(p, ban);
    setTimeout(() => this.drop(p), 1000);             // give the game a moment to read the message
  }

  onMessage(p, data) {
    if (p.banned) return;
    if (data instanceof ArrayBuffer && data.byteLength === 2 && new Uint8Array(data)[0] === 0x5a) {   // 'Z' hack switches
      p.seen = Date.now();
      if (p.mod) { p.hacks = new Uint8Array(data)[1]; this.sendMods(); }
      return;
    }
    super.onMessage(p, data);
    if (data instanceof ArrayBuffer && data.byteLength === 2 && new Uint8Array(data)[0] === 0x53) {   // sandbox map: 1 backrooms, 2 school
      p.sbx = new Uint8Array(data)[1];
      this.sendMaps();
    }
  }

  // 'Q' which players are in the school sandbox
  sendMaps() {
    let school = 0;
    for (const s of this.slots) if (s && s.sbx === 2) school |= 1 << s.id;
    for (const s of this.slots) if (s) { try { s.ws.send(new Uint8Array([0x51, school])); } catch (e) {} }
  }

  async login(p, b) {
    const now = Date.now();
    if (now - (p.lastCheck || 0) < 1000) return;
    p.lastCheck = now;
    const dev = Array.from(b.subarray(1, 9), (x) => x.toString(16).padStart(2, "0")).join("");
    let ban = null;
    try { ban = await ask(this.env, "/bancheck", { dev }); } catch (e) {}
    if (this.slots[p.id] !== p) return;
    if (ban && ban.secs) return this.kick(p, ban);
    if (ban) this.sendBan(p, ban);                    // lifts an old offline block
    await super.login(p, b);
    if (ban && this.slots[p.id] === p) { p.mod = ban.mod; this.sendMods(); }
  }

  tick() {
    super.tick();
    if (this.ticks && this.ticks % 75 === 0) this.checkBans();   // about every 5 seconds
  }

  async checkBans() {
    for (const p of this.slots.slice()) {
      if (!p || !p.dev || p.banned) continue;
      try {
        const ban = await ask(this.env, "/bancheck", { dev: p.dev });
        if (this.slots[p.id] !== p) continue;
        if (ban.secs) this.kick(p, ban);
        else { p.mod = ban.mod; if (!p.mod) p.hacks = 0; }
      } catch (e) {}
    }
    this.sendMods();
  }

  // 'O' are-you-a-mod, who-has-god-mode
  sendMods() {
    this.sendMaps();
    let god = 0;
    for (const s of this.slots) if (s && s.mod && (s.hacks & 16)) god |= 1 << s.id;
    for (const s of this.slots) if (s) { try { s.ws.send(new Uint8Array([0x4f, s.mod ? 1 : 0, god])); } catch (e) {} }
  }

  onRip(p, victim, kind) {
    const v = this.slots[victim];
    if (v && v.mod && (v.hacks & 16)) return;
    if (v && this.sandbox2(p.id, victim) && p.sbx !== v.sbx) return;   // different sandbox maps
    super.onRip(p, victim, kind);
  }

  startRound(now, redraw) {
    super.startRound(now, redraw);
    const want = this.slots.filter((s) => s && s.mod && (s.hacks & 32) && ((this.play >> s.id) & 1));
    if (want.length) this.monster = want[Math.floor(Math.random() * want.length)].id;
  }
}

const esc = (t) => String(t).replace(/[&<>"']/g, (c) => "&#" + c.charCodeAt(0) + ";");

function left(until) {
  if (until === 0) return "forever";
  const m = Math.ceil((until - Date.now()) / 60000);
  return m >= 1440 ? Math.ceil(m / 1440) + " days left" : m >= 60 ? Math.ceil(m / 60) + " hours left" : m + " min left";
}

async function adminPage(request, env) {
  if (!env.ADMIN_KEY) return new Response("Set a secret called ADMIN_KEY in Cloudflare first.\n", { status: 503 });
  let pass = "";
  try {
    const got = atob((request.headers.get("Authorization") || "").replace(/^Basic /, ""));
    pass = got.slice(got.indexOf(":") + 1);
  } catch (e) {}
  if (pass !== env.ADMIN_KEY) {
    return new Response("Password needed.\n", { status: 401, headers: { "WWW-Authenticate": 'Basic realm="Gilla 3DS admin"' } });
  }
  const url = new URL(request.url);
  if (request.method === "POST") {
    if (request.headers.get("Origin") !== url.origin) return new Response("Blocked.\n", { status: 403 });
    const f = await request.formData();
    const time = String(f.get("time"));
    if (ACTIONS.includes(time))
      await ask(env, "/ban", { id: Number(f.get("id")), time, offline: f.get("offline") === "1" });
    return new Response(null, { status: 303, headers: { Location: "/admin" } });
  }
  const rows = await ask(env, "/players", {});
  const options = DURATIONS.map((d) => `<option value="${d[0]}">${d[1]}</option>`).join("");
  const cards = rows.map((r) => {
    const banned = r.until !== null && (r.until === 0 || r.until > Date.now());
    const action = banned
      ? `<p class="red">BANNED, ${left(r.until)}${r.offline ? " (offline too)" : ""}</p><button name="time" value="unban">Unban</button>`
      : `<select name="time">${options}</select><label><input type="checkbox" name="offline" value="1"> Also block offline play</label><button class="ban">Ban</button>`;
    return `<form method="post" data-k="${esc((r.name + " g-" + (1000 + r.id)).toLowerCase())}" onsubmit="return confirm('Are you sure?')">` +
      `<b>${esc(r.name || "(no name)")}</b> <small>G-${1000 + r.id}</small><br><small>Last seen ${new Date(r.last).toISOString().slice(0, 16).replace("T", " ")} UTC</small>` +
      `<input type="hidden" name="id" value="${r.id}">${action}` +
      (r.mod ? `<button name="time" value="unmod">Remove mod</button>` : `<button name="time" value="mod">Make mod</button>`) + `</form>`;
  }).join("");
  const html = `<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Gilla 3DS admin</title>
<style>
body{font:16px system-ui,sans-serif;margin:0 auto;padding:12px;max-width:520px;background:#14120b;color:#f5e9b8}
form{background:#2b2717;border-radius:12px;padding:14px;margin:10px 0}
input[type=search],select,button{box-sizing:border-box;width:100%;min-height:46px;font-size:16px;border-radius:8px;border:0;padding:0 10px;margin-top:10px}
label{display:block;padding:12px 0 2px}input[type=checkbox]{width:20px;height:20px;vertical-align:middle}
button{background:#ffdb40;color:#14120b;font-weight:bold}.ban{background:#e8473c;color:#fff}.red{color:#ff7b70;font-weight:bold}
</style>
<h2>Players (${rows.length})</h2><input type="search" placeholder="Search name or ID" oninput="for(const f of document.forms)f.hidden=!f.dataset.k.includes(this.value.toLowerCase())">${cards}`;
  return new Response(html, { headers: { "content-type": "text/html; charset=utf-8", "cache-control": "no-store" } });
}

export default {
  async fetch(request, env) {
    if (new URL(request.url).pathname === "/admin") return adminPage(request, env);
    return base.fetch(request, env);
  },
};
