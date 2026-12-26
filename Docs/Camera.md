# The eyeglass camera

DoubleTake treats the wearer’s eyes as the stable reference. The game uses landscape framing so a player can steer, look for a friend and track someone passing by. Real devices and different recording modes crop and stabilize footage differently. The numerical values below are game tuning choices, with no optical calibration implied.

## Reference viewing

- [C Squared’s Ray-Ban Meta demonstration](https://www.c-squared.org/post/review-ray-ban-meta-smart-glasses) shows a first-person kitchen view. In the opening sequence the bright window remains in the upper field while forearms enter from below and objects pass close to the lens. This informed the lower resting grip and the decision to raise a card only while inspecting it.
- In the brief hands-on clip in [Solent Spectacles’ review](https://www.solent-spectacles.co.uk/post/tech-meets-trend-an-honest-review-of-the-ray-ban-meta-smart-glasses), looking down reveals shoes before a left-hand reach. That framing informed the downward eye offset, seated pose and full body below the glasses. The edited café clip includes external views, so it was useful mainly for the relative proximity of other people.
- [Meta’s launch reel](https://about.fb.com/news/2023/09/new-ray-ban-meta-smart-glasses/) includes a close musical performance insert. It helped frame hand activity in an occupied scene. The edit and graphics make it a poor source for inferring timing.
- [Meta’s street photography guidance](https://www.meta.com/ai-glasses/learn/street-photography/) discusses walking, quick turns and bumps while moving among people. [Currys’ hands-on report](https://www.currys.co.uk/techtalk/smart-tech/wearable-ideas/ray-ban-meta-smart-glasses.html) and [PetaPixel’s camera review](https://petapixel.com/2023/10/31/ray-ban-meta-smart-glasses-ii-review-a-stylish-camera-for-your-face/) informed the choice to keep a broad, steady centre and allow only restrained residual motion. The crowd and indoor/outdoor transitions on Nadine are original gameplay approximations.

The reference clips stay outside the project and are absent from the build. [Yacht references and the deck layout](Art.md) cover the separate architectural study.

## Implementation

- `DoubleTakeCameraManager.cpp` starts at 166 cm above the feet. Sitting lowers the eye to 119 cm and crouching lowers it to 112 cm. A camera sphere sweep protects the side lean and reach from wall penetration. The local character uses a separate animated body pose.
- The base field of view is 93 degrees in the default landscape viewport. Sprint widens it up to 3 degrees. Focus narrows it by 18 degrees, or 32 with the camera. Near clipping is 3 cm. Lens fringe and grain are intentionally faint.
- Stride phase advances with distance. The eyes rise and fall twice per stride. Ground speed controls amplitude, which falls during focus. Acceleration and landing add short, bounded impulses. Head direction follows the input immediately and the shoulders turn at a limited rate.
- Exposure adapts at different rates entering and leaving shade. Use the salon doorway and the ramp from the bridge for comparison. Low removes or reduces some post-processing effects. Exact appearance depends on the Mac display and graphics preset.
- The motion setting reduces stride motion, roll, inertia and landing movement. Zero retains functional changes in eye height and the player’s intentional lean. H or the controller View button hides the gameplay overlay. Screenshots from the film camera temporarily hide the HUD. No microphone or laptop camera is accessed.

For regression checks use the native `-DTView=Tour` and `-DTView=Gallery` modes with `-game -windowed -DTLocalOnly -DTTestNoSave`. The controller event suite uses `-DTTestInput` with the latter two flags. The tests work in Development builds and should be omitted for play.
