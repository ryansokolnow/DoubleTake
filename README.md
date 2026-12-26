# DoubleTake • The Imposters

A first-person 2v2 social deception game aboard Nadine, a fictional yacht on the French Riviera in 1996. Get two imposters past the party staff, or work security and catch them before they sign the book at the bow.

**[Download the Mac game](https://github.com/ryansokolnow/DoubleTake/releases/latest/download/DoubleTake-Mac-Apple-Silicon.zip)** · [Release notes](https://github.com/ryansokolnow/DoubleTake/releases/latest) · [How to play](PLAYTEST.md)

![The actual Unreal Engine title screen at the guest list](Docs/Title.png)

## Play on a Mac

1. If the host sent you the Mac game ZIP directly, go to step 3. For GitHub, accept your invitation and sign in with the invited account. Seeing a 404? [Check the active GitHub account](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/switching-between-accounts).
2. Download [DoubleTake-Mac-Apple-Silicon.zip](https://github.com/ryansokolnow/DoubleTake/releases/latest/download/DoubleTake-Mac-Apple-Silicon.zip). Version 0.9.0 needs an M2 or newer chip with macOS 15 or later. The game includes its Unreal runtime.
3. Unzip the app, move **DoubleTake** to Applications and open it. Choose **Play → Ready up** for solo play. Bots fill all empty seats.
4. Look down at the open guest list and hold **E** to check in. Press **F1** for controls. See [the playtest guide](PLAYTEST.md) for both roles.

The private app has a local signature and no Apple notarization. If macOS blocks a copy you trust, use [Apple’s instructions](https://support.apple.com/en-us/102445) for **Privacy & Security → Open Anyway**.

## Play with a friend

Use the same build and the same private local network. One person picks **Host**. The other picks **Join**, then selects the host or enters the host’s local IPv4 address. Use **Switch team** to change sides. Once everyone chooses **Ready up**, the countdown begins. There is no public lobby or Internet relay.

## Run from source

Choose **Code → Download ZIP** and extract the entire folder or clone this repository. Assets are included in Git. There is no Git LFS setup or separate art download.

- **Mac** with Unreal Engine 5.9 and Xcode configured for C++ development — double-click **Play DoubleTake.command**. Alternatively run `bash "Play DoubleTake.command"` in the extracted folder.
- **Windows** with Unreal Engine 5.9 and Visual Studio with Game development with C++ — run **Play DoubleTake.bat**. This path is provided for source testing and has not been verified on Windows.
- **Developers** can open `DoubleTake.uproject` after compiling the editor target. The start map is `/Game/Nadine/TheImposters`. Set `UE_ROOT` to a custom UE 5.9 installation directory if necessary.

Keep the project and the private playtest among invited testers.

[Playtest guide](PLAYTEST.md) · [Networking](Docs/Network.md) · [Party simulation](Docs/Social.md) · [Camera](Docs/Camera.md) · [Art](Docs/Art.md) · [Characters](Docs/Cast.md) · [Development log](DEVELOPMENT.md)
