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
const LATEST_VERSION = 7;

const MAX_ROOMS = 8;              // how many separate 6-player rooms exist (8 rooms = 48 players)

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (url.pathname === "/ws") {
      if (request.headers.get("Upgrade") !== "websocket") {
        return new Response("This is the Gilla 3DS game server. Start the game on your 3DS and pick ONLINE.\n", { status: 426 });
      }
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

export class Room {
  constructor(state, env) {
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
        if (b.length < 6) break;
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
