Resident Evil Revelations 2 Co-op - version @VERSION@
=====================================================

Network co-op for the story campaign of Resident Evil Revelations 2 (PC, Steam build 3658995): Episodes 1 to 4 (both halves of each) and the bonus episodes
"The Struggle" and "Little Miss", for two players on two PCs, each PC with its own copy of the game and of this mod. Episode 1 is tested from start to end;
the other episodes were tested stage by stage in the lab, not as complete playthroughs: see "Limits".

What it does
- The campaign's second character (Claire and Moira in the first half of an episode, Barry and Natalia in the second half; Moira and Evgeny in The Struggle,
  Natalia and Dark Natalia in Little Miss) is played by a second human over the network. Each PC shows its own character full screen; the other player's character is moved from the network.
- A lobby, opened by the new "Co-Op Play" row of the campaign menu (title screen, Campaign): host or join by Steam friend (no port forwarding) or by
  IP address, each player picks a character, the host picks the episode and the difficulty, both press Ready. The room tells the guest what it waits for, and a refused join
  says why (session full, game already started, no answer from the host, another co-op version, another game version, removed by the host). The host can
  remove a player from the room. The pause menu has "Leave" while a co-op game runs, and the host also has "End Co-Op" (the host plays on with the game's AI
  partner).
- The story is kept in step between the two PCs: enemies (the host's PC runs their AI; the guest's blows and shots reach them through the host), doors and
  co-op shutters, boxes that are carried or pushed, slides and boosts, the story flags, item pickups, level loads (both PCs wait for
  each other), deaths and retries, the stage changes, and each player's own Steam achievements.
- Cutscenes (0.3.2): the pre-rendered movies and the start of play after a load wait for the slower PC (it shows "Waiting for <name> to finish loading..."),
  so both players see them together. Skipping needs both players, as in Resident Evil 6: a press of the game's skip input (Esc on the keyboard, the pad's
  skip button) is your vote, the partner reads "<name> wants to skip the cutscene...", and the scene ends on both PCs only when both have pressed. A scene
  that the partner's character starts (Episode 1's knife on the table) plays on your PC too, with its own camera.
- The partner's character (0.3.2) shows what its player does where it used to stand still: picking up an item, a fall, lifting and putting down a box,
  pulling a lever (the lever's handle moves on both screens).
- Downed / revive (the host's choice in the room, on by default): a player whose health runs out lies down instead of dying and bleeds out after 60 seconds
  unless the partner holds the game's Rescue key next to him (keyboard: the "Rescue" key of the game's key settings, Tab by default; pad: Y). When both
  players are down, or one dies outright (a fall), it is game over for both.
- Closing the game while you are linked to your partner over Steam no longer crashes it (0.3.5): the co-op session is closed first, the partner is told that you left, and only
  then does the game shut Steam down.
- The partner's character aims up and down (0.3.5): while a player aims, the partner's PC shows the pistol arm raised or lowered like the player's own (gamepad and keyboard +
  mouse alike). Before, the partner always aimed level. Moira's flashlight is aimed through another path of the game and is not covered.
- The two-player cabinet of Episode 1 (0.3.7): when the first player has pulled the cabinet and the second player goes to the other side and uses it too, the second press now reaches the other PC. Before, it stayed on one PC: the player who pulled stayed in the pulling pose and neither player could go on (public issue #4). The cabinet scene then runs to its end on both PCs.
- The weapon bench (0.3.6): when your partner uses a weapon bench, your PC no longer tries to open it as well. Before, that crashed the game of the other player (an access violation
  inside the game's own code: the bench's action starts with no player to use it); it was found in the logs that a player sent in (issues #2 and #3 of the public repository). The bench
  screen is each player's own; nothing of it is shared. If the game does stop, the crash log now also names the game's own failed check when that was the cause.
- The area change waits for your partner (0.3.4): when the story is about to go on to the next area while your partner is not there yet, the PC that waits shows
  "Waiting for <name> at the next area. Call: G / L3+R3." and the PC whose player is still behind shows "<name> is waiting for you at the next area." The hold lasts up
  to 90 seconds (it was 25 seconds and silent). Press G (keyboard) or both stick clicks L3+R3 (pad) to call: the partner reads "<name> is calling you! The next area
  waits for you." After the hold limit the area changes as in 0.3.3.
- A "Co-op settings" page in the game's own pause menu (0.3.4), in the game's own style: the mod's name and version, the partner and the connection (network game);
  "Downed / revive" (the host changes it while playing: Off, 30, 60, 120 seconds, No limit; the guest sees the host's choice); "Controls" (Auto, Keyboard + mouse,
  Gamepad of this PC); "Remove partner" (host, the game's own End Co-Op question) or "Leave" (guest). In the game's split screen (below) it has the keyboard / gamepad
  choice for player 1, the split layout and the game's own Split Screen / End Split Screen rows. In the 12 languages of the game.
- The title screens (first screen, main menu, campaign menu) show a small tag at the bottom left with the mod's name, version and repository, in the game's own menu face, so
  you can see that the game runs with the mod and which version.
- Split screen on one PC (0.3.4; the game's own local co-op: the second player joins with Start of a second gamepad, the pause menu has the Split Screen row; it is
  not the network co-op above and does not need a partner PC):
  * Keyboard and mouse for player 1 and ONE gamepad for player 2 (off by default: the page's "Player 1" row, `split_keyboard=1` in rev2_coop.ini).
  * Two layouts of the screen: the game's own two views, top left and bottom right, or side by side, one tall view per player (the page's "Split layout" row; it is
    remembered in rev2_coop.ini, `split_layout=0|1`). In the side-by-side layout the field of view is widened for the narrow half and the game's HUD (reticle, ammo,
    herbs, flashlight, item pop-ups, objective, prompts) is fitted into each half; subtitles, which the game stretched, are kept in proportion in both layouts.
    Cutscenes and menus stay full screen.
- At the end of an episode (or of a half that ends the game's story part, The Struggle and Little Miss) each PC shows the game's own results, records and
  rewards, the co-op session ends, and the game's end menu offers no next episode: both players go back to the title with its title row. In the last stage of
  Episode 4 the credits come first (about ten minutes on each PC).
- When a player leaves or the connection is lost, the host reads it on screen and plays on with the game's AI partner; a guest whose host is gone reads it
  and goes back to the title by itself. A partner who does not answer for 8 seconds (game in the background, a long load, a stall) is named on screen.
- A co-op game keeps its own save (new in 0.2.1): your campaign save is never changed by a co-op game. In the room the host can choose "Continue" to go on
  from the last checkpoint of the co-op save, in any episode and half and in the bonus episodes (0.3.1; Episode 1 only before): the room then switches to
  that episode and half, and the guest follows the host's checkpoint. See "Saves" below.
- Raid Mode and the game's online services are not touched; the mod does nothing outside a co-op game started from the lobby.

Install
1. Run "Install Co-op.bat" (or the setup .exe). The window finds your Steam copy; otherwise choose the folder that contains rerev2.exe. Do it on BOTH PCs.
2. The installer copies dinput8.dll and a coop folder into the game folder, keeps a dinput8.dll of someone else's in coop-backup, and makes the
   "Resident Evil Revelations 2 Co-op" shortcut (desktop, Start menu). Start the game with that shortcut (it starts it through Steam): it also installs a newer
   version of the mod from GitHub first, if there is one (no internet: the game starts as it is). A new version is installed only when its download matches the
   checksum GitHub gives for it.
3. In the game choose Campaign, then "Co-Op Play". Both players need the same version of the mod: a player with another version is refused and told so.
If you had an earlier version (0.1.0 to 0.3.3): the shortcut updates it to this version by itself at the next start. Both PCs need the same version.

Remove: run "Uninstall Co-op.bat" in the game folder (or the installer again and choose "Remove co-op"). It deletes what it installed (also the mod's log
files next to rerev2.exe), puts the backed-up files back and removes the shortcuts. Your saves are not touched: the game's own save stays where Steam keeps
it, and the co-op save and the settings file stay in %LOCALAPPDATA%\CAPCOM\RESIDENT EVIL REVELATIONS2 (rev2_coop_save_<number>.dat and .rec, rev2_coop.ini;
delete them by hand if you want them gone); screenshots you took with the mod stay in rev2_coop\shots.

Needs: the Steam version of Resident Evil Revelations 2, build 3658995 (the version the mod is made and tested on), Windows 10 or 11,
PowerShell 5.1 (part of Windows). Direct connection by IP: the host needs inbound UDP port 28410 (Windows asks once to allow the game through its firewall).

Other versions of the game (0.3.3)
- A licensed copy is recommended; on other versions stable work is not guaranteed.
- The installer knows two builds of rerev2.exe: the Steam build 3658995 and a copy of it with the Steam wrapper removed from the exe (the game code is the same,
  compared byte for byte). For any other rerev2.exe the installer shows its SHA-256 and size and asks "Install anyway?"; with a yes the mod is installed and
  switches itself off wherever the game does not match the bytes it expects. The yes is kept in coop\anyexe.txt for exactly that exe (a game update that changes
  the exe asks again). The installer also looks for such copies in the Games folders of your drives. It never touches steam_api.dll or any other file of the game.
- Steam friends need the Steam client: on a copy that has no real Steam use the host's IP address.
- If something does not work on another version, send the SHA-256 shown by the installer and the zip of coop\Collect logs.bat (see "Reporting a bug").

Limits
- Continue in the room (0.3.1) was checked on two PCs in both halves of Episode 2, The Struggle and Little Miss; not yet in Episodes 3 and 4.
- The second player's own interactions (0.3.2): doors (the co-op doors and shutters, a plain cell door, a key door with its key), picking up items (a herb, a key
  item, a stackable item), the push box, the carried box, the pair boost and the lever of Episode 1's torture room were used by the second player (guest) and
  followed on the other PC, on two PCs. Not reached in the lab: the slide with the real key (the test PC's game stalled), the torture room's power switch
  (already on in the test), ammo and weapons, the plank boards a crowbar breaks and the drill walls (the crash of the partner's game there was fixed from
  the code reading only), the fence with two levers of Episode 3's stage 354.
- Cutscenes (0.3.2) were checked on two PCs in Episode 1 (the opening movies of both halves, the start of play after them, the opening scenes of both halves,
  the knife on the table) and at the start of The Struggle; the other cutscenes were not run in the lab. The first in-engine scene after a load is not held
  for the slower PC (each PC's story starts it when it gets there: up to 6.6 seconds apart in the lab), and a scene is never corrected while it plays. A pad's
  skip vote during the movie at the very start of a co-op game was not checked (Esc on the keyboard was).
- The partner's motions (0.3.2): a partner carrying a box walks without the carrying pose; ladders and climbing were not reached in the lab.
- The blade traps of Episode 1 (and similar traps that the story starts) run on each PC from the story flag, so their blades can be at different phases on
  the two screens; damage is always decided on the PC of the player who is hit.
- Version 0.3.7 (the two-player cabinet): shown on two PCs by calling the game's own handler of the second press on the guest (the real key press at that prompt could not be made in the lab, so it was NOT shown with a real key); before the fix the host stayed in the pulling pose for good, with the fix both PCs ended in the same state with the same positions. The case that the host's human is the one who plays the second character was not run. The same issue also reports that the prison window glass breaks only for the player who hit it, that the second player's game stops at some doors, drawers and documents, and that walking animations slide: none of these could be reproduced in the lab, so they are NOT fixed in 0.3.7.
- Version 0.3.6 (the weapon bench): the cause is shown in two real logs of a player (both PCs, version 0.3.5) and in the game's code; the fix is covered by unit tests and a two-PC
  regression. The bench itself could not be brought up in the lab (it is not in the lists of the game's first area when a test jumps there), so the crash was NOT reproduced and the fix
  was NOT shown on a real bench. Other hand-operated objects of the game that start an action with a player (levers, boards, drilled rocks: 0.3.2) were looked at; a few more
  kinds were not checked one by one.
- Version 0.3.5 (closing the game while linked over Steam, the partner's aim up and down): the crash fix was shown on a real Steam pair of two accounts: with the 0.3.4 build the host
  crashed when it closed the game in one of two tries, with 0.3.5 every close was clean (the old crash is a race, so "no crash" is evidence, not a guarantee). The aim was
  shown with a gamepad (right stick up, down) and with the mouse (up) on the other PC's screen in Episode 2; Moira's flashlight aim, carrying an object while aiming and a gamepad
  or mouse of a real person were not tried. In the split screen the low-health picture of the second player was seen (the game's own blood over the whole half, side by side);
  his bottom view in the top / bottom layout was not caught.
- Version 0.3.4 (the area-change wait, the "Co-op settings" page, the title tag, the split screen on one PC): checked in the lab on two PCs and on one PC with pretended
  input (keys and pad states put into the game process); a physical keyboard, mouse or gamepad was not used. The split layouts were looked at in 16:9 (1280x720 and
  1920x1080) only; other aspect ratios (for example ultrawide) were not, and Fusion Fix (a third-party widescreen fix that also changes the split-screen rectangles) was
  not run together with the layouts. Side by side: the 3D item model of the inventory screen can reach a few pixels over the half's right edge into the other player's
  half, and one subtitle line is centred on the whole screen, so it crosses the seam between the halves. In the split screen the map, the reading page of a document and
  the key item pick-up window were not reached in the lab. The tag was seen in the game running in Russian only. The page has no row for your own name, and its rows were
  not operated with a gamepad in the lab (keyboard only). The area-change wait was checked with a partner who was teleported to the other area, not with a
  partner who walks back.
- Verified in the lab stage by stage, NOT as a complete playthrough. Episode 1 is tested from start to end. Episodes 2-4 and the two bonus episodes: the lobby start with
  the right characters, walking of both players, the fights of Episode 2's village (siege waves and the Pedro boss) and of The Struggle's second chapter, the hand-over
  of Episode 3 and of The Struggle between their stages, and the end of Episodes 2 and 3, The Struggle, Little Miss and the game's last stage were shown on two PCs; most
  stages were reached by test jumps. Nobody outside the author has played them yet. If something goes wrong, please report it with the logs (see "Report a problem").
- NOT verified:
  * Episode 2, Claire and Moira: the story's own step from the village (stage 201) to the next stage (203) after the siege and the Pedro fight (the button at the rubble
    on the north terrace; the next stage was only entered by a test jump), and the fights and the end of Claire's half in stage 203.
  * The fights in Barry's halves of Episodes 2, 3 and 4 (their stages were entered by test jumps and walked by both players; the enemies were asleep or out of reach)
    and in Claire's halves of Episodes 3 and 4 (Episode 3's stages 300, 301 and 303 were walked, and the end of Claire's half at 303 led on to Barry's half).
  * The final bosses of Episode 4 (stages 453 and 454; the end of the episode was shown after the stage's end was requested by a test tool).
  * The Struggle: stage 610 starts behind Ryan's gate, which did not open in the tests; the clear conditions, timers and ends of stages 610 and 620.
  * Little Miss: the stealth rules (when the enemies notice a player) on both PCs.
  * The story's own steps between the stages of Episodes 2-4.
  * Companions that the host's story removes may stay on the guest's PC where the story left them (no effect on play was seen).
  * Play between two different networks (Steam relay).
- Barry's half of Episodes 2-4 starts by itself a few seconds after the first stage of the part has loaded (the game does not start it from the menu): the first stage's
  opening may flash by.
- "Continue" is not offered for a save made at the end of a half or of a bonus chapter (its results) in Episodes 2-4 and the bonus episodes: start the next half or
  chapter as a new game.
- Survival, Invisible and Raid are not offered by the lobby. Episodes 1 to 4 and the two bonus episodes (The Struggle, Little Miss) are.
- A co-op game starts at the beginning of the half the host picks (Claire's half or Barry's half), or with Continue at the last checkpoint of the co-op save;
  joining a running game is not possible. If one player's game closes or the connection is lost, start a new co-op game from the lobby (Continue takes you
  back to the last checkpoint).
- The end of Episode 1's halves: both players must stand at the radio together (there is no timeout while one of them stays away).
- Saves: a co-op game has its own save, on each PC in %LOCALAPPDATA%\CAPCOM\RESIDENT EVIL REVELATIONS2\rev2_coop_save_<number>.dat (one per Steam account; the
  .rec file next to it is the checkpoint the room shows). Your campaign save (the one Steam keeps and Steam Cloud carries) is not opened by a co-op game and
  is exactly as before when you leave co-op; the co-op save is not in Steam Cloud, so it stays on that PC. The first co-op game starts its save from a copy of
  your campaign save's settings and unlocks; after that the two saves are separate. "Continue" in the room starts at the last checkpoint of the host's co-op
  save; both players need a co-op save of that episode and half (they played it together before), and the guest follows the host's checkpoint. The co-op save
  holds one checkpoint: the last one of whatever episode was played. To start the co-op story
  over, choose Continue "No" (a new game of the half), or delete the two files. After a game over, Retry takes both players back to the same checkpoint.
- Achievements: Steam achievements are NOT blocked in your game. What you earn in a co-op game is really unlocked on your Steam account (and cannot be taken back by this mod);
  each PC credits only what its own player did, through the game's own record path.
- Japanese text in the co-op screens uses a Windows font, not the game's own.
- Other mods that use dinput8.dll (ASI loaders, the Fusion Fix): the installer keeps your file in coop-backup and puts the mod's dinput8.dll in its place.
  If your file is an Ultimate ASI Loader (the loader of the Fusion Fix and of most ASI mods), the installer also puts a copy of it in the game folder as
  winmm.dll, so the plugins in your scripts folder keep working (tried with the Fusion Fix of January 2025: the fix and the co-op lobby both ran). Any other
  dinput8.dll is off until you remove the co-op mod, which puts your files back as they were. Do not rename an ASI loader to dinput8_real.dll: the mod does not
  load a loader under that name. A dinput8.dll another mod puts over the co-op one later is kept too: the next install or update of the co-op mod keeps it as
  your original, removing the co-op mod leaves it in place. Other DLLs such mods use (d3d9.dll, dsound.dll, version.dll, xinput1_3.dll) are not touched.
- The installer and the setup .exe are not code-signed: Windows SmartScreen may warn. The zip works the same way.
- Keyboard and mouse or an XInput pad for the local player; the game's own split-screen rows are hidden during a co-op game.

Report a problem
Please send (a) a short description: which episode and place, what you did, what happened, roughly what time; (b) from BOTH PCs the zip that coop\Collect logs.bat in the
game folder puts on your desktop (double-click it right after the problem, before you start the game again; the game keeps only the last five starts' logs). It holds
rev2_coop.log (next to rerev2.exe; if the game crashed, it holds the crash lines) and rev2_coop.1.log ... rev2_coop.4.log (the starts before), rev2_coop.ini and the
game's config.ini from %LOCALAPPDATA%\CAPCOM\RESIDENT EVIL REVELATIONS2 (your lobby and display settings), the install record and logs, the mod's version, hashes of
rerev2.exe and of the mod's DLL, Windows, graphics card and driver, and the names (not the contents) of the files in the mod's folder. It removes your Windows user name,
computer name, folder paths, player names, Steam names and IDs, e-mail and MAC addresses and public IP addresses, and uploads nothing; open the zip to check it.
A screenshot of the problem helps. Open an issue at https://github.com/dolbaras/revelations2-coop/issues and attach the zips and the screenshot.

License: MIT (LICENSE.txt). ENet 1.3.18 (MIT, ENET-LICENSE.txt). Resident Evil Revelations 2 is a trademark of Capcom; this project is not affiliated with Capcom. No game files are shipped; the mod changes no game file other than adding dinput8.dll.
