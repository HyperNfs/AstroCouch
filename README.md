<div align="center">

<img src="art/logo.png" width="220" alt="A splat of space with the four controller buttons in it">

# AstroCouch

**Play Astro Bot Rescue Mission without VR: on your TV, from the couch, with just a controller.**<br>
No PSVR. No PS Camera. A smooth camera behind Astro, like in a modern 3D platformer.

![Game version 1.04](https://img.shields.io/badge/game-CUSA12392%20%C2%B7%201.04-2f6bff?style=for-the-badge)
![PS4 with GoldHEN](https://img.shields.io/badge/PS4-GoldHEN-ff5c60?style=for-the-badge)
![PS5 with nexHEN](https://img.shields.io/badge/PS5-nexHEN-ffb02e?style=for-the-badge)
![Licence GPL-3.0](https://img.shields.io/badge/licence-GPL--3.0-40e2a0?style=for-the-badge)

<img src="art/demo.gif" width="500" alt="Astro runs through levels with the camera behind him, and a gadget is aimed with the controller in view">

### [⬇️ Download](../../releases/latest)

[Install on PS4](#ps4) · [Install on PS5](#ps5) · [New to this?](#-explain-it-like-im-5) · [Buttons](#-buttons) · [Questions](#-questions) · [Problems?](#-problems)

</div>

---

## ✨ What it does

| | |
|---|---|
| 📺 **Plays on the TV** | Goes straight past the headset and camera setup. The picture fills the screen |
| 🎥 **Follows Astro** | The camera stays behind Astro, moves out of the way at walls and rides along in mine carts |
| 🎯 **Smooth aiming** | Hold L2: the camera glides to the VR view, and a white dot shows where your gadget points |
| 👾 **Bosses in VR view** | A wider picture that turns back to the boss by itself |
| 🎮 **Every move on a button** | Swipes, headbutts, leaning and blowing no longer need a headset or a microphone |
| 🤖 **The controller joins in** | It comes up for new gadgets and rescued bots, then gets out of the way |
| 🪐 **Menus as you know them** | Title and planets stay in the VR view. The camera goes behind Astro once he jumps into a level |

## 📦 Install

> [!IMPORTANT]
> You need a **jailbroken** console and your own copy of the PS4 game, **CUSA12392 with update 1.04**. Nothing of the game is in here.

| Console | File from [Releases](../../releases/latest) | Loaded by | Tested on |
|---|---|---|---|
| **PS4** | `astro-novr.prx` | GoldHEN | PS4 Slim, firmware 12.02 |
| **PS5** | `astrocouch-ps5.prx` | nexHEN | Firmware 7.00 |

Nothing in the mod depends on the firmware, so others should work too. Tried one? Tell us in an [issue](../../issues).

### PS4

**1. Get ready**
- Jailbreak the PS4 and load the newest GoldHEN for your firmware.
- Check the game: on its icon press **OPTIONS**, then **Information**. It has to say **CUSA12392** and version **1.04**.
- Close the game fully.

**2. Copy the plugin**
- Turn on the FTP server in GoldHEN's settings.
- On a PC or phone, open an FTP app and connect to the PS4's IP address, port **2121**, without a name or password.
- Put `astro-novr.prx` into `/data/GoldHEN/plugins/`. Make the folder if it isn't there.

**3. Tell GoldHEN about it**
- Open `/data/GoldHEN/plugins.ini`. Make the file if it isn't there.
- Add these two lines at the end, and leave what is already in it:

  ```ini
  [CUSA12392]
  /data/GoldHEN/plugins/astro-novr.prx
  ```

- Is there a `[CUSA12392]` already? Then only add the second line under it.
- Save the file and send it back to the same place.

**4. Play**
- Turn on plugins in GoldHEN's own settings on the PS4. If they are off, the game still asks for the headset.
- Start the game. A message with the logo says **AstroCouch v1.… loaded!**

### PS5

**1. Get ready**
- Jailbreak the PS5 and load [nexHEN](https://github.com/ItsJokerZz/nexHEN#getting-started). It also needs kstuff, so that the PS4 game can start.
- Install the **PS4** version of Astro Bot Rescue Mission (CUSA12392) with update 1.04. *Astro Bot* and *Astro's Playroom* for the PS5 are different games.
- Close the game fully.

**2. Copy the plugin**
- On a PC or phone, open an FTP app and connect to the PS5's IP address, port **2121**, without a name or password.
- Put `astrocouch-ps5.prx` into `/data/nexHEN/plugins/`.
- No FTP? Make a folder called `plugins` on a USB stick, put the file in it and leave the stick in the PS5.

**3. Turn it on**
- Go to **Settings › ★ nexHEN Toolbox › Plugins › Plugin Autoload**.
- Pick **Astro Bot Rescue Mission**, then press `astrocouch-ps5.prx` to turn it on.

<details>
<summary>Or by hand, in <code>/data/nexHEN/plugins.ini</code></summary>

```ini
[CUSA12392]
/data/nexHEN/plugins/astrocouch-ps5.prx?autoload
```

The `?autoload` at the end is needed on the PS5.

</details>

**4. Play**
- Start the game from the home screen. A message says **AstroCouch v1.… loaded!**
- Don't load the plugin while the game is running. It has to be there from the start, to skip the headset setup.

### Update or turn off

- **Update:** close the game and replace the old file with the new one.
- **Play in VR again:** on the PS4, put a `;` in front of the plugin's line in `plugins.ini`. On the PS5, turn it off in **Plugin Autoload**. Your saves stay as they are.

## 🧸 Explain it like I'm 5

Astro's game wants a VR headset. AstroCouch is a little helper that tells the game: *"No headset today, we use the TV!"* You only have to put the helper in the right place.

1. 🔓 **Unlock the console.** This is the jailbreak. Without it, helpers can't come in.
2. 📥 **Download the helper.** PS4: `astro-novr.prx`. PS5: `astrocouch-ps5.prx`.
3. 📦 **Put it in its box.** The box is a folder called `plugins` on your console. An FTP app on your phone or PC carries it there through your Wi-Fi.
4. 👉 **Tell the console who it helps.** PS4: write two lines in a small text file. PS5: pick Astro's game in the nexHEN Toolbox and press the helper's name.
5. 🎮 **Start the game.** Do you see **AstroCouch v1.… loaded!**? Then it worked. Sit down on the couch and play!

Didn't see the message? The helper is in the wrong box, or nobody told the console about it. Do steps 3 and 4 again.

The exact folders and lines are in the steps for [PS4](#ps4) and [PS5](#ps5).

## 🎮 Buttons

| Button | What it does |
|---|---|
| **Left stick** | Move Astro |
| **Right stick** | Turn the camera |
| **✕** | Jump. Hold it in the air to hover |
| **□** | Punch. Hold and let go to spin |
| **L2** (hold) | Aim, with the right stick or by tilting the controller |
| **D-pad ↑**, or **L2** + flick the controller up | Headbutt where the camera looks. Look up to hit things above you. Hold it to send a ball back that flies at you |
| **D-pad ← →** | Lean to the side. Also shakes things off your face |
| **Touchpad** (press) | Blow, for flowers and dandelions |
| **L3 + R3** | Switch between the camera behind Astro and the VR view (bosses are always in the VR view) |

### Gadgets

| Gadget | Aim | Use |
|---|---|---|
| 💧 Water, 🔫 machine gun | Hold **L2** | **R2** to shoot |
| 🪝 Hook | Hold **L2** at the ring | **R1** to throw, then hold **L1** to pull. Astro can walk on the rope |
| ⭐ Shuriken | Hold **L2** | **R1** to throw |
| 🚀 Catapult, at the end of a level | **Right stick**, at the gold rings | Hold **L1** or **R2** to pull back, let go to launch |

> [!TIP]
> The signs in the levels still show the moves of the VR version. Swipe up is **R1**, swipe down is **L1**, and pressing the touchpad to shoot is **R2**.
> Swiping on the real touchpad works too.

## 💬 Questions

**Do I need a PSVR, a PS Camera or PS Move controllers?**<br>
No, just the console, the TV and a controller.

**Does it work with another version of the game?**<br>
It is made for CUSA12392 with update 1.04. With a different version it changes nothing and says "failed, see the log".

**What about my save?**<br>
It stays as it is. You can switch between VR and AstroCouch whenever you like.

**Is it the same as the Astro Bot game for the PS5?**<br>
No. This is *Astro Bot Rescue Mission* from 2018, which was only made for PSVR.

## 🩹 Problems?

| What you see | What to do |
|---|---|
| Still asks for the headset (PS4) | The plugin isn't loaded. Check the path and `[CUSA12392]` in `plugins.ini`, and that plugins are on in GoldHEN |
| All of that is right, and it still asks (PS4) | Update GoldHEN. With an older beta on firmware 14.02, [no plugin loaded at all](https://github.com/GoldHEN/GoldHEN/issues/437) for someone |
| Still asks for the headset (PS5) | The plugin isn't loaded, or came too late. Turn it on in **Plugin Autoload**, close the game and start it again |
| The PS5 crashes when the game starts | nexHEN has an [open report](https://github.com/ItsJokerZz/nexHEN/issues/193) of this with plugins that load by themselves on 14.42. Turn the plugin off and tell us your firmware |
| "failed, see the log" | Your game is probably not 1.04. The mod then changes nothing |
| You see through a wall | Known: it still happens in some places, and a fix is being tested. Turn the camera a little. Telling us the level helps |
| Something else | Open an [issue](../../issues), say which console, firmware and level it was, and add `/data/bsmods/astro-novr.log` (your PSN name is left out of it) |

## 🛠 Build it yourself

```sh
make test   # checks the code, no console needed
make        # plugins land in bin/
```

`bin/astro-novr.prx` is the plugin for both consoles; the PS5 download is the same plugin under the name `astrocouch-ps5.prx`.

You need clang, lld and the [OpenOrbis toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) in `~/ps4-tools`. The GoldHEN plugin SDK is
downloaded there by itself. A few tests look at the game's own code; without your own decrypted `eboot.elf` (`make test GAME=path`) they are left out.

<details>
<summary><b>What is in which file</b></summary>
<br>

| File | What it is |
|---|---|
| `astro-novr.c`, `astro-novr.h` | The mod: picture, buttons, aiming, the controller |
| `astro-camera.h` | The camera behind Astro: only numbers in and out |
| `astro-world.h` | Finds Astro and other things in the level |
| `astro-coop.c`, `astro-coop.h` | An experiment for two players, one in the PSVR and one at the TV. Never tried yet; don't use it together with this mod |
| `bsmod.h`, `bsreloc.h` | The base: hooks and log, shared with the Beat Saber mods. Copy fixes to both |
| `NOTES.md` | What was found in the game, and every test so far |

</details>

## 💙 Credits

- Made by **HyperNfs**
- PS5 testing: **MaQ**, who tested build after build and found many of the bugs fixed in 1.1
- Camera and many places in the game: [ps-river](https://github.com/sormy/ps-river) by the shadPS4 Emulator Project (GPL-2.0-or-later)
- Hook and startup code adapted from [Custom4Saber](https://github.com/Mateusz-Dera/Custom4Saber)

Licence: [GPL-3.0](LICENSE).

<sub>AstroCouch is a fan project, not made or approved by Sony. Astro Bot, PlayStation and the button shapes are trademarks of Sony Interactive Entertainment.</sub>
