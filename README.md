<div align="center">

<img src="art/logo.png" width="260" alt="A splat of space with the four controller buttons in it">

# AstroCouch

**Play Astro Bot Rescue Mission without VR: on your TV, from the couch, with just a DualShock 4.**<br>
No PSVR. No PS Camera. A smooth camera behind Astro, like in a modern 3D platformer.

![Game version 1.04](https://img.shields.io/badge/game-CUSA12392%20%C2%B7%201.04-2f6bff?style=for-the-badge)
![Needs GoldHEN](https://img.shields.io/badge/PS4-GoldHEN-ff5c60?style=for-the-badge)
![Licence GPL-3.0](https://img.shields.io/badge/licence-GPL--3.0-40e2a0?style=for-the-badge)

[**Download**](../../releases/latest) · [Install](#-install) · [Buttons](#-buttons) · [Problems?](#-problems) · [Build it](#-build-it-yourself)

</div>

---

## ✨ What it does

| | |
|---|---|
| 📺 **Plays on the TV** | Goes straight past the headset and camera setup. The picture fills the screen |
| 🎥 **Follows Astro** | The camera stays behind Astro, keeps out of walls and rides along in mine carts |
| 🎯 **Smooth aiming** | Hold L2: the camera glides to the VR view, and a white dot shows where your gadget points |
| 👾 **Bosses in VR view** | A wider picture that turns back to the boss by itself |
| 🎮 **Every move on a button** | Swipes, headbutts, leaning and blowing no longer need a headset or a microphone |
| 🤖 **The controller joins in** | It comes up for new gadgets and rescued bots, then gets out of the way |
| 🪐 **Menus as you know them** | Title and planets stay in the VR view. The camera goes behind Astro once he jumps into a level |

## 📦 Install

> [!IMPORTANT]
> You need a PS4 with GoldHEN and your own copy of the game, **CUSA12392 with update 1.04**. Nothing of the game is in here.

1. Close the game fully.
2. Download `astro-novr.prx` from [Releases](../../releases/latest) and send it to `/data/GoldHEN/plugins/` on the PS4 (FTP).
3. Add these two lines to `/data/GoldHEN/plugins.ini`:

   ```ini
   [CUSA12392]
   /data/GoldHEN/plugins/astro-novr.prx
   ```

4. Turn on plugins in GoldHEN's own settings on the PS4. If they are off, the game still asks for the headset.
5. Start the game. A message with the logo says **AstroCouch Loaded!**

To play in VR again, delete the second line, or put a `;` in front of it.

## 🎮 Buttons

| Button | What it does |
|---|---|
| **Left stick** | Move Astro |
| **Right stick** | Turn the camera |
| **✕** | Jump. Hold it in the air to hover |
| **□** | Punch. Hold and let go to spin |
| **L2** (hold) | Aim, with the right stick or by tilting the controller |
| **D-pad ↑** | Headbutt where the camera looks. Look up to hit things above you |
| **D-pad ← →** | Lean to the side |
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

## 🩹 Problems?

| What you see | What to do |
|---|---|
| Still asks for the headset | The plugin isn't loaded. Check the path and `[CUSA12392]` in `plugins.ini`, and that plugins are on in GoldHEN |
| "failed, see the log" | Your game is probably not 1.04. The mod then changes nothing |
| Something else | Open an issue, say which level it was, and add `/data/bsmods/astro-novr.log` (your PSN name is left out of it) |

## 🛠 Build it yourself

```sh
make test   # checks the code, no PS4 needed
make        # plugins land in bin/
```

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
- Camera and many places in the game: [ps-river](https://github.com/sormy/ps-river) by the shadPS4 Emulator Project (GPL-2.0-or-later)
- Hook and startup code adapted from [Custom4Saber](https://github.com/Mateusz-Dera/Custom4Saber)

Licence: [GPL-3.0](LICENSE).

<sub>AstroCouch is a fan project, not made or approved by Sony. Astro Bot, PlayStation and the button shapes are trademarks of Sony Interactive Entertainment.</sub>
