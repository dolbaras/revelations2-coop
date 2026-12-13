# Resident Evil Revelations 2 Co-op

[![Latest release](https://img.shields.io/github/v/release/dolbaras/revelations2-coop?label=latest%20release)](https://github.com/dolbaras/revelations2-coop/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

Network co-op for two players in the story campaign of **Resident Evil Revelations 2** (2015, PC, Steam build 3658995): each player on their own PC with their own copy of the game and of this mod, joined through Steam friends or by IP address. The campaign's second character is played by the second human; each PC shows its own character full screen.

## Status

**Version 0.3.7** fixes the blocker of issue #4: the cabinet that two players move together in Episode 1 (the second player's use of it now reaches the other PC; before, the player who pulled stayed in the pulling pose for good). The window glass, the crashes at some doors / drawers / documents and the sliding walk of the same issue could not be reproduced and are NOT fixed. **Version 0.3.6** fixes a crash of the other player's game when you use a weapon bench (the game stopped inside its own code: the mod tried to open the bench on the partner's PC too, where no player uses it; found in the logs a player sent in). **0.3.5** fixes a crash when the game is closed while you are linked to your partner over Steam (found by the sister mod for Revelations 1; here it was reproduced on a real Steam pair and fixed) and shows your partner's aim up and down (before, his character always aimed level). **0.3.4** waits for your partner at the area change with a hint and a call, adds a "Co-op settings" page to the game's own pause menu, a version tag on the title screens, and, for the game's split screen on one PC, keyboard and mouse for player 1 with one gamepad for player 2 and a second, side-by-side layout (see "Split screen on one PC" below). 0.3.3 added support for other versions of the game (see "Other versions" below); the rest is 0.3.2: ([release notes](https://github.com/dolbaras/revelations2-coop/releases/latest)): the lobby offers Episodes 1-4 (Claire's half with Moira and Barry's half with Natalia) and the bonus episodes The Struggle (Moira and Evgeny) and Little Miss (Natalia and Dark Natalia). **Episode 1 is tested from its start to its end; the other episodes were tested stage by stage in the lab, not as complete playthroughs.** A co-op game keeps its own save (the campaign save is never opened by a co-op game) and the room can continue from the host's last co-op checkpoint in any episode and half and in the bonus episodes (0.3.1). 0.3.2 starts the cutscenes together on both PCs (the movies and the start of play after a load wait for the slower PC) and lets a cutscene be skipped only when both players press skip, as in Resident Evil 6; the partner's character now plays its player's motions where it used to stand still (picking up an item, a fall, a box, a lever pull, the lever's handle moving on both screens). It fixes an item picked up by one player staying on the other player's floor (it could be picked up a second time, e.g. a herb), a game over for both players when the guest's game could not follow the host's jump into Barry's half within 25 seconds, a crash of the partner's game when a player pulled certain levers or broke certain obstacles (e.g. the lever of Episode 1's torture room), and three cutscene defects that 0.3.1 had too (the guest saw gameplay during the partner's scene and from the middle of its own opening scene, the host lost the camera of its opening scene, the guest's opening scene stood still for about 8 seconds); the second player's own interactions (doors, co-op doors and shutters, item pick-ups, a key door, the boxes, the pair boost, a lever) were checked on two PCs. Earlier: pre-releases 0.1.0 and 0.1.1, full releases 0.2.0, 0.2.1, 0.3.0 and 0.3.1.

Continue in the room (0.3.1) was checked on two PCs in both halves of Episode 2, The Struggle and Little Miss (not yet in Episodes 3 and 4). Checked in the game on the author's test PCs (host and guest on two PCs; Episodes 2-4 and the bonus episodes stage by stage, with test jumps). Nobody outside the lab has played 0.3.x yet, and play between two different networks (Steam relay) has not been tried. Both players need the same version of the mod: another version is refused and told so.

## What works

✅ checked in the game on test PCs · 🟨 partly checked (the row says what is missing) · ⬜ not tested · — not offered

| Area | Status |
|---|---|
| "Co-Op Play" row of the campaign menu: host or join by Steam friend (no port forwarding) or by IP address; each player picks a character, the host picks the episode and the difficulty, both press Ready; a refused join says why | ✅ |
| Episode 1, Claire's half and Barry's half from the start to the radio: every checkpoint, the results on both PCs, game over and Retry | ✅ |
| Episodes 2-4 and the bonus episodes: the lobby start with the right characters, both players walking and seeing each other, the fights of Episode 2's village (siege waves, the Pedro boss), the hand-over between stages and halves through the game's own results screens (Episode 3: 306 -> 351 and 303 -> 351; The Struggle: 600 -> 620 -> 610 -> 630), the ends of Episodes 2 and 3, The Struggle, Little Miss and the last stage | 🟨 stage by stage, not a playthrough; see "Known limits" |
| The world run by the host's PC: enemies as replicas on the other PC, the guest's knife, handgun and bottle hits, kill credit for the player who made the kill, story flags, co-op doors, shutters, boxes and slides, enemy grabs, items, the stage change between areas | ✅ |
| Cutscenes together on both PCs (0.3.2): the movies and the start of play after a load wait for the slower PC; a skip needs both players (Resident Evil 6 style); a scene the partner's character starts plays on both PCs with its own camera | 🟨 Episode 1's movies and scenes and the start of The Struggle; the other scenes were not run; the first in-engine scene after a load is not held |
| The partner's character plays its player's motions (0.3.2): picking up an item, a fall, lifting and putting down a box, a lever pull with the lever's handle | 🟨 those were shown on two PCs; not the carrying pose, ladders and climbing |
| Downed / revive (the host's choice, on by default): the partner helps you up with the game's Rescue key before 60 seconds run out | ✅ both ways |
| A co-op save of its own (`rev2_coop_save_<number>.dat`), Continue in the room from the host's last checkpoint | ✅ every episode and half, both bonus episodes (0.3.1) |
| The two-player cabinet of Episode 1 works on both PCs (0.3.7): the second player's use of it is sent to the partner's PC | ✅ unit tests, the exact package DLL on two PCs with the second press made by a console command; ⬜ not shown with a real key press at the second prompt, not with the host as the second character |
| The weapon bench is each player's own (0.3.6): your partner's use of a bench is no longer replayed on your PC (it crashed the game) | ✅ unit tests, the two-PC regression of the door sync; ⬜ the crash itself was not reproduced and the fix not shown on a real bench (the bench could not be brought up in the lab) |
| Closing the game while linked over Steam does not crash it (0.3.5): the session is closed first, then the game shuts Steam down | ✅ a real Steam pair of two accounts: 0.3.4 crashed on closing in one of two tries, 0.3.5 closed cleanly every time |
| The partner's character aims up and down (0.3.5): the pitch of the aim goes with the player's state and is put into the aim pose | ✅ two PCs, gamepad (up, down) and mouse (up); ⬜ Moira's flashlight, a person's own device |
| The area change waits for the partner (0.3.4): a strip on both PCs ("Waiting for <name> at the next area" / "<name> is waiting for you"), a call by G or L3+R3, a hold of up to 90 s | ✅ two PCs, a teleported partner; ⬜ a partner who really walks back |
| "Co-op settings" page in the pause menu (0.3.4): version, partner, Downed / revive, Controls, Remove partner / Leave; in the split screen: Player 1 input, Split layout, Split Screen / End Split Screen | ✅ host and guest on two PCs; split on one PC; ⬜ a gamepad on the page, the own-name row |
| Name, version and repository tag on the title screens (0.3.4), in the game's own menu face | ✅ (the test game runs in Russian; other game languages not looked at) |
| Split screen on one PC (0.3.4): the game's own layout (two views, top left and bottom right) or side by side; keyboard + mouse for player 1 and one gamepad for player 2 | 🟨 see "Split screen on one PC" |
| The partner's arrow on the minimap | ✅ |
| Per-player Steam achievements (not blocked: what a co-op game earns is really unlocked) | ✅ |
| Join through Steam on two PCs of one network; join by IP address | ✅ |
| Play between two different networks (Steam relay) | ⬜ |
| Other mods: an Ultimate ASI Loader in `dinput8.dll` (the Fusion Fix's loader) keeps running as `winmm.dll` | ✅ tried with the Fusion Fix of January 2025 |
| Installer, uninstaller and the self-updating "Resident Evil Revelations 2 Co-op" shortcut (SHA-256 checked) | ✅ |
| Played through by people outside the lab | ⬜ |
| Survival, Invisible, Raid | — not offered (Raid is never touched) |
| Joining a running game | — not possible |

## Download and install

1. Download from [Releases](https://github.com/dolbaras/revelations2-coop/releases/latest): `revelations2-coop-setup-<version>.exe` (one file, nothing to extract) or `revelations2-coop-<version>.zip` (extract it anywhere and run `Install Co-op.bat`; the same installer). Do it on BOTH PCs.
2. The installer finds your Steam copy (or asks for the folder that holds `rerev2.exe`), keeps a `dinput8.dll` of someone else's in `coop-backup`, adds the mod and makes the "Resident Evil Revelations 2 Co-op" shortcut (desktop, Start menu).
3. Start the game with that shortcut (it starts the game through Steam): before the game starts it installs a newer release from GitHub by itself (the download is checked against the SHA-256 GitHub gives for it); offline the game starts as it is. In the game choose Campaign, then **Co-Op Play**.

The setup exe is not code-signed, so Windows SmartScreen may warn ("More info" -> "Run anyway"); the zip with `Install Co-op.bat` does the same. To remove the mod run `Uninstall Co-op.bat` in the game folder (or the installer again, "Remove co-op"): it puts the backed-up files back; your saves are not touched. Details and the limits are in `README-COOP.txt` inside the zip (source `docs/release-readme.txt`).

## Requirements

- The Steam version of Resident Evil Revelations 2, build 3658995 is the version the mod is made and tested on. **A licensed copy is recommended; on other versions stable work is not guaranteed** (see "Other versions"). Nothing modifies the game's files: the DLL is loaded by the exe's own import table and patches only import slots and COM vtables in memory; the Steam stub is not touched.
- Windows 10 or 11, PowerShell 5.1 (part of Windows).
- Keyboard and mouse or an XInput pad for each player.
- Direct connection by IP: the host needs inbound UDP port 28410 (Windows asks once to allow the game through its firewall). Steam friends need no port.

## Other versions of the game (0.3.3)

A licensed copy is recommended; on other versions stable work is not guaranteed.

- The installer knows two builds of `rerev2.exe`: the Steam build 3658995 and a copy of it with the Steam wrapper removed from the exe (the game code is the same as the Steam build's: compared byte for byte; the mod loads and installs all its hooks on it, the lobby opens, a room is hosted by IP and Episode 1 starts with a test partner: checked in the game on a copy with an emulated Steam API).
- Any other `rerev2.exe`: the installer shows its SHA-256 and size and asks "Install anyway?". With a yes the mod is installed and switches itself off wherever the game does not match the bytes it expects; the yes is stored in `coop\anyexe.txt` for exactly that exe (a game update that changes the exe asks again). Remove co-op puts every file back.
- The installer also looks for such copies in the `Games` folders of your drives, or you pick the folder. It never touches `steam_api.dll`, `steam_emu.ini` or any other file of the game.
- Steam friends need the Steam client. On a copy whose Steam API is not a real Steam, the lobby says so and the host's IP address is the way to connect.
- Checked on other versions: a Steam host with a copy with the wrapper removed as the client over IP (room, ready, start, the first minutes of Episode 1 with states both ways). Not checked: play beyond the opening scenes of Episode 1, shooting and the partner's puppet on that version, any other build of the exe; please report what you find with the SHA-256 the installer shows and the zip of `coop\Collect logs.bat`.

## Split screen on one PC (0.3.4)

The game has its own local co-op (the second player joins with Start of a second gamepad, the pause menu has "Split Screen" / "End Split Screen"); it is not the network co-op above and needs no partner PC. The mod adds to it:

- **Keyboard and mouse for player 1 and ONE gamepad for player 2.** Off by default: the "Player 1" row of the pause menu's co-op page switches it while you play, or `split_keyboard=1` in `rev2_coop.ini` (`%LOCALAPPDATA%\CAPCOM\RESIDENT EVIL REVELATIONS2`).
- **Two layouts.** The game's own (two views, one top left and one bottom right) or **side by side**, one tall view per player: the "Split layout" row of the same page switches it at once and is remembered (`split_layout=0|1` in `rev2_coop.ini`). In the side-by-side layout the field of view is widened for the narrow half and the game's HUD is fitted into each half; subtitles are kept in proportion in both layouts. Cutscenes and menus stay full screen. In a network game each PC shows one full-screen view, so there is no layout there.
- **The pause menu has a "Co-op settings" page** (the mod's name and version, and the settings of the running mode: network game or split screen).

Checked on the author's test PC with a test copy of the game (injected keyboard and a pretended pad, not physical devices): both layouts at 1280x720 and 1920x1080 (16:9), both halves, the HUD in play (reticle, ammo, herbs, flashlight, item pop-ups, action prompt, objective), the inventory and the quick weapon menu in the half of the player who opened it (the second player's too), a subtitle line, the item pop-up, the damage layer in the half of the player who is hit, and that the other player keeps walking while one of them has a menu open. See "Known limits / not verified" for what was not looked at.

## How to play

- Title screen -> Campaign -> **Co-Op Play** opens the room. The host picks the episode (Episodes 1-4, The Struggle, Little Miss), the half and the difficulty; each player picks a character; both press Ready.
- Join through Steam ("Join Game" in the friends list or the host's invite) or by the host's IP address.
- **Continue** in the room (every episode and half, the bonus episodes): Yes switches the room to the episode and half of the host's last co-op checkpoint and starts there, No starts a new game of the half; the guest follows the host's checkpoint with his own items (both need a co-op save of that episode and half).
- Leaving: the pause menu has "Leave" while a co-op game runs, the host also "End Co-Op" (the host plays on with the game's AI partner).

### Controls

| Key / pad | What it does |
|---|---|
| Rescue key (keyboard: the game's "Rescue" key, Tab by default; pad: Y) | helps a downed partner up when you stand next to them |
| F11 (game window in front) | a screenshot of the game into `rev2_coop\shots` next to `rerev2.exe` (attach it to a report) |

## Languages

The co-op screens, the installer and the shortcut's messages are in the game's 12 languages; Japanese text in the co-op screens uses a Windows font, not the game's own.

## Known limits / not verified

- Episodes 2-4 and the bonus episodes were verified in the lab stage by stage, NOT as complete playthroughs (most stages were reached by test jumps), and no human player has played them yet: 0.3.0 is published so that players can try them. Please report what goes wrong (see "Reporting a bug").
- Not verified:
  - Episode 2, Claire + Moira: the story's own step from the village (stage 201) to the next stage (203) after the siege and the Pedro fight (the button at the rubble on the north terrace; the next stage was only entered by a test jump), and the fights and the end of Claire's half in stage 203.
  - The fights in Barry's halves of Episodes 2, 3 and 4 (their stages were entered by test jumps and walked by both players; the enemies were asleep or out of reach) and in Claire's halves of Episodes 3 and 4 (Episode 3's stages 300, 301 and 303 were walked; the end of Claire's half at 303 led on to Barry's half).
  - The final bosses of Episode 4 (stages 453 and 454; the end of the episode was shown after the stage's end was requested by a test tool).
  - The Struggle: stage 610 starts behind Ryan's gate, which did not open in the tests; the clear conditions, timers and ends of stages 610 and 620.
  - Little Miss: the stealth rules (when the enemies notice a player) on both PCs.
  - The story's own steps between the stages of Episodes 2-4.
  - Companions that the host's story removes may stay on the guest's PC where the story left them (no effect on play was seen).
  - Play between two different networks (Steam relay).
- Cutscenes (0.3.2): checked in Episode 1 (the opening movies of both halves, the start of play after them, the opening scenes of both halves, the knife on the table) and at the start of The Struggle; the other cutscenes of the game were not run in the lab. The first in-engine scene after a load is not held for the slower PC (each PC's story starts it when it gets there: up to 6.6 seconds apart in the lab), and a scene is never corrected while it plays. A pad's skip vote during the movie at the very start of a co-op game was not checked (Esc on the keyboard was).
- The partner's motions (0.3.2): a partner carrying a box walks without the carrying pose; ladders and climbing were not reached in the lab.
- The plank boards a crowbar breaks and the drill walls (0.3.2): the crash of the partner's game there was fixed from the code reading, not reproduced live. The fence with two levers of Episode 3's stage 354 was not checked live.
- The blade traps of Episode 1 (and similar traps that the story starts) run on each PC from the story flag, so their blades can be at different phases on the two screens; damage is always decided on the PC of the player who is hit.
- Barry's half of Episodes 2-4 starts by itself a few seconds after the first stage of the part has loaded: the first stage's opening may flash by.
- "Continue" is not offered for a save made at the end of a half or of a bonus chapter in Episodes 2-4 and the bonus episodes: start the next one as a new game.
- Joining a running game is not possible: if one player's game closes or the connection is lost, start a new co-op game from the lobby.
- The end of Episode 1's halves needs both players at the radio together.
- Version 0.3.7: the cabinet was shown on two PCs only with the second press made by a console command (the lab's pretended key did not fire that prompt). The glass that breaks on one PC only, the crashes at some doors / drawers / documents and the sliding walk of issue #4 were not reproduced and are not fixed.
- Version 0.3.6: the cause of the weapon bench crash is shown by two real logs and the game's code, not by a live run: the bench could not be brought up in the lab. The fix is a guard (the bench is not mirrored); other hand-operated objects that start an action with a player were not all checked one by one.
- Version 0.3.5: the crash fix is a race fix: the old build crashed in one of two tries on a real Steam pair, the new one in none, which is evidence, not a guarantee. The partner's aim up and down was seen with a gamepad and the mouse on the other PC's screen; Moira's flashlight (another pose path) is not covered. In the split screen the low-health picture of the second player was seen side by side (the game's own blood over his whole half); his bottom view in the top / bottom layout was not caught.
- Version 0.3.4, split screen and the new pages: checked with injected keys and a pretended gamepad, not with physical devices, in 16:9 only (1280x720 and 1920x1080); other aspect ratios (ultrawide) and the Fusion Fix together with the layouts were not tried. Side by side: the 3D item model of the inventory screen can reach a few pixels over the half's right edge, and a subtitle line is centred on the whole screen (it crosses the seam between the halves). The map, the reading page of a document and the key item pick-up window were not reached in the split screen. The title tag was seen in the game running in Russian only; the page has no row for your own name and its rows were not operated with a gamepad. The area-change wait was checked with a partner teleported to the other area, not with one who walks back.
- **Steam achievements are NOT blocked:** what you earn in a co-op game is really unlocked on your Steam account.
- The installer and the setup exe are not code-signed (see above).

## Reporting a bug

Open an [issue](https://github.com/dolbaras/revelations2-coop/issues) (the "Bug report" form asks for the version, the place and what happened) with a short description (episode, place, what you did, what happened, about when) and the logs of BOTH PCs. Double-click `coop\Collect logs.bat` in the game folder right after the problem: it puts one zip on your desktop with the mod's logs, the install record and a system summary, with your user, computer and player names, Steam names and IDs, paths, e-mail, MAC and public IP addresses removed. Nothing is uploaded; open the zip to check it before you attach it. A screenshot helps.

## For developers

- `native/` — the `dinput8.dll` proxy (C, 32-bit, built with Zig: `sh native/build.sh`; the ENet 1.3.18 sources are downloaded separately): `proxy.c` (log, exe SHA-256 gate, crash log, import patching, forwarding of `DirectInput8Create`), `coop_*.c` (session, protocol, ENet and Steam transports), `lobby.c`, `coopsave.c`, `d3d.c`, `steam.c`, test helpers (`testmode.c`, `console.c`, `inject.c`, `mute.c`). Unsupported exe (another build): the proxy only forwards `DirectInput8Create`.
- `tools/` — installer, launcher, texts in 12 languages, packaging, the test console client `r2console.py`; `tests/` — offline tests (`sh tests/build.sh`, `tests/test_installer.ps1`), a headless bot (`tests/coop_bot.c`).
- `docs/` — `world.md`, `achievements.md`, `protocol.md`, `lobby.md`, `steam-transport.md`, `downed-revive.md`, `releasing.md` (the release protocol the self-update relies on), `development.md` (layout, test variables and console commands), `release-readme.txt` (the players' readme, shipped as `README-COOP.txt`).
- **Raid is never touched.** The mod is meant for the story campaign. The game's online Raid mode depends on Capcom's RE.NET service, which was unreachable during development, so Raid could not be studied online. For the author's own tests a local, default-off lab switch was used to get past the game's "service available" check on private test copies; it is **not part of this repository**, and the published mod does nothing to Raid, its servers or its traffic.

## Credits and third-party

- ENet 1.3.18 (MIT) for the network transport; notice in `docs/enet-license.txt`, shipped as `ENET-LICENSE.txt`.
- ThirteenAG's Fusion Fix (MIT) and Lyall's RERevFix (MIT) were read for patterns and structures; the hub notes of other authors (agressivepr, ANGCRU00) were used as leads and verified before use.

## License

MIT (see `LICENSE`). No game files are in this repository or in the releases; you need your own copy of the game. Resident Evil Revelations 2 is a trademark of Capcom; this project is not affiliated with Capcom.

## По-русски

Resident Evil Revelations 2 Co-op — сетевой кооператив вдвоём для сюжетной кампании Resident Evil Revelations 2 (2015, PC, Steam): у каждого игрока свой ПК и своя копия игры, подключение через друзей Steam или по IP-адресу. Скачайте `revelations2-coop-setup-<версия>.exe` или zip со страницы [выпусков](https://github.com/dolbaras/revelations2-coop/releases/latest) и запустите установщик на обоих ПК; дальше запускайте игру ярлыком «Resident Evil Revelations 2 Co-op»: он сам ставит новые версии. В игре — «Кампания», затем **Co-Op Play**. Описание каждого выпуска есть и на русском.

**Версия 0.3.7** устраняет блокирующую проблему из issue #4: шкаф, который двигают вдвоём в Эпизоде 1 (использование его вторым игроком теперь доходит до другого ПК; раньше тянувший оставался в позе тяги навсегда). Стекло окна, вылеты у некоторых дверей / ящиков / документов и скользящую ходьбу из того же issue воспроизвести не удалось, они НЕ исправлены. **Версия 0.3.6** устраняет вылет игры второго игрока, когда вы пользуетесь оружейным верстаком: мод пытался открыть верстак и на ПК напарника, где им никто не пользуется, и игра останавливалась в собственном коде (найдено по логам, которые прислал игрок). Причина показана двумя настоящими логами и кодом игры, а не живым запуском: верстак в лаборатории поднять не удалось. **Версия 0.3.5** устраняет вылет при закрытии игры, когда вы связаны с напарником через Steam (его нашёл родственный мод для Revelations 1; здесь он воспроизведён на настоящей паре Steam и исправлен) и показывает прицеливание напарника вверх и вниз (раньше его персонаж всегда целился горизонтально). **Версия 0.3.4** добавляет ожидание напарника при смене области с подсказкой и вызовом (G или L3+R3, удержание до 90 с), страницу «Настройки совместной игры» в собственном меню паузы игры (на 12 языках, для сетевой игры и разделённого экрана), метку с названием мода, версией и ссылкой на титульных экранах, а также улучшения для собственного разделённого экрана игры на одном ПК (см. ниже).

### Разделённый экран на одном ПК (0.3.4)

У игры есть собственный локальный кооператив (второй игрок входит кнопкой Start второго геймпада, в меню паузы есть строки «Разделить экран» / «Закончить разделённый экран»); он работает на одном ПК без второго компьютера. Мод добавляет к нему:

- **Клавиатура и мышь для первого игрока и ОДИН геймпад для второго.** По умолчанию выключено: переключается строкой «Игрок 1» на странице настроек совместной игры в меню паузы или параметром `split_keyboard=1` в `rev2_coop.ini` (`%LOCALAPPDATA%\CAPCOM\RESIDENT EVIL REVELATIONS2`).
- **Две раскладки.** Оригинальная раскладка игры (два смещённых вида: сверху слева и снизу справа) или **слева и справа** (по одному высокому виду на игрока): переключается строкой «Раскладка экрана» на той же странице сразу во время игры и сохраняется (`split_layout=0|1` в `rev2_coop.ini`). В раскладке «слева и справа» поле зрения расширено под узкую половину, а интерфейс игры вписан в каждую половину; субтитры сохраняют пропорции в обеих раскладках. Ролики и меню остаются на весь экран.
- **Страница «Настройки совместной игры» в меню паузы** показывает название и версию мода, а также настройки текущего режима (сетевой игры или разделённого экрана).

### Другие версии игры (0.3.3)

Рекомендуется лицензионная копия; на других версиях стабильная работа не гарантируется. Установщик знает две сборки `rerev2.exe`: Steam 3658995 и её копию со снятой оболочкой Steam (код игры тот же, сверено побайтно). Для любого другого `rerev2.exe` установщик показывает его SHA-256 и размер и спрашивает «Всё равно установить?»; при согласии мод ставится и сам отключается там, где игра не совпадает с ожидаемыми байтами. Друзьям Steam нужен клиент Steam; на копии без настоящего Steam подключайтесь по IP-адресу хоста. Если что-то не работает, пришлите SHA-256 из установщика и zip от `coop\Collect logs.bat`.
