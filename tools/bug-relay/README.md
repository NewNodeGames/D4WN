# D4WN bug relay

Small Cloudflare Worker between D4WN's 🐞 button and Discord, so the webhook address never sits in the (public) code.

1. In Discord: bug-reports forum channel → Edit Channel → Integrations → Webhooks → New Webhook → copy URL.
2. Cloudflare (free account) → Workers → Create → paste `worker.js` → Deploy.
3. Worker → Settings → Variables → add secret `DISCORD_WEBHOOK` = the URL from step 1.
4. Put the worker address into the build: `-DDAW_BUG_RELAY=https://<name>.workers.dev` (CI: repo variable `BUG_RELAY`).

Without a relay, the 🐞 window copies the report and opens Discord instead.
