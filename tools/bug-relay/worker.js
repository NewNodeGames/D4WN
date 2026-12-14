// D4WN bug-report relay (Cloudflare Worker). D4WN posts {title, body, name, version, os, log} here; the worker
// opens a new thread in the Discord bug-reports forum. The webhook stays secret (env.DISCORD_WEBHOOK), mentions are
// switched off, sizes are capped, and each address may send a few reports per hour.
const seen = new Map();   // ip -> [timestamps] (per worker instance; enough to stop casual spam)

export default {
  async fetch(req, env) {
    if (req.method !== "POST") return new Response("D4WN bug relay", { status: 200 });
    const ip = req.headers.get("CF-Connecting-IP") || "?";
    const now = Date.now(), hour = 3600_000;
    const list = (seen.get(ip) || []).filter(t => now - t < hour);
    if (list.length >= 5) return new Response("too many reports, try again later", { status: 429 });
    list.push(now); seen.set(ip, list);

    let r;
    try { r = await req.json(); } catch { return new Response("bad request", { status: 400 }); }
    const clip = (s, n) => String(s || "").replace(/@(everyone|here)/g, "@​$1").slice(0, n);
    const title = clip(r.title, 80).trim();
    const body = clip(r.body, 1500).trim();
    if (!title || !body) return new Response("title and text needed", { status: 400 });

    const lines = [
      body,
      "",
      `**From:** ${clip(r.name, 40) || "anonymous"}`,
      `**D4WN:** ${clip(r.version, 20)}  ·  **OS:** ${clip(r.os, 60)}`,
    ];
    const log = clip(r.log, 1200);
    if (log) lines.push("```\n" + log + "\n```");

    const res = await fetch(env.DISCORD_WEBHOOK + "?wait=true", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        thread_name: `D4WN · ${title}`.slice(0, 100),
        content: lines.join("\n").slice(0, 1990),
        allowed_mentions: { parse: [] },
      }),
    });
    return new Response(res.ok ? "ok" : "discord said " + res.status, { status: res.ok ? 200 : 502 });
  },
};
