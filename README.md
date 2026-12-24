RakOMP
======
RakOMP is a fork of **RakSAMP** — a fake client and server for SA-MP — made
compatible with **open.mp (open multiplayer)** servers.

Current version: v0.8.6-0.3.7 (RakOMP).
Forked from RakSAMP by jlfm, bartekdvd, P3ti.
Special thanks to balika011, .silent, n3ptun0.

--
### open.mp compatibility
open.mp is wire-compatible with the SA-MP 0.3.7 protocol, so the connection
handshake, auth, and sync are unchanged from RakSAMP. The differences RakOMP
adds are:

* **List-dialog styles 4 (`DIALOG_STYLE_TABLIST`) and 5
  (`DIALOG_STYLE_TABLIST_HEADERS`)** — these styles are part of SA-MP 0.3.7, but
  stock RakSAMP only ever implemented styles 0–3, so tablist dialogs rendered
  blank and could not be answered. open.mp servers use them heavily, so RakOMP
  now renders them as a list (skipping the header row for style 5) and replies
  with the real selected `listitem` index instead of a hard-coded 0.
* **Modern VS2022 build** (`v143` toolset) with 1-byte struct packing
  (`/Zp1` + `WINDOWS_IGNORE_PACKING_MISMATCH`) applied to both Debug and Release,
  so recompiled RakNet wire structs stay byte-aligned and the handshake is
  accepted.

Build: open `RakOMP.sln` in Visual Studio 2022 and build **Release**.
The client builds to `client/bin/RakOMPClient.exe`; the server builds to
`server/bin/RakOMPServer.exe`.

### Client config
The client reads `RakOMPClient.toml` from the folder it is started in. If that
file doesn't exist, it falls back to an existing `RakOMPClient.xml` or
`RakSAMPClient.xml`. When both formats are present, only the TOML file is used.
The server still uses `RakOMPServer.xml`.

Command line options override the config: `-h <host>`, `-p <port>`,
`-n <nickname>` and `-z <password>`.

TOML parsing uses [toml++](https://github.com/marzer/tomlplusplus) (MIT, see
`tomlplusplus/LICENSE`).

> Note: this is a clean fork containing only the open.mp-essential changes.
> Unrelated experiments (ping amplification, GUI launchers, UI rework) live in
> the separate `RakOMP-legacy` tree.

--
RakSAMP
=======
RakSAMP is a fake client and server for SA-MP.  
  
Current version: v0.8.6-0.3.7.  
Authors: jlfm, bartekdvd, P3ti.  
Special thanks to balika011, .silent, n3ptun0.  

--
### Client
**Client versions:**
Set `client_version` in `RakOMPClient.toml` to `0.3.7-R1`, `0.3.7-R2`, `0.3.7-R3`, `0.3.7-R4`, `0.3.7-R5` or `0.3.DL`.
0.3.DL is experimental: custom skins are understood, but the server's custom models aren't downloaded.

**Available runmodes in the client:**
* 0 = RCON mode,
* 1 = Bare mode (doesn't spawn),
* 2 = Still mode (stays still at spawn position),
* 3 = Normal mode (stays still at a position),
* 4 = Follows a player,
* 5 = Follows a player with a vehicle.
  
**Available commands in the client:**
* !exit or !quit: exits client.
* !reconnect: reconnects the server.
* !reload: reloads settings.
* !runmode: sets current runmode.
* !stats: shows raknet statistics.
* !players: shows list of players.
* !npcs: show list of NPCs.
* !login: login to RCON.
* !rcon: send an RCON command.
* !goto: go to players position.
* !gotocp: go to the current checkpoint.
* !autogotocp: toggle automatic checkpoint teleporter.
* !imitate: change imitate name.
* !vlist: shows list of vehicles.
* !vdeath: send vehicle death notification.
* !fu: send lost connection packet to server.
* !spawn: spawns fake player.
* !pickup: pick up a pickup by ID.
* !class: select a class.
* !menusel: selects an item from the GTA menu.
* !kill: toggle fake kill flooder.
* !lag: toggle server lagger.
* !spam: toggle reconnect spammer.
* !joinflood: toggle join flooder.
* !chatflood: toggle chat flooder.
* !classflood: toggle class selection flooder.
* !bulletflood: flood the server with bullet sync packets to the players' positions.
* !weapon: sets the current weapon in the fake player's hand.
* !selplayer: sets the followed player's name.
* !selveh: sets the fake player's vehicle.
* !pos: sets the fake player's position.
* !follow: sets the following offset.
* !pulsator: pulse health & armor.
* !change_server: connect to another server without restarting RakSAMPClient.
* !change_name: change the fake player's name and reconnect/rejoin the game.
* !dialogresponse: send a dialog response.
* !logstatus: show log status.
* !log: toggle logging objects/pickups/textlabels/textdraws.
* !teleport: show the teleport menu.
* !scmevent: send SCM event.
* !fakekick: send vehicle enter notification with invalid vehicle id to get kicked.
* !seltd: select a textdraw.
* !sendrates: show sendrates.

--
### Server
You can create LUA scripts for the server.
  
**Limits in the server:**
* Max players: 1000.
* Max vehicles: 2000.
* Max scripts: 32.
  
**Available scripting events in the server:**
* onScriptStart
* onScriptExit
* onNewQuery
* onNewConnection
* onPlayerJoin
* onPlayerDisconnect
* onPlayerRequestClass
* onPlayerSpawn
* onPlayerDeath
* onPlayerDamageVehicle
* onPlayerWantsEnterVehicle
* onPlayerLeaveVehicle
* onPlayerMessage
* onPlayerCommand
* onPlayerWeaponShot
* onPlayerEnterCheckpoint
* onPlayerLeaveCheckpoint
* onPlayerClickMap
* onDialogResponse
* onPlayerInteriorChange
* onScmEvent
  
**Available scripting functions in the server:**
* outputConsole
* setGameModeText
* setMapName
* setWebURL
* isPlayerConnected
* getPlayerName
* getPlayerPos
* setPlayerPos
* setPlayerPosFindZ
* getPlayerInterior
* setPlayerInterior
* getPlayerScore
* setPlayerScore
* getPlayerIP
* getPlayerPing
* getPlayerVehicleID
* sendPlayerMessage
* sendPlayerChatMessage
* sendPlayerChatMessageToAll
* setPlayerRotation
* setPlayerCameraPos
* setPlayerCameraLookAt
* setCameraBehindPlayer
* givePlayerMoney
* resetPlayerMoney
* setPlayerHealth
* setPlayerArmour
* addStaticVehicle
* createVehicle
* removeVehicle
* repairVehicle
* setVehicleHealth
* giveWeapon
* setWeaponAmmo
* clearPlayerWeapons
* playAudioStreamForPlayer
* stopAudioStreamForPlayer
* sendDeathMessage
* sendDeathMessageForPlayer
* setGravity
* setPlayerGravity
* setPlayerCheckpoint
* disablePlayerCheckpoint
* gameTextForAll
* gameTextForPlayer
* showPlayerDialog
* broadcastScmEvent
