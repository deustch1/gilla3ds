// ============================================================================
//  Gilla 3DS game server  -  runs for free on Cloudflare Workers (+ one Durable Object)
//
//  It is a "relay + referee":
//    * there are several separate rooms of 6 players; a new player is put in the first room with space
//    * every 3DS connects with a WebSocket to  wss://<your-worker>/ws
//    * each 3DS sends its own pose ~15x a second; the server bundles everybody's poses into
//      one snapshot and sends it back ~15x a second
//    * everybody starts in the HANGOUT (just a place to be, no rounds).  A player who walks into the portal in the
//      game sends 'G' 1 and is queued.  When 2 or more are queued the server runs a short countdown, then the round
//      clock (intermission -> round -> end) for the QUEUED players only, picks the monster, and keeps track of who is
//      alive.  Everybody else stays in the hangout.  When the round ends everybody is back in the hangout.
//    * rips and throws are small one-shot events that the monster's 3DS sends
//
//  Nothing runs while nobody is playing (a Durable Object sleeps and costs nothing).
//
//  Message layout (all binary).  POSE = 36 bytes, see main.c "ONLINE, part 2".
//    client -> server : 'P' POSE | 'G' 1/0 (join / leave the queue) | 'R' victim | 'H' victim vx vy vz (i16 x100) | 'p' seqLo seqHi | 'V' seq predLo predHi index data... | 'B' ball flags pos(6) vel(6)
//    server -> client : 'W' id proto | 'T' snapshot | 'R' victim by | 'H' victim vx vy vz | 'p' seq | 'F' | 'V' sender seq predLo predHi index data...
//    snapshot 'T'     : [0]'T' [1]phase [2,3]round [4]monster [5]flags(bit0 = monster won)
//                       [6,7]time left in 1/10 s [8]presentMask [9]aliveMask [10]seed [11]count [12]playMask (queued / in the round)
//                       then count x ( id, POSE[36] )
// ============================================================================

const MAX_PLAYERS = 6;
const POSE_LEN = 36;
const PROTO = 1;
const TICK_MS = 66;               // snapshot rate (~15 per second)
const MIN_PLAYERS = 2;
const QUEUE_MS = 15000;              // countdown once 2 or more players are queued
const INTERMISSION_MS = 8000;
const ROUND_MS = 75000;
const END_MS = 5000;
const ROUNDS_PER_MAP = 5;         // after this many rounds on one map the players in the queue vote again
const SILENT_MS = 8000;           // a 3DS that sends nothing for this long is dropped

const WAIT = 0, INTER = 1, RUN = 2, END = 3;

const UPDATE_URL = "https://github.com/deustch1/gilla3ds/releases/download/release/gilla3ds.cia";   // the .cia the in-game updater installs

// The newest game version.  Every time you publish a new .cia: upload it to the GitHub release FIRST, then add 1 here
// (and GAME_VERSION in main.c must already be that number in the build you published).
const LATEST_VERSION = 8;

const MAX_ROOMS = 8;              // how many separate 6-player rooms exist (8 rooms = 48 players)

function registry(env) { return env.REGISTRY.get(env.REGISTRY.idFromName("main")); }

// the owner's page: the browser asks for a password, which must match the ADMIN_KEY secret set in Cloudflare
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
  const rows = await (await registry(env).fetch("https://reg/list")).json();
  const esc = (t) => String(t).replace(/[&<>"']/g, (c) => "&#" + c.charCodeAt(0) + ";");
  const when = (ms) => new Date(ms).toISOString().slice(0, 16).replace("T", " ");
  const html = '<!doctype html><meta name="viewport" content="width=device-width"><title>Gilla 3DS players</title>' +
    "<h1>Players (" + rows.length + ")</h1><table border=1 cellpadding=6><tr><th>Game ID<th>Username<th>First seen (UTC)<th>Last seen (UTC)</tr>" +
    rows.map((r) => "<tr><td>G-" + (1000 + r.id) + "<td>" + esc(r.name || "(none)") + "<td>" + when(r.first) + "<td>" + when(r.last) + "</tr>").join("") +
    "</table>";
  return new Response(html, { headers: { "content-type": "text/html; charset=utf-8", "cache-control": "no-store" } });
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (url.pathname === "/admin") return adminPage(request, env);
    if (url.pathname === "/ws") {
      if (request.headers.get("Upgrade") !== "websocket") {
        return new Response("This is the Gilla 3DS game server. Start the game on your 3DS and pick ONLINE.\n", { status: 426 });
      }
      // a private code = its own room, only for people who type the same code (never filled with strangers)
      const code = (url.searchParams.get("code") || "").toUpperCase().replace(/[^A-Z0-9]/g, "").slice(0, 6);
      if (code) return env.ROOM.get(env.ROOM.idFromName("private-" + code)).fetch(request);
      // put the player in the first room that still has space (room 1 fills first, then room 2, ...)
      let chosen = 0;
      for (let i = 0; i < MAX_ROOMS; i++) {
        try {
          const r = await env.ROOM.get(env.ROOM.idFromName("room-" + i)).fetch("https://room/status");
          if (parseInt(await r.text(), 10) < MAX_PLAYERS) { chosen = i; break; }
        } catch (e) { /* ignore, try the next room */ }
      }
      // (if every room is full the player goes to room 0, which tells the game "full")
      return env.ROOM.get(env.ROOM.idFromName("room-" + chosen)).fetch(request);
    }
    // ---- in-game updater: the 3DS downloads the .cia from the GitHub release through this server ----
    if (url.pathname === "/update/file") {
      let r;
      try { r = await fetch(UPDATE_URL, { redirect: "follow", headers: { "user-agent": "gilla3ds-server" } }); }
      catch (e) { return new Response("could not reach GitHub\n", { status: 502 }); }
      if (!r.ok) { try { await r.body.cancel(); } catch (e) {} return new Response("no .cia in the release yet\n", { status: r.status === 404 ? 404 : 502 }); }
      const data = await r.arrayBuffer();                         // buffered, so the answer has a Content-Length
      return new Response(data, { headers: { "content-type": "application/octet-stream", "cache-control": "no-store" } });
    }
    if (url.pathname === "/version") {
      return new Response(String(LATEST_VERSION) + "\n", { headers: { "content-type": "text/plain" } });
    }
    if (url.pathname === "/status") {
      let out = "Gilla 3DS game server\n";
      for (let i = 0; i < MAX_ROOMS; i++) {
        try {
          const r = await env.ROOM.get(env.ROOM.idFromName("room-" + i)).fetch("https://room/status");
          out += "room " + (i + 1) + ": " + (await r.text()) + " / " + MAX_PLAYERS + " players\n";
        } catch (e) {}
      }
      return new Response(out, { headers: { "content-type": "text/plain" } });
    }
    return new Response("Gilla 3DS game server is running.\n", { headers: { "content-type": "text/plain" } });
  },
};

function popcount(x) { let n = 0; while (x) { n += x & 1; x >>= 1; } return n; }

// every console that has ever been online, and the username it owns (kept forever in the free SQLite storage)
export class Registry {
  constructor(state) {
    this.sql = state.storage.sql;
    this.sql.exec("CREATE TABLE IF NOT EXISTS players (id INTEGER PRIMARY KEY AUTOINCREMENT, dev TEXT UNIQUE NOT NULL, " +
                  "name TEXT NOT NULL DEFAULT '', namekey TEXT UNIQUE, first INTEGER, last INTEGER)");
    this.sql.exec("CREATE TABLE IF NOT EXISTS friends (a INTEGER NOT NULL, b INTEGER NOT NULL, PRIMARY KEY (a, b))");
  }

  // friendships: a row (a, b) means "a added b".  Both rows = friends.
  id(dev) { const r = this.sql.exec("SELECT id FROM players WHERE dev = ?", dev || "").toArray()[0]; return r ? r.id : 0; }

  friend(dev, other, add) {
    const a = this.id(dev), b = this.id(other);
    if (!a || !b || a === b) return;
    if (add) this.sql.exec("INSERT OR IGNORE INTO friends (a, b) VALUES (?, ?)", a, b);
    else this.sql.exec("DELETE FROM friends WHERE (a = ? AND b = ?) OR (a = ? AND b = ?)", a, b, b, a);
  }

  // for everybody in a room: how each one stands with each other one (0 none, 1 asked, 2 was asked, 3 friends, 4 unknown)
  rel(devs) {
    const ids = devs.map((d) => this.id(d));
    const has = (a, b) => this.sql.exec("SELECT 1 AS x FROM friends WHERE a = ? AND b = ?", a, b).toArray().length > 0;
    return ids.map((a) => ids.map((b, j) => {
      if (devs[j] === null) return 0;
      if (!b) return 4;
      if (!a || a === b) return 0;
      return (has(a, b) ? 1 : 0) + (has(b, a) ? 2 : 0);
    }));
  }

  async fetch(request) {
    const path = new URL(request.url).pathname;
    if (path === "/friend") {
      const { dev, other, add, devs } = await request.json();
      if (other) this.friend(dev, other, add);
      return Response.json(this.rel(devs));
    }
    if (path === "/list") {
      return Response.json(this.sql.exec("SELECT id, name, first, last FROM players ORDER BY last DESC LIMIT 1000").toArray());
    }
    const { dev, name } = await request.json();
    return Response.json(this.login(dev, name, Date.now()));
  }

  login(dev, name, now) {
    const find = () => this.sql.exec("SELECT id, name FROM players WHERE dev = ?", dev).toArray()[0];
    if (!find()) this.sql.exec("INSERT INTO players (dev, first, last) VALUES (?, ?, ?)", dev, now, now);
    const me = find();
    this.sql.exec("UPDATE players SET last = ? WHERE id = ?", now, me.id);
    if (!name) return { status: 0, name: me.name };
    // spaces and punctuation don't count, so "REVVZ 2" or "REVVZ.2" can't copy "REVVZ2"
    const key = name.replace(/[^A-Z0-9]/g, "");
    if (!key) return { status: 2, name: me.name };
    const owner = this.sql.exec("SELECT id FROM players WHERE namekey = ?", key).toArray()[0];
    if (owner && owner.id !== me.id) return { status: 1, name: me.name };
    this.sql.exec("UPDATE players SET name = ?, namekey = ? WHERE id = ?", name, key, me.id);   // the old name is freed
    return { status: 0, name };
  }
}

export class Room {
  constructor(state, env) {
    this.env = env;
    this.ticks = 0;
    this.slots = new Array(MAX_PLAYERS).fill(null);   // { id, ws, pose, seen }
    this.timer = null;
    this.resetRound();
  }

  resetRound() {
    this.phase = WAIT;
    this.round = 0;
    this.monster = 255;
    this.alive = 0;
    this.present = 0;
    this.play = 0;                 // who is queued / in the round (bit per player)
    this.phaseEnd = 0;
    this.monsterWon = 0;
    this.seed = 0;
    this.map = 0;                  // 0 = backrooms, 1 = school
    this.roundsLeft = 0;           // rounds left on this map (0 = the next round starts with a vote)
    this.votes = new Array(MAX_PLAYERS).fill(0);   // 0 none, 1 backrooms, 2 school
    this.sand = 0;                 // players who are in the sandbox (bit per player)
  }

  async fetch(request) {
    if (request.headers.get("Upgrade") !== "websocket") {      // not a player: the Worker is asking how many are in this room
      return new Response(String(popcount(this.present)));
    }
    const pair = new WebSocketPair();
    const client = pair[0];
    const server = pair[1];
    server.accept();
    server.binaryType = "arraybuffer";

    const id = this.slots.findIndex((s) => s === null);
    if (id < 0) {
      try { server.send(new Uint8Array([0x46])); } catch (e) {}   // 'F' = full
      try { server.close(1013, "full"); } catch (e) {}
      return new Response(null, { status: 101, webSocket: client });
    }

    const p = { id, ws: server, pose: null, seen: Date.now() };
    this.slots[id] = p;
    this.present |= 1 << id;
    this.alive &= ~(1 << id);                   // a new player starts in the hangout
    this.play &= ~(1 << id);

    server.addEventListener("message", (ev) => this.onMessage(p, ev.data));
    server.addEventListener("close", () => this.drop(p));
    server.addEventListener("error", () => this.drop(p));
    try { server.send(new Uint8Array([0x57, id, PROTO, LATEST_VERSION])); } catch (e) {}   // 'W' = welcome

    if (!this.timer) this.timer = setInterval(() => this.tick(), TICK_MS);
    return new Response(null, { status: 101, webSocket: client });
  }

  drop(p) {
    if (this.slots[p.id] !== p) return;
    this.slots[p.id] = null;
    for (const s of this.slots) if (s && s.rel) s.rel[p.id] = 0;        // the next player in this seat starts fresh
    this.present &= ~(1 << p.id);
    this.alive &= ~(1 << p.id);
    this.play &= ~(1 << p.id);
    this.votes[p.id] = 0;
    this.sand &= ~(1 << p.id);
    try { p.ws.close(1000, "bye"); } catch (e) {}
    if (this.present === 0) {                 // empty room: go back to sleep
      if (this.timer) { clearInterval(this.timer); this.timer = null; }
      this.resetRound();
    }
  }

  onMessage(p, data) {
    if (!(data instanceof ArrayBuffer)) return;
    const b = new Uint8Array(data);
    if (b.length < 1 || b.length > 300) return;      // (voice packets are ~245 bytes, everything else is small)
    p.seen = Date.now();
    switch (b[0]) {
      case 0x4E:                                           // 'N' console(8) name: claim a username
        if (b.length >= 9 && b.length <= 21) this.login(p, b);
        break;
      case 0x41: {                                         // 'A' player add(1/0): friend request / accept / remove
        const now = Date.now();
        const o = b.length === 3 && b[1] < MAX_PLAYERS ? this.slots[b[1]] : null;
        if (o && o !== p && p.dev && o.dev && now - (p.lastFriend || 0) >= 500) {
          p.lastFriend = now;
          this.friends(p.dev, o.dev, b[2] === 1);
        }
        break;
      }
      case 0x50:                                           // 'P' pose
        if (b.length === 1 + POSE_LEN) p.pose = b.slice(1);
        break;
      case 0x47:                                           // 'G' walk into the portal: join / leave the queue (only between rounds)
        if (b.length >= 2 && (this.phase === WAIT || this.phase === END)) {
          if (b[1]) this.play |= 1 << p.id; else { this.play &= ~(1 << p.id); this.votes[p.id] = 0; }
        }
        break;
      case 0x53:                                           // 'S' walk into / out of the sandbox (1 / 0)
        if (b.length >= 2) { if (b[1]) this.sand |= 1 << p.id; else this.sand &= ~(1 << p.id); }
        break;
      case 0x4D:                                           // 'M' map vote (1 = backrooms, 2 = school): only queued players, only before a vote round
        if (b.length >= 2 && this.phase === WAIT && this.roundsLeft <= 0 && ((this.play >> p.id) & 1)) this.votes[p.id] = (b[1] === 2) ? 2 : (b[1] === 1 ? 1 : 0);
        break;
      case 0x52:                                           // 'R' rip: only the monster, only during a round
        if (b.length >= 2) this.onRip(p, b[1], b.length >= 3 ? (b[2] & 1) : 0);   // b[2] = 1: a hammer smash
        break;
      case 0x48:                                           // 'H' throw: pass it on to the victim
        if (b.length === 8 && b[1] < MAX_PLAYERS && ((p.id === this.monster && this.phase === RUN) || this.sandbox2(p.id, b[1]))) {
          const v = this.slots[b[1]];
          if (v && v !== p) { try { v.ws.send(b); } catch (e) {} }
        }
        break;
      case 0x70:                                           // 'p' ping: echo
        if (b.length <= 8) { try { p.ws.send(b); } catch (e) {} }
        break;
      case 0x42: {                                         // 'B' football state: pass it on to everybody else
        if (b.length !== 15 || b[1] > 13) break;
        const now = Date.now();
        if (!p.lastBall) p.lastBall = new Array(16).fill(0);
        if (now - p.lastBall[b[1]] < 30) break;            // at most ~30 updates a second per ball
        p.lastBall[b[1]] = now;
        const out = new Uint8Array(16);                    // 'B' sender id flags pos(6) vel(6)
        out[0] = 0x42;
        out[1] = p.id;
        out.set(b.subarray(1), 2);
        for (const s of this.slots) if (s && s !== p) { try { s.ws.send(out); } catch (e) {} }
        break;
      }
      case 0x56: {                                         // 'V' voice: hand it to everybody else right away
        if (b.length < 6 || b[4] === 0xff) break;          // (names only come from the server, so nobody can fake one)
        const now = Date.now();
        if (now - (p.lastVoice || 0) < 25) break;          // at most ~40 packets a second per player
        p.lastVoice = now;
        const out = new Uint8Array(b.length + 1);          // 'V' sender seq predictor(2) index data...
        out[0] = 0x56;
        out[1] = p.id;
        out.set(b.subarray(1), 2);
        for (const s of this.slots) if (s && s !== p) { try { s.ws.send(out); } catch (e) {} }
        break;
      }
    }
  }

  async login(p, b) {
    const now = Date.now();
    if (now - (p.lastLogin || 0) < 1000) return;
    p.lastLogin = now;
    const dev = Array.from(b.subarray(1, 9), (x) => x.toString(16).padStart(2, "0")).join("");
    if (/^0+$/.test(dev)) return;
    const name = String.fromCharCode(...b.subarray(9)).toUpperCase().replace(/[^ -~]/g, "").trim();
    let res = { status: 3, name: "" };
    try {
      res = await (await registry(this.env).fetch("https://reg/login", { method: "POST", body: JSON.stringify({ dev, name }) })).json();
    } catch (e) {}
    if (this.slots[p.id] !== p) return;                  // left while we were asking
    if (res.status !== 3) { p.name = res.name; p.dev = dev; }
    const out = new Uint8Array(2 + res.name.length);
    out[0] = 0x6e;                                       // 'n' status name
    out[1] = res.status;
    for (let i = 0; i < res.name.length; i++) out[2 + i] = res.name.charCodeAt(i);
    try { p.ws.send(out); } catch (e) {}
    this.sendNames();
    await this.friends();
  }

  // ask the account list how everybody here stands with each other (after doing one friend change, if given)
  async friends(dev, other, add) {
    const seats = this.slots.slice();
    const devs = seats.map((s) => (s ? s.dev || "" : null));
    let rel;
    try {
      rel = await (await registry(this.env).fetch("https://reg/friend", { method: "POST", body: JSON.stringify({ dev, other, add, devs }) })).json();
    } catch (e) { return; }
    seats.forEach((s, i) => { if (s && this.slots[i] === s) s.rel = rel[i].map((v, j) => (this.slots[j] === seats[j] ? v : 0)); });
    this.sendFriends();
  }

  sendFriends() {                                        // 'a' one byte per seat
    for (const s of this.slots) if (s && s.rel) { try { s.ws.send(new Uint8Array([0x61, ...s.rel])); } catch (e) {} }
  }

  sendNames() {                                          // same shape the game already reads: 'V' id 0 0 0 0xFF name
    for (const s of this.slots) {
      if (!s || !s.name) continue;
      const out = new Uint8Array(6 + s.name.length);
      out.set([0x56, s.id, 0, 0, 0, 0xff]);
      for (let i = 0; i < s.name.length; i++) out[6 + i] = s.name.charCodeAt(i);
      for (const o of this.slots) if (o && o !== s) { try { o.ws.send(out); } catch (e) {} }
    }
  }

  sandbox2(a, b) { return ((this.sand >> a) & 1) === 1 && ((this.sand >> b) & 1) === 1; }   // both of them are in the sandbox

  onRip(p, victim, kind) {
    if (victim >= MAX_PLAYERS || victim === p.id) return;
    if (this.sandbox2(p.id, victim)) {                    // the sandbox has no rounds: anybody can rip anybody there
      if (!this.slots[victim]) return;
    } else {
      if (p.id !== this.monster || this.phase !== RUN) return;
      if (!this.slots[victim] || !((this.alive >> victim) & 1)) return;
      this.alive &= ~(1 << victim);
    }
    const msg = new Uint8Array([0x52, victim, p.id, kind ? 1 : 0]);
    for (const s of this.slots) if (s && s !== p) { try { s.ws.send(msg); } catch (e) {} }
  }

  // ---- the round clock ------------------------------------------------------
  startRound(now, redraw) {
    if (!redraw) {
      if (this.roundsLeft <= 0) {                // time for a new map: count the votes (a tie or no votes = random)
        let c1 = 0, c2 = 0;
        for (let i = 0; i < MAX_PLAYERS; i++) if ((this.play >> i) & 1) { if (this.votes[i] === 1) c1++; else if (this.votes[i] === 2) c2++; }
        this.map = c1 > c2 ? 0 : (c2 > c1 ? 1 : Math.floor(Math.random() * 2));
        this.roundsLeft = ROUNDS_PER_MAP;
        this.votes.fill(0);
      }
      this.roundsLeft--;
    }
    const ids = [];
    for (let i = 0; i < MAX_PLAYERS; i++) if ((this.play >> i) & 1) ids.push(i);
    this.round = (this.round + 1) & 0xffff;
    this.monster = ids[Math.floor(Math.random() * ids.length)];
    this.alive = this.play;
    this.monsterWon = 0;
    this.seed = Math.floor(Math.random() * 256);
    this.phase = INTER;
    this.phaseEnd = now + INTERMISSION_MS;
  }

  toWait() {
    this.phase = WAIT;
    this.monster = 255;
    this.alive = this.play;
    this.phaseEnd = 0;
  }

  endRound(now, monsterWon) {
    this.phase = END;
    this.monsterWon = monsterWon ? 1 : 0;
    this.phaseEnd = now + END_MS;
  }

  stepRound(now) {
    const n = popcount(this.play);               // only queued players count for a round
    switch (this.phase) {
      case WAIT:
        this.alive = this.play;
        this.monster = 255;
        if (n >= MIN_PLAYERS) {
          if (!this.phaseEnd) this.phaseEnd = now + QUEUE_MS;      // start the countdown
          else if (now >= this.phaseEnd) this.startRound(now);
        } else this.phaseEnd = 0;
        break;
      case INTER:
        if (n < MIN_PLAYERS) this.toWait();
        else if (!((this.play >> this.monster) & 1)) this.startRound(now, true);   // the monster left: draw again (same round, same map)
        else if (now >= this.phaseEnd) { this.phase = RUN; this.phaseEnd = now + ROUND_MS; }
        break;
      case RUN: {
        if (n < MIN_PLAYERS) { this.toWait(); break; }
        if (!((this.play >> this.monster) & 1)) { this.endRound(now, false); break; }   // monster left: runners win
        const runners = this.alive & this.present & ~(1 << this.monster);
        if (runners === 0) this.endRound(now, true);
        else if (now >= this.phaseEnd) this.endRound(now, false);
        break;
      }
      case END:
        if (now >= this.phaseEnd) {                                          // stay in the game: the next round starts right away
          this.play &= this.present;                                        // (people who left are dropped, everybody else stays queued)
          if (popcount(this.play) >= MIN_PLAYERS) { if (this.roundsLeft <= 0) this.toWait(); else this.startRound(now); }   // after 5 rounds: back to the hangout for a vote
          else this.toWait();                                               // fewer than 2 left: back to the hangout until more join
        }
        break;
    }
  }

  // ---- 15x a second ---------------------------------------------------------
  tick() {
    const now = Date.now();
    for (const s of this.slots) {
      if (s && now - s.seen > SILENT_MS) this.drop(s);          // a 3DS that went to sleep / lost wifi
    }
    if (this.present === 0) return;
    this.stepRound(now);
    if (++this.ticks % 30 === 0) { this.sendNames(); this.sendFriends(); }   // every 2 s, so players who just joined see names and friends

    let count = 0;
    for (const s of this.slots) if (s && s.pose) count++;
    const left = this.phaseEnd ? Math.max(0, Math.min(65535, Math.ceil((this.phaseEnd - now) / 100))) : 0;
    const msg = new Uint8Array(13 + count * (1 + POSE_LEN) + 5);
    msg[0] = 0x54;                                // 'T'
    msg[1] = this.phase;
    msg[2] = this.round & 255;
    msg[3] = (this.round >> 8) & 255;
    msg[4] = this.monster;
    msg[5] = this.monsterWon & 1;
    msg[6] = left & 255;
    msg[7] = (left >> 8) & 255;
    msg[8] = this.present;
    msg[9] = this.alive;
    msg[10] = this.seed;
    msg[11] = count;
    msg[12] = this.play;
    let off = 13;
    for (const s of this.slots) {
      if (s && s.pose) { msg[off++] = s.id; msg.set(s.pose, off); off += POSE_LEN; }
    }
    let v1 = 0, v2 = 0;
    for (let i = 0; i < MAX_PLAYERS; i++) { if (this.votes[i] === 1) v1++; else if (this.votes[i] === 2) v2++; }
    msg[off++] = 0x58;                            // 'X' extra: map, voting?, rounds left, votes
    msg[off++] = (this.map & 1) | ((this.phase === WAIT && this.roundsLeft <= 0) ? 2 : 0) | (Math.max(0, Math.min(7, this.roundsLeft)) << 2);
    msg[off++] = v1;
    msg[off++] = v2;
    msg[off++] = this.sand;                       // who is in the sandbox
    for (const s of this.slots) if (s) { try { s.ws.send(msg); } catch (e) {} }
  }
}
