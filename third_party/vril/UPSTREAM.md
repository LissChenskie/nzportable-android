# Vril source snapshot

Upstream: https://github.com/nzp-team/vril-engine

Revision: `7a31c3d7eb4bd9db87e295932a0f092a69495d5b`.

Local additions on top of this revision: collision attachment builtins
(collision_attach/detach/update, builtins 524-526) ported from upstream
nzp-team/vril-engine main; lenient nzp_hudconfig.
Protocol 20 server/client message layer (svc 60-65, equipment/bank/inventory/locker, powerup icon stat)
merged from upstream; the Android-only svc_playerstate moved from 60 to 70 and NET_PROTOCOL_VERSION to 6.
Inventory/bank/locker HUD panels are parsed but not drawn yet.

This directory contains the platform independent C sources, SDL platform, license,
README and desktop makefile needed by the Android port. Other console backends
and binary test reference images are not vendored. Android-specific changes are
guarded by `PLATFORM_ANDROID`; the GLU perspective call uses the engine's existing
local implementation.

Android renderer, lifecycle and touch code live in `android/native` at repository
root. SDL2 and SDL_mixer are fetched separately at the exact revisions in
`dependencies.lock.json`.

Original copyright notices are preserved. See `LICENSE` (GPL version 2 or later,
where indicated in source file notices).
