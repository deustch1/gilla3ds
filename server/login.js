// Admin page with a password box.  Everything else is still handled by worker.js.
import game from "./worker.js";
export { Room, Registry } from "./worker.js";

const esc = (t) => String(t).replace(/[&<>"']/g, (c) => "&#" + c.charCodeAt(0) + ";");
const when = (ms) => new Date(ms).toISOString().slice(0, 16).replace("T", " ");

function page(body, status = 200) {
  const html = '<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">' +
    "<title>Gilla 3DS admin</title><style>body{font-family:sans-serif;margin:16px}input,button{font-size:18px;padding:10px;margin:4px 0}" +
    "table{border-collapse:collapse}td,th{border:1px solid #888;padding:6px}div{overflow-x:auto}</style>" + body;
  return new Response(html, { status, headers: { "content-type": "text/html; charset=utf-8", "cache-control": "no-store" } });
}

const form = (note) => "<h1>Gilla 3DS admin</h1>" + (note ? "<p><b>" + note + "</b></p>" : "") +
  '<form method="post" action="/admin"><input type="password" name="password" placeholder="Password" required autofocus> ' +
  "<button>Log in</button></form>";

async function admin(request, env) {
  if (!env.ADMIN_KEY) return page("<p>Set a secret called ADMIN_KEY in Cloudflare first.</p>", 503);
  if (request.method !== "POST") return page(form(""));
  let pass = "";
  try { pass = String((await request.formData()).get("password") || ""); } catch (e) {}
  if (pass !== env.ADMIN_KEY) return page(form("Wrong password."), 401);
  const reg = env.REGISTRY.get(env.REGISTRY.idFromName("main"));
  const rows = await (await reg.fetch("https://reg/list")).json();
  return page("<h1>Players (" + rows.length + ")</h1><div><table><tr><th>Game ID<th>Username<th>First seen (UTC)<th>Last seen (UTC)</tr>" +
    rows.map((r) => "<tr><td>G-" + (1000 + r.id) + "<td>" + esc(r.name || "(none)") + "<td>" + when(r.first) + "<td>" + when(r.last) + "</tr>").join("") +
    "</table></div>");
}

export default {
  async fetch(request, env, ctx) {
    if (new URL(request.url).pathname === "/admin") return admin(request, env);
    return game.fetch(request, env, ctx);
  },
};
