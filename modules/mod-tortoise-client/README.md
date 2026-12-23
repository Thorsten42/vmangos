# mod-tortoise-client

What the 1.18.1 client and its addons ask of the server and no other module answers: chat commands of TortoiseWoW
that the core does not have, and addon requests. Ported from the VMaNGOS port `Thorsten42/vmangos` (branch
`tortoise-1181`), where they are core code; the behaviour is TortoiseWoW's.

## Chat commands (`mod_tortoise_client.cpp`)

| Command | Who | What |
| --- | --- | --- |
| `.queststatuses` | players | Sends the quests the character has turned in to the client's addons, as addon messages `TWQUEST\t<id> <id> ...` of at most about 2000 characters. The last message is shorter than that (maybe empty): the addons take it as the end of the list. A repeatable quest is not in the list. |
| `.radio <1\|2>` | players | The client's Everlook Broadcasting Co. radio: plays the station's music for this player alone. |
| `.account email <old> <new> <new>` | players | Changes the account's email address. The old one has to match (case aside), the new one is given twice. |
| `.guild leader [name]` | developers, console | Makes the character (named, else selected) the leader of its guild; the old leader becomes an officer. |

`.account email` and `.guild leader` join the core's `.account` and `.guild` commands.

The client's ClassicAPI sends `.queststatuses` in the universal language when the character enters the world, before
the client knows its race. The core refuses chat in that language; `WorldSession::HandleChatMessageOpcode` lets a chat
command through there (chat itself stays refused). That rule is in the core, not in this module.

## Addon requests (`mod_tortoise_client_addons.cpp`)

Addon messages `<prefix>\t<request>` in guild, party or raid chat (`PLAYERHOOK_ON_ADDON_MESSAGE`). A request that is
answered here is not passed on to the guild or group.

| Request | Answer |
| --- | --- |
| `TW_TIME` | `TW_TIME\t<hour>:<minute>`, the server's local time. The client's clock shows the difference to its own. |
| `TW_UI\tREQUEST_PLAYER_CHALLENGES;<guid>` | `RESPONSE_PLAYER_CHALLENGES\t<guid>:<mask>` for a visible player on the same map: one bit per leveling challenge in the client's order (asked through `mod_challenge_modes_api.h`). Used by the target frame and the tooltip. |
| `TW_CHAT_MSG_WHISPER<Name>\t<text>` | Reaches `Name` alone, as `TW_CHAT_MSG_WHISPER\t\t<text>` from the sender. The client asks another one for its talents, transmogs or a linked spell's tooltip this way. A player the sender cannot see is not found (`Error:CantFindPlayer:<Name>`). |
| `TWT_UDTSv4` (`_TM` tank mode, `limit=<n>`) | `TWT \tTWTv4=<name>:<tanking>:<threat>:<percent>:<melee>;...` for the selected elite in combat, to the requester alone, for the TWThreat addon. Not answered for a game master or a player without a group. |

## Config

`mod-tortoise-client.Enable` (default 1).

Not tested in game.
