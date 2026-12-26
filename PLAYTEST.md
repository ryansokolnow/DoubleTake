# DoubleTake playtest guide

## Starting your first game

Already have the Mac game ZIP? Skip GitHub and open the file in Finder. For a GitHub download, sign in with the invited account, accept the invitation and open the [private releases page](https://github.com/ryansokolnow/DoubleTake/releases). A 404 usually means the active account lacks access. [Switch accounts](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/switching-between-accounts) if needed. The 0.9.0 Mac playtest requires M2 or newer on macOS 15 or later for its Metal SM6 shaders. If you are working from a source download, see the build instructions below.

1. Get [DoubleTake-Mac-Apple-Silicon.zip](https://github.com/ryansokolnow/DoubleTake/releases/latest/download/DoubleTake-Mac-Apple-Silicon.zip) from the host or the release assets. Extract it in Finder. Move the entire **DoubleTake.app** into Applications and double-click it.
2. Choose **Play**. In the lobby, select **Switch team** if you want to work security. Choose **Ready up**. A three-second countdown starts the round. You have four minutes.
3. Aim the center of the screen at a nearby person or prop. Walk closer or look down until the prompt changes. Keep aiming and hold the indicated button for timed actions. Release or move away to cancel.
4. Choose a rematch after the results to play with a new guest list. Use **F1** for a controls reminder.

The app is ad hoc signed and has no Apple notarization. If macOS blocks a trusted download, try opening it once and follow [Apple’s instructions](https://support.apple.com/en-us/102445) in **System Settings → Privacy & Security → Open Anyway**. Verify the release checksum first if you are unsure. Do not lower system-wide security settings.

## Playing together

Everyone should use the same release. Connect to the same trusted local network. Allow local network access if macOS asks. One player chooses **Host** and stays in the lobby. The others choose **Join** and select the host from the list. If discovery fails, enter the host’s local IPv4 address from the lobby. The game uses UDP 7777 by default and discovery uses UDP 17779. Guest Wi-Fi may isolate devices. Keep this prototype on a private network.

Use **Switch team** before readying. There are two seats per side and four humans maximum. Bots play any empty seats. When all humans are ready the host starts the countdown. A departing client hands their seat to a bot. If the host quits, the session ends and a player must host again. A GitHub invitation shares the build only. It does not connect different households for online play.

## Imposters

Both partners must sign the private book at the bow. Start at the stern facing the two check-in desks.

- **Guest route** — Walk to the left desk, look down at the open guest list and hold E. Meet two different guests, dance by the DJ for four seconds, win the card game or take two portraits. Read the bar tab and seating plan for clues that help your cover.
- **Employee route** — Check in at the right desk. Use a tray to serve a guest or work the service bell near the dining area. Look for the wardrobe inside to change clothes.
- **Finish** — Continue toward the front of the yacht through the salon and galley or along the side deck. Look at the private book and hold E for about 2.4 seconds. Both imposters need to sign. Stay near an escorted partner and use the rescue prompt to help them.

![Walk up to the guest list, then look down at the book to check in.](Docs/GuestDesk.png)

## Security

Request an invitation with E. Compare the name, serial number and sponsor against the manifest with M. Question with F, look for inconsistent answers and listen to staff reports. Some innocent guests behave oddly. The game does not label humans.

After inspecting an ID, hold **B on the keyboard** or **left trigger + X / Square** on a controller within 30 seconds to begin an escort. Take the suspect to the waiting area at the stern. Two confirmed stops or a timeout win the round for security. Each mistaken stop suspends the guard for 12 seconds. Three mistaken stops give the imposters the win.

![Request an invitation and compare its details with the guest manifest.](Docs/Invitation.png)

## Controls

| Action | Keyboard and mouse | Xbox / PlayStation |
|---|---|---|
| Move and look | WASD and mouse | Left and right sticks |
| Sprint, crouch | Shift, C or left Ctrl | Left stick click, right stick click |
| Slow walk, focus | Left Option / Alt, right mouse | Light stick movement, left trigger |
| Lean left or right | Q or R | Left or right shoulder |
| Interact, accept | E or left mouse | Right trigger |
| Secondary, decline, question | F | X / Square |
| Jump, confirm menu | Space, Enter | A / Cross |
| Cancel or drop | X or Backspace | B / Circle |
| Inventory | Tab or I | Y / Triangle |
| Use held item, radio | T, V | D-pad right, down |
| Dance, show pass or manifest | Z, M | D-pad left, up |
| Offer to a nearby player | G | Left trigger + D-pad up |
| Place an object | Y or F at a surface | Secondary at a surface |
| Escort after checking ID | Hold B | Hold left trigger + X / Square |
| Clean recording, pause menu | H, Esc or P | View / Create, Start / Options |

Use W/S or arrows and Enter in menus. In the address menu the controller can select digits, enter them with Y / Triangle and erase with X / Square. Opening the pause menu does not freeze a network game. The settings menu includes motion, sensitivity, dead zones and inversion.

## What to try

Pick up, inspect, carry, place, offer and drop objects. Try a seat, the refrigerator, a drawer, a door or a knock. Order at the bar, join a conversation, use the camera, play cards and change an outfit. Try the lighting and music controls. Have two people try to pick up the same prop. Check that only one gets it, offer it to the other, then walk away before they accept. Test a rematch and switch sides.

## Recommended settings

Start at **Low** on an 8 GB Apple Silicon Mac, 1280 × 720, 18 party characters. Low uses 78% internal resolution and a 45 fps limit. Medium uses 87% and a 60 fps limit. High and Cinematic target full resolution. Try Medium or above for the mirror. Reduce motion intensity for a steadier view. Limits are targets and performance depends on hardware.

## Running the source project

Download and extract the whole source folder. Use Unreal Engine 5.9 and its compatible compiler. Mac requires full Xcode and the Metal tools. The Mac launcher looks under `/Users/Shared/Epic Games/UE_5.9`. From a Terminal in the project folder, run the following.

```bash
bash "Play DoubleTake.command"
```

This compiles DoubleTakeEditor and starts the Unreal game window. Leave Terminal open. For the editor, run `bash Tools/Run.sh` after compiling. The game uses DoubleTakeGameMode on the Nadine map. To cook a Mac development app, run `bash Tools/PackageMac.sh`. The output is written beside the checkout under DoubleTake-Development. Windows users with UE 5.9 and Visual Studio C++ can try the included .bat launcher. Windows has not been built or tested here.

## Testing and limitations

- The Mac editor and game C++ targets compiled. Eight native automation checks passed. A 100-round simulated run produced 58 imposter wins and 42 security wins. Human balance is unmeasured.
- The initial packaged build passed 206 headless checks and 39 simulated input checks. The first rendered launch exposed a Metal shader crash. The release includes the standard light-grid fix. Its standalone app passed 206 interaction and asset checks, 39 synthetic input checks and a 15-view Metal tour. The extracted ZIP passed the same tour with a non-realtime audio mixer. See [development notes](DEVELOPMENT.md) for build history.
- Two separate Unreal game processes on one Mac, repeated using the unzipped game, passed 35 discovery checks and 34 direct connection checks. This included ready-up, movement, an item race, transfer, results, rematch and a disconnect. [Network test commands](Docs/Network.md) are included.
- Separate computers, real Bluetooth controllers, Windows, WAN play and long sessions remain unverified. There is no Steam integration, relay, voice chat or host migration. Characters and interiors use procedural art. Hand grips, crowd paths and scenery can clip.

Next priorities are two-machine testing, physical controller testing, profiling longer rounds, and improving character animation and collision. For bug reports include the build version, role, location, last action and what the other player saw.
