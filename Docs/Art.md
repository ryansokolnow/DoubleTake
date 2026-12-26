# Nadine · environment notes

## Where the look came from

The fictional dinner on this boat is DoubleTake's own setting. [YachtCharterFleet's Nadine profile and photography](https://www.yachtcharterfleet.com/luxury-charter-yacht-47983/nadine.htm) records a 50.5 m vessel with a 6.8 m beam and teak decks. This playable design measures 54 m by 13.6 m. The extra width gives the crowd and controller players room to pass along both sides of the salon.

[BoatTEST's account and salon photographs](https://boattest.com/article/sinking-121-nadine) informed the low superstructure, timber interiors, mirror, stepped decorative trim, flybridge and foredeck davit. [Power & Motoryacht's interview with crew](https://powerandmotoryacht.com/megayachts/sinking-of-the-nadine/) describes the added helipad and later midship extension. The game uses two accessible decks, a sunset drinks reception, two guest rooms, an open galley and a party on the marked landing pad. The deck plan, fictional party, graphics, material maps, ridge lines, paintings and boat models are original. No photographs, film stills or outside models are bundled.

## Finding your way

Looking forward from the waiting lounge at the stern, port is left and starboard is right. The following positions are in Unreal centimetres and measure from the character's feet.

| Area | Position | What to look for |
| --- | --- | --- |
| Waiting area | −2550, 0, 0 | Lounge and circular inlay behind the arrivals desks |
| Guest list | −2110, −285, 0 | Port check-in desk with pale stone top |
| Crew pass | −2110, 285, 0 | Starboard desk with spare tray and radio |
| Outdoor party | −1490, −124, 0 | Striped awning and bottle shelves opposite the turntables |
| Aft stairs | −1450, 345, 0 | Ascend toward the bow |
| Salon | −440, 0, 0 | Dining to starboard, lounge and manifest to port |
| Galley | 645, −245, 0 | Service corridor with two openings |
| Cabins | 235 or 602, 245, 0 | Sliding doors across from the galley |
| Powder room | 1037, 243, 0 | Shower and vanity mirror |
| Forward stairs | 1750, −345, 0 | Ascend toward the stern |
| Private bow | 1697, 0, 0 | Compass, service table and admission desk |
| Sun deck | −458, 0, 310 | Helipad and sun loungers |
| Bridge | 584, 0, 310 | Radar, wheel, brass gauges and horn controls |

## Modifying the environment

The level's yacht actor builds local visual meshes in C++ from `Source/DoubleTake/Scenery`. Physical collision and interaction placement have separate deterministic descriptions. This keeps clients with different graphics presets on the same walkable surface.

- `DeckPlan.cpp` owns spawn and social locations and all interactive fixture transforms. Keep social point order in sync with the social director. Check fixtures against the table heights and door clearances after layout changes.
- `DeckStructure.cpp` owns the main and upper floors, rail guards, bulkheads, counters, furniture envelopes and smooth slopes under the visible stair treads. The moving door slabs, openable furnishings, portable objects and occupants belong to gameplay.
- `Yard.cpp` batches custom extrusions, turned profiles, rail sections, upholstery and signage by material and area. `Architecture.cpp` cuts staggered teak boards to the hull outline. `Dressing.cpp`, `OuterDeck.cpp`, `Interior.cpp` and `Flybridge.cpp` build the room details.
- `Mediterranean.cpp` creates a graded skydome, a captured skylight, a low directional sun, atmospheric haze, moored boats, a coastal town and a moving water surface. The close ocean combines three travelling waves with a flowing normal map. Lamps and the turntable display respond to replicated party settings.
- `Tools/Scenery/MakeMaterials.py` deterministically generates the four seamless maps using Python with NumPy, SciPy and Pillow. Source PNGs are in `Tools/Scenery/Textures`. Unreal textures in `Content/Nadine/Scenery` and materials in `Content/Nadine` are already prepared for play. Regenerating PNGs alone does not change the cooked assets.

## Costs and scope

The Low preset reduces water updates, fixture lighting, geometry detail and shadow coverage. The active lighting budget responds to settings changes. Geometry density is selected at deck creation. Reload the map for every density change to take effect. The server can skip the visual build while retaining identical collision. The ocean, distant village and other boats are scenery. There is no navigable ocean or drivable vessel. The landing circle is a party space. Bar shelves, decorative stemware, fixed seating and wall art are set dressing. Pickups and usable chairs have separate interaction bounds.

`DoubleTake.Scenery.Access` exercises the static deck in an isolated Unreal physics world. It checks spawn clearance, unobstructed lanes, both ramps, attachment surfaces and direct sight lines to representative fixture bounds with the cabin doors open and closed. It is a geometric check. Live controller, rendering, networking and mission results belong in the playtest and development logs.
