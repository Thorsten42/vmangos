# mod-bg-queue

Battleground queue from the client's minimap addon, without a battlemaster (needs core API minor 46).

The addon sends `TW_BGQueue <name>` as an addon message on guild chat (`PlayerScript::OnAddonMessage`).
The module answers in this order:

- in combat: notification "You cannot to queue for battlegrounds while in combat.";
- in a battleground: "You cannot to queue for battlegrounds while in a battleground.";
- dead or a ghost: "You cannot queue for battlegrounds while dead.";
- being teleported: system message "You do not meet the conditions to queue for battlegrounds.";
- otherwise, if the message names `Warsong`, `Arathi`, `Alterac`, `Sunnyglade` or `Arena`: the battleground
  entry point is set to where the player stands and the battleground list of every named type is sent
  with the player's own guid. The join from that window is a portal join for the core: it checks the entry
  point (same map, within 50 yd), then queues as a battlemaster would.

`Arena` is battleground type 4 and `Sunnyglade` type 5. A module type opens only when a module registered
it (`mod-arena` registers 4; nothing registers 5 yet): otherwise nothing is sent (detail log line). A player
below the minimum level gets the window with no instances, and the join is refused by the core.

The message text and the checks follow TortoiseWoW `ChatHandler.cpp` (TW_BGQueue). Its
`SetBGQueueAllowed(true)` flag is not kept: it only widens the battlemaster-guid check of the join, and the
join from this window carries the player's own guid, which never reaches that check.

Config: `mod-bg-queue.Enable` (default 1).
