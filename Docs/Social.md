# A night aboard Nadine

The social director runs on the server. It receives public observations of people on deck. A person's seat, input device and status as a human or bot are absent from those observations. The separate match code decides who saw an incident, when a report reaches a guard and what an accusation costs.

## What to try

* Greet a guest, ask about the invitation, then speak again. Recent conversations, repeated checks and accusations affect the reply. Friends can name a host or remember the last two digits on a companion's seal.
* Watch the outdoor bar. A guest can place an order, wait for service and carry the drink away. Waiters move between the galley and tables. The photographer, organizer, crew, assistant and house security have different routes.
* Face a nearby idle guest and wave or raise a camera. A guest with a drink can join a toast. Outgoing guests may join a dance. People across a wall or on a different deck should stay out of the exchange.
* A dash across the deck or a radio in the wrong hands can draw attention. An innocent guest can perform either behavior. Ask for details before accusing anyone.

## Integration

| File | Responsibility |
| --- | --- |
| `Source/DoubleTake/Social/PartyMind.h` | Server API. Times are elapsed round seconds. Positions are world-space feet in centimeters. |
| `PartyRoster.cpp` | Seeded identities, outfits, temperaments, sponsor affiliations, relationships, invitation serials and conversation memory. |
| `PartyMind.cpp` | Role schedules, companion trips, spot reservations, service, group conversations, gestures, incidents and event reactions. |
| `DeckRoutes.cpp` | World traces, moving-opening probes, path following, soft pedestrian separation and bot handoff. |
| `DeckWalk.h` | Two-surface grid, connected regions, cached A* search scratch and local graph edits. |
| `../Scenery/DeckPlan.cpp` | The ordered social destinations, starts and fixture plan. Update the named spans in `PartyMind.cpp` when their order changes. |

Call `Build` after the deck and solid furnishings register collision. Keep the director alive between rounds and call `Reset` with the new seed and unique positive ambient IDs. Pass all attendees to `Think` at 5 Hz. Apply its intents through the server's pawn code. The same `Advance` route follower serves the four mission roles and the ambient cast at movement cadence. Call `Talk` with the listener's ID and the speaker's ID only after the game validates a targeted interaction. Call `Witness` after the game verifies observation. Passive dialogue has no authority to award points or detain anyone.

The installation supports 14–36 ambient people plus four mission roles. The roster has ten recurring specialist positions plus other guests. The bartender, DJ and chef usually remain at their stations. Every other person is free to visit other areas. Conversation fatigue clears after about 32 seconds without a check by that speaker. A recent accusation lasts longer. A witness can repeat the last report for 32 seconds.

## Checks

Run `Automation RunTests DoubleTake.Social` with a Development editor build. The manifest case generates 96 seeded populations. The dialogue and reaction cases exercise memory, questioning, visibility and gesture cooldowns. Schedules advances 12 four-minute rounds with abstract point-to-point travel. Navigation isolates dynamic connectivity. DeckPhysics creates a temporary world with the real structural collision and matching solid fixture boxes. It checks cabin access, both decks, handoffs and a 24-person walk. These checks do not simulate human input or decide the mission winner.

The graph also has a standalone test. From the Unreal project directory run both commands.

```sh
Tools/Social/check_walk.sh
Tools/Social/check_walk.sh --sanitize
```

The optimized and Clang address/undefined-behavior sanitizer runs both matched an independent Dijkstra implementation on 5,760 synthetic path queries, including 1,312 unreachable cases, over 1,152 graph edits. The harness also removes and restores a ramp between stacked decks and verifies thin-wall rejection.

## Boundaries

Dialogue uses locally authored alternatives and synthetic wordless ambience. Guests follow finite routines, so lines and stops can recur. Nearby people try to pass one another and may briefly overlap in tight crowds. The navigation graph is tailored to Nadine's two decks and two stair ramps. Changing the hull or deck heights requires corresponding walkable-surface probes. Opening and closing a cabin updates a local graph patch. A completely sealed room is intentionally unreachable from outside.
