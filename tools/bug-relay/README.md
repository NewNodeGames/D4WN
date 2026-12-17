# D4WN bug relay

Small Cloudflare Worker between D4WN's 🐞 button and Discord, so the webhook address never sits in the (public) code.

1. In Discord: bug-reports forum channel → Edit Channel → Integrations → Webhooks → New Webhook → copy URL.
2. Cloudflare (free account) → Workers → Create → paste `worker.js` → Deploy.
3. Worker → Settings → Variables → add secret `DISCORD_WEBHOOK` = the URL from step 1.
4. Put the worker address into the build: `-DDAW_BUG_RELAY=https://<name>.workers.dev` (CI: repo variable `BUG_RELAY`).

Without a relay, the 🐞 window copies the report and opens Discord instead.

## SHARE (4AM and K1T presets)

The same worker takes `/share`: the SHARE button sends the panel picture and the preset file, the worker posts both into
the presets channel (a forum channel gets one thread per sound, a text channel a plain post).

1. Easiest: homepage repo -> Actions -> "D4WN share setup" (needs the secret CLOUDFLARE_API_TOKEN there). It finds the presets forum, makes the posts 4AM and K1T, a webhook, and deploys this worker. By hand instead:
2. Worker → Settings → Variables → add secret `DISCORD_PRESETS_WEBHOOK` = that URL.
3. Paste the new `worker.js` and deploy.

Without it, SHARE saves the picture and the file to Documents/D4WN/Shared and opens Discord.
