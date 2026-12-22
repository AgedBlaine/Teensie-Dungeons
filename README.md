# Teensie Dungeons

Download the Windows player ZIP from [GitHub Releases](https://github.com/AgedBlaine/Teensie-Dungeons/releases), extract the folder and open **Teensie Dungeons.exe**. Use **Solo Play** or **Host Game** directly from the menu. Windows co-op uses Steam friends lobbies with development App ID 480. See the [player guide](Cpp/Guide.txt) and [C++ build instructions](Cpp/README.md). The Caddy instructions below apply to the original browser prototype.

## Original browser prototype

A turn-based co-op dice crawler for one to four players. This installation shares the Foundry Caddy HTTPS listener on port 443 at `/teensie/`. Node 22 or newer runs the game server. No npm installation is required.

## Play

On the host Windows PC, double-click **Play.cmd**. It checks Caddy and the game backend, starts them if needed and opens the game in your Windows default HTTPS browser. Brave and other supported Chromium browsers use a dedicated game profile that maps the public IP to loopback for local room creation. The browser validates the public certificate. Other browsers open the public URL through Windows without that mapping and may be unable to host rooms. Keep the complete room URL to rejoin the same run.

- Your current Rabbit Knight has a gold ring. The party acts from front to back, then surviving goblins attack. Swap the active knight with another living knight once per turn by clicking that knight. Swaps change rank immediately and turn order next round.
- Hover over a goblin to see its intended target. The shield number shows armor. Armor absorbs damage before HP. Knights at zero HP sit out until camp, stew, or a floor transition revives them.
- Drag a die to a skill or click a die followed by a card. The die symbol in the formula stands for the value rolled. Choose a glowing target to commit. Click any slotted die to take it back. Loose dice can be rerolled once per turn.
- Sword Slash accepts any die. The two front knights get +2 damage. Guard gives armor from an even die. First Aid heals a wounded teammate with an odd die. Smash needs one die of 4 or higher plus another die.
- Each knight has a separate 4×4 backpack. Drag to move items, press R to rotate while dragging, or select an item and press Rotate. Equipment bonuses apply while packed. Use a consumable on your turn.
- End Turn passes play. Defeat the goblins to draw a card. Each floor includes two fights, two random noncombat encounters and the Goblin King. Descending heals the party and strengthens enemies. The gear menu has sound and restart controls.

## Co-op

Select the party button near the coins and choose **Copy invite link**. Send the full HTTPS URL privately, including the part after `#`. Internet players need the host's existing port 443 forwarding to Caddy. Keep the backend port closed to the network. Opening the link in another tab in the host profile tests local co-op. The first four connections get one knight each. The earliest remaining player runs any open seats. Up to four extra viewers can watch and take free seats as players leave.

Only local connections through Caddy can create rooms. Anyone with the invite can join an existing room. There are no accounts or individual revocation. Start a new room to change invites. The server removes rooms after one hour empty. Stopping the backend clears all runs. Closing the game window leaves the backend running.

## HTTPS maintenance

The launcher reads the public IPv4 address from Foundry's `Config/options.json`. A change of public IP requires updating the Foundry proxy configuration, restarting the game backend and reopening the dedicated browser. The same Caddy process serves Foundry. Keep it running for both sites. No additional router forwarding is required if Foundry already works from the internet over 443.

The active site in Foundry’s `Config/https/Caddyfile` imports the installed `Teensie.caddy`. That installed fragment contains a private proxy key. Keep it and Caddy’s live configuration private. The game directory contains only a template. The original site was saved as `Caddyfile.before-teensie`. The installer is for the original configuration only. To remove the game route, remove the import, retain the Foundry handler and validate and reload Caddy using Foundry's public IP environment variable.

The game binds to `127.0.0.1:34173` and requires the proxy key, HTTPS forwarding and the expected host. Caddy strips cookies before forwarding. Foundry and Teensie still share a browser origin. Keep game assets trusted. Run `Start-Teensie.ps1 -CheckOnly` to check startup and HTTPS without launching a browser.

## Development

Run `node --test test.mjs` to check game rules and dice orientation. The Node server owns room state, validates actions and streams updates. Clients replay each physics seed for animation and settle to the server's results.

- `server.mjs` handles static files, rooms, seats and automatic enemy turns.
- `public/game.js` holds the shared rules. `public/physics.js` runs a fixed-step rigid-body simulation.
- `public/cube.js` projects the die faces. `public/dice.js` handles dragging, spring motion and rolling.
- `public/app.js` handles combat, backpack and encounter screens.
- The original generated illustrations are in `public/art`. Vendored cannon-es, Lilita One and Nunito are under `public/vendor` with their licenses.
