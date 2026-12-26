# Private playtest networking

## Session boundary

A standard Unreal listen server owns the round. `UDTGameInstance` in `Source/DoubleTake/Network` provides Host, Join, Leave and travel-failure handling. `IDTSessionDiscovery` is the discovery interface used by the Join menu. `DTNet::FLan` is its local UDP implementation. There is no login, cloud matchmaking, paid service or store dependency.

A host receives small versioned discovery requests on UDP 17779 and replies with the game port and occupied seat count. Join results are refreshed as the menu stays open. Direct entry also accepts an IPv4 address, optionally with the game port. This private prototype has no host authentication or public matchmaking. Play with people you trust on a private LAN. Leave the ports closed to the internet. The Mac property list contains a [local network usage description](https://developer.apple.com/documentation/bundleresources/information-property-list/nslocalnetworkusagedescription) for discovery and direct connections.

## Authority

- The four seats exist independently of network connections. Humans take over the first open seat in the order imposter, guard, imposter, guard. A team change is granted only in the lobby. Bots occupy the remaining seats. Readiness starts a three-second countdown and each round has a server deadline.
- The game mode and party state own the population, randomized roster, observations, items and action reservations. Each player's inventory, manifest, inspected card and prompts live on the owning controller. The public game state carries score, time, events and music. All visible people share the same character type. The interface never marks a character as human.
- Requests are checked against the current round, possessed pawn, authoritative eye direction, reach, obstructions, current action and item or station revision. Time-consuming actions revalidate during their hold. Transfers check the item's unique number, ownership, proximity and capacity again on acceptance. A lost packet for a sound or a caption cannot grant an item.
- A disconnect frees the seat, cancels actions, clears the input posture and leaves the same body for the server AI. A new connection can take over an empty seat. The host closing the session ends the game for everyone. No host migration or Internet relay is implemented.

## Future platform work

A Steam prototype would need its own session provider, identity and invitation handling, a platform transport or address resolver in front of travel, and appropriate build and entitlement setup. The existing IPv4 parser deliberately accepts only local playtest-style numeric endpoints and localhost. Keep those validation rules separate from a future platform's identity format. The game rules, role slots and replicated actors do not depend on a discovery provider.

## Repeat the local checks

From the project root, run `python3 Tools/QA/loopback.py --case Browse` or `python3 Tools/QA/loopback.py --case Direct`. Add `--exe "/full/path/to/DoubleTake.app/Contents/MacOS/DoubleTake"` to exercise a packaged development build. Use `--case Capacity` for the separate full-lobby test. It launches five instances and is best run against the packaged game. Test ports default to 7793 for game traffic and 17779 for discovery. Each test uses the loopback adapter and isolates player preference writes. Keep a different log folder per run with `--logs`.

Do not use the test flags for ordinary play. They drive actions in a test-only session, shorten a round and exit. A successful loopback test verifies the Unreal connection and gameplay flow on one machine. Separate computers, router isolation, macOS firewall decisions, Wi-Fi loss, and physical controllers require human playtesting.
