# Character art and animation

The playable characters and the crowd use the same local cosmetic rig. The look seed selects facial proportions, hair, skin, clothing colours and accessories. Its low bit matches the presentation used by the fictional names. A uniform change preserves the underlying face. Appearance generation has no player, bot or team flag. The visible security uniform still identifies its job.

## Runtime

- `Source/DoubleTake/Cast/PartyFigure.cpp` attaches two transient procedural meshes to the character capsule. The body and the head use the lit `/Game/Nadine/M_Vertex` material. Collision and navigation stay on the gameplay actors. The local head is visible to scene captures and hidden from the main camera.
- `PartyRig.cpp`, `PartyFace.inl` and `PartyWardrobe.inl` generate the head, eyes, hair, eight outfit types, shoes, jewellery and hands. The local hands each have 1,645 vertices and 3,266 triangles. The remote versions each use 540 vertices and 1,056 triangles. They share joint locations, skin weights and grasp poses.
- `PartyMotion.inl` poses the arms and legs with a two-link inverse kinematics solver. Each hand includes a palm, three joints per digit and a wrist joint that follows forearm rotation. The right hand supplies the world transform for the held prop. The left hand can support a raised book or camera. Serving uses a level palm. Cards, radios, bottles, glasses and cameras each have a different thumb pose. The local camera prop lowers during a photograph.
- The body updates every frame for the local player. Remote skinning slows at 4.05, 8.8 and 17.5 metres and when off-screen. The game still updates the position of the entire figure every frame. Visible heads within 5.3 metres receive blink and speaking movements when the expression changes.
- The rig consumes replicated appearance and gesture state plus local motion. Item ownership, line of sight, use distance, transaction cancellation, seating authority and win conditions are handled by the gameplay code. The rig has no effect on the server's decision to accept an action.

## Data provenance

The embedded head and hand data derive from the MakeHuman Community core graphics assets. The [asset licence](https://static.makehumancommunity.org/about/license.html) and [character generator reuse guidance](https://static.makehumancommunity.org/mpfb/faq/build_other_chargen.html) identify these assets as [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The base mesh credits Data Collection AB, Joel Palmius and Jonas Hauquier in 2020. The game's C++ rig and the conversion tools are original project code. Neither MakeHuman nor Blender runs inside DoubleTake.

| Input | Use |
| --- | --- |
| [MPFB2 base mesh](https://github.com/makehumancommunity/mpfb2/blob/30c159e4632ce72a6c0c6ec9650987cf432608cc/src/mpfb/data/3dobjs/base.obj) | Head, wrist, palm and digits only |
| [Morph targets](https://github.com/makehumancommunity/mpfb2/tree/30c159e4632ce72a6c0c6ec9650987cf432608cc/src/mpfb/data/targets) | Six adult head shapes, eye closure, smile and mouth motion |
| [CC0 default skin weights](https://github.com/makehumancommunity/mpfb2/blob/30c159e4632ce72a6c0c6ec9650987cf432608cc/src/mpfb/data/rigs/standard/weights.default.json) | The two strongest hand influences per vertex, retargeted to the DoubleTake joints |
| [MakeHuman system asset pack](https://static.makehumancommunity.org/assets/assetpacks/makehuman_system_assets.html) | Six diffuse skin maps sampled at mesh vertices |

The optional conversion scripts pin MPFB2 revision `30c159e4632ce72a6c0c6ec9650987cf432608cc`. They check the 29 original input files against `Tools/Cast/sources.sha256`. The project embeds the resulting numbers in `HeadData.inl` and `HandData.inl`. Opening, compiling and running the game requires no source downloads, paid accounts or Python packages.

## Reproduce the checks

From the project folder on this Mac, run the following commands in Terminal. They need Python 3 and a C++20 compiler. They compile the production geometry and pose code in a temporary directory. The small harness extracts only the three game enum declarations from `DTTypes.h`.

```sh
python3 Tools/Cast/check.py
python3 Tools/Cast/check.py --sanitize
```

The following optional commands require NumPy, Pillow and network access. They regenerate the embedded values in temporary storage and compare them to the checked-in files. To intentionally replace a generated file, remove `--check` from the corresponding command.

```sh
python3 Tools/Cast/bake_faces.py --check
python3 Tools/Cast/bake_hands.py --check
```

## Results on 21 December 2026

Both ordinary and AddressSanitizer plus UndefinedBehaviorSanitizer runs passed on Apple Silicon. Fresh downloads reproduced both data files exactly. The baked head template has 4,295 vertices and 8,536 triangles before eyes, hair and accessories.

| Offline check | Result |
| --- | --- |
| Eight look seeds × eight outfits × two views | 128 combinations passed |
| Twelve gestures × eleven carried states × two pose conditions | 33,792 fully skinned poses passed |
| Two hands per look and outfit in both views | 256 checks passed for connected skin, winding and the single wrist opening |
| Six prop types, raised and lowered, across 64 local combinations | 768 thumb and finger proximity checks passed |
| Geometry and motion | Finite poses, unit normals, valid indices, bounded reach, shoe spacing, seated soles, tray and plate level, towel contact, glass tilt, facial motion and item release passed |
| Largest tested geometry | 8,396 head vertices, 6,487 body vertices and 28,599 combined triangles |
| Standalone CPU sample | One release-mode run averaged 0.613 ms to pose and skin 32 figures with 121,318 body vertices, over 64 batches |

That timing excludes Unreal component updates, buffer uploads, rendering and all gameplay. It does not predict the frame rate of an actual party. The hand checks use the dimensions of the prop surfaces with tolerances below one centimetre. They cannot detect all small intersections with bevels, trim or nearby furniture.

## Remaining visual checks

Look down while standing and crouching. Inspect an invitation and watch the thumb and index finger as the card rises. Check the glass rim on a sip, swing the camera between deck and ceiling, and inspect a tray on a stairway. Use a second client or a mirror to check poses from the other side. Confirm that a cancelled handoff removes the old object promptly and that the local camera stays out of photographs.

The characters remain stylized. Facial speech follows the gesture timer and has no phoneme alignment. Walking and cloth motion are procedural. The pose solver has no collision sweep against counters or other people. Tight seating, rapid aim changes and large props can still produce clipping. The offline checks do not exercise Metal, mirror visibility, the Unreal camera, replication or network contention.
