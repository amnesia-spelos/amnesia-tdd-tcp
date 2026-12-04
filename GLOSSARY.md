# External Game Interaction

This context covers communication through which external applications observe or control Amnesia: The Dark Descent.

## Language

**Game Interaction Protocol**:
The versioned language exchanged between the game and independently developed external applications.
_Avoid_: TCP protocol, socket protocol

**Protocol Version**:
A compatible edition of the Game Interaction Protocol selected for a Session.
_Avoid_: Schema version, client version

**Build Version**:
The version of this game executable, identified by this repository's release tags. Distinct from the Protocol Version and from Frictional Games' Amnesia version.
_Avoid_: Game version, Amnesia version

**Capability**:
An optional area of Game Interaction Protocol behavior explicitly selected for a Session.
_Avoid_: Feature flag, extension

**Privileged Capability**:
A Capability that permits unusually broad or sensitive changes to game state and requires explicit authorization.
_Avoid_: Admin mode, trusted command

**Peer**:
An external application instance participating in the Game Interaction Protocol.
_Avoid_: Client, connection

**Authoritative Peer**:
The Peer permitted to issue Commands that change game state. At most one Peer is authoritative at a time.
_Avoid_: Controller, host

**Observing Peer**:
A Peer permitted to inspect game state and receive Events but not change game state.
_Avoid_: Spectator, read-only client

**Session**:
A Peer’s continuous participation in the Game Interaction Protocol from successful negotiation until disconnection.
_Avoid_: Connection

**Authority Grant**:
The explicit permission that makes one Peer the Authoritative Peer for its Session.
_Avoid_: Ownership, lock

**Command**:
A request from a Peer to inspect or change game state.
_Avoid_: Instruction, request

**Request Identifier**:
A value chosen by a Peer that uniquely identifies a Command within its Session.
_Avoid_: Command tag, correlation ID

**Response**:
The game’s outcome for a Command.
_Avoid_: Reply, result

**Command Outcome**:
The stable success or failure classification carried by a Response, optionally accompanied by human-readable detail.
_Avoid_: Error message, status text

**Event**:
A game occurrence reported to Peers independently of a Command.
_Avoid_: Notification, message

**Event Subscription**:
A Session’s negotiated selection of Event categories it will receive.
_Avoid_: Filter, listener

**Snapshot**:
A consistent representation of the game state exposed to a Peer when it joins an active game.
_Avoid_: Initial state, full Event history

**State Update**:
A replaceable report of currently exposed game state, for which a newer value supersedes an undelivered older value.
_Avoid_: Event, update event

**Custom Story**:
A player-installed story with its own maps and start position, started from the beginning rather than resumed from a save.
_Avoid_: Mod, campaign

**Main Story**:
The game's own story, started from the beginning from its configured start map rather than resumed from a save.
_Avoid_: Main game, base game, campaign, new game

**Custom Story Identifier**:
The installed folder name that uniquely identifies a Custom Story, as opposed to its possibly duplicated display name. For a Custom Story subscribed through Steam Workshop, this is its Workshop item number.
_Avoid_: Story name, story title

**Chat Author**:
Display text attributing a Chat Entry, without asserting an authenticated player identity.
_Avoid_: Username, user identity

**Chat Entry**:
An ephemeral Chat Author and message pair shown in the game's chat log, each part optionally shown in a Chat Color instead of its default.
_Avoid_: Stored message, chat history

**Chat Color**:
A Peer-chosen display color for the Chat Author or the message of a Chat Entry.
_Avoid_: Player color, name color

**Chat Log**:
The bounded, transient view of recent Chat Entries for the current menu or game context.
_Avoid_: Chat history, message archive

**Chat Composer**:
The temporary input mode in which the local player writes a Chat Entry while ordinary game controls are suppressed without pausing the game.
_Avoid_: Chat box, console

**Peer Setting**:
A string option a Peer announces with a Setting Key and a default value, shown in the game's options while its Session lasts, and remembered by the game across Sessions once the player changes it.
_Avoid_: Client config, plugin setting, client option

**Setting Key**:
The Peer-chosen value that uniquely identifies a Peer Setting across every Peer and Session, under which the game stores its value.
_Avoid_: Setting name, setting ID

**Avatar**:
An in-world stand-in whose Pose is driven by a Peer rather than by local input or AI. An Avatar belongs to its Session rather than to a map, and a Session may drive several Avatars.
_Avoid_: Remote player, ghost, puppet, other player

**Avatar Identifier**:
A Peer-chosen value that uniquely identifies an Avatar within a Session.
_Avoid_: Player name, entity name

**Pose**:
The feet position, body yaw, camera pitch, crouch, raised lantern, and lean of the local player or an Avatar at a moment in time.
_Avoid_: Transform, position update

**Peer-Driven Entity**:
A map-placed entity whose motion a Peer supplies in place of local physics, and which the local player cannot interact with while it lasts. It belongs to its Session.
_Avoid_: Remote hold, locked entity, puppet prop

**Dormant Avatar**:
An Avatar whose latest Pose belongs to a different map than the local one, and which is therefore neither visible nor collidable until a Pose for the local map arrives.
_Avoid_: Hidden avatar, inactive avatar

**Map Path**:
The path that names a map to Peers: the map file the game loaded, relative to the game's install folder, so it is the same on every installation however the map was entered. A map in a Custom Story subscribed through Steam Workshop is instead named relative to the Workshop folder, under a `workshop/` prefix.
_Avoid_: Map file, map identifier

**Map Visit**:
One continuous stretch of play on a loaded map. It starts when the game loads a map, starts a story, or loads a save, even onto the map already loaded, and it ends at the next such start or on a return to the main menu. A death, or a map change to the map already loaded, continues the same Map Visit. Every entity reported to Peers, and every Peer-Driven Entity, belongs to one Map Visit.
_Avoid_: Map load, level session

**Map Script**:
The script file with the same name as a map, stored beside it, that the game runs for that map.
_Avoid_: Level script, map code, hps

**Included Script**:
A script file whose text a Map Script, or another Included Script, pulls in with `#include`. It is not itself a Map Script.
_Avoid_: Header, library, module

**Shared Enemy**:
An enemy that is one threat to every player on a map: one game simulates it, and every other game drives a copy that has no AI and triggers nothing itself. Only Grunts (Brutes included) and Kaernks are Shared Enemies, and only while another player is on the map.
_Avoid_: Synced enemy, networked enemy, remote enemy

**Shared Death**:
One episode, decided by the Peer of the game that simulates the shared enemies, in which every player on a map whose current checkpoint has a death callback dies and each game runs its own checkpoint and callback once, with that game's checkpoint count. A death on a map without a callback is not a Shared Death: the dead player respawns and the shared enemies are left as they are.
_Avoid_: Shared kill, death sync, team wipe

**Shared Callback**:
A Map Script callback the local player or a Shared Enemy this game simulates triggered, an item pickup or Flashback area the local player set off, two inventory items the local player combined, or a sticky area attaching an entity the local player Holds, reported to Peers by the identifiers of its registration, item, area, items, or attached body, or the run of this game's own registration, pickup, Flashback area, combine, or sticky attach for those identifiers that a Peer's Command asks for. A Shared Callback never names a function or carries script text.
_Avoid_: Callback sync, remote script, trigger relay

## Level Editor

Terms for the HPL2 Level Editor, the internal tool used to build this team's custom stories.

**Object Browser**:
The Level Editor panel for picking an entity or static object to place, shared by the Entities and Static Objects modes.
_Avoid_: Entity list, object picker

**Category**:
A top-level folder under the entities or static objects folder, grouping related objects.
_Avoid_: Object set, set, group

**Asset Path**:
The path of an entity or static object file relative to the entities or static objects folder, beginning with its Category and ending with its name without extension.
_Avoid_: Object path, entry path
