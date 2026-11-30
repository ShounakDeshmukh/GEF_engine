# Changelog

All notable changes to Deadlock are documented here. This project adheres to
[Semantic Versioning](https://semver.org/). Only `include/engine/` is covered by
the version contract.

## [0.5.0] - 2026-11-30

Pool allocator and pooled Scene storage. Consuming repos should pin
`GIT_TAG v0.5.0`.

### Added

- `engine::memory::poolAllocator<T>` - a fixed-capacity pool that reserves memory for `n`
  objects up front; `create()` / `destroy()` run in constant time through a free list.
- `engine::memory::objectAllocator<T>` - one wrapper for heap (`new`/`delete`) or pool
  allocation, chosen at construction, so code that uses it works the same in both modes.
- `Scene::reservePool<T>(n)` and `Scene::reserveEntities(n)` - back a component type, or the
  entities' Transforms, with a pool of `n`. Adding past the limit throws `std::length_error`.
  The default stays heap allocation, so existing games are unaffected.
- `engine::componentTable<T>` - the storage behind each component type.

### Changed

- `Scene::all<T>()`, `transforms()`, `rigidBodies()`, `colliders()`, `shapes()`,
  `spriteAnimations()` and `texts()` return `componentTable<T>&` instead of
  `std::unordered_map<EntityId, T>&`. It iterates, finds and erases the same way, so range-for
  loops with structured bindings and `.size()` keep compiling; only code that names the
  `std::unordered_map` type needs updating.
- Copying a Scene gives the copy its own pools of the same capacities.

## [0.4.0] - 2026-11-09

Events, networked events, replay and input chords. Consuming repos should pin
`GIT_TAG v0.4.0`.

### Added

- `engine::events::eventManager` - `subscribe<T>`, `raise(event, tick, priority)` and `run()`;
  events are ordered by (tick, priority, raise order) on `gameTime` ticks, with
  `maxEventsPerRun` capping each run. `simpleEvent` is the base of every event.
- Networked events - types with `kType`, `encode()` and `decode()`; `receive()` queues decoded
  messages as remote events. Accepting a type from the network is opt-in via
  `subscribe<T>(handler, true)`.
- Common events in `engine/events/commonEvents.hpp`: `inputEvent`, `inputChordEvent`,
  `collisionEvent`, `deathEvent`, `spawnEvent` and the replay control events, plus
  `raiseInputEvents()`, `raiseCollisions()` and `inputMapper` (chords via `addChord`).
- `engine::replay::replayRecorder` and `replayController` - keyframe + delta recording of the
  Scene in a rolling buffer, played back into a separate Scene at up to
  `kMaxPlaybackSpeed` (8x).
- `SimulationThread::showScene` - publish a different Scene (e.g. a replay) in RenderFrames.
- Examples: `event_replay_demo` and `networked_events_demo`.
- `Collider::offset` - the collision box starts offset from the Transform, to fit a sprite's
  opaque area.
- `Shape::flipX` and a `flipX` argument on `Renderer::drawTexture` - mirror a texture or sprite
  frame left to right (ignored for tiled draws).

### Changed

- Message types from `0xFF00` up are reserved for the engine's common events.
- Snapshot format version 2: snapshots carry the collider offset and `flipX`, so processes on
  0.3.0 and 0.4.0 can't share a session.

## [0.3.0] - 2026-10-19

Generic components, a camera, and a second snapshot format with a benchmark. Consuming repos
should pin `GIT_TAG v0.3.0`.

### Added

- `Scene::add<T>`, `get<T>`, `has<T>`, `remove<T>`, `all<T>`, `each<T...>` - any
  copy-constructible type is a component.
- `Renderer::setCamera` / `camera` - world offset applied by `drawEntities`.
- `networking::SnapshotFormat` and `sceneReplicator::setFormat` - Binary or JSON snapshots;
  `apply()` reads both.
- `bench/netbench` and `bench/plot.py` - snapshot format benchmark (see `bench/README.md`),
  with results in `bench-results/`.

### Changed

- RigidBody, Collider, Shape, SpriteAnimation and Text use the generic component storage. The
  named accessors are unchanged; the out-of-range message is now `Scene::add: unknown EntityId`.

## [0.2.0] - 2026-09-30

Adds a simulation thread and client-server and peer-to-peer networking. Consuming repos should
pin `GIT_TAG v0.2.0`.

### Added

- `engine::SimulationThread` - fixed-step ticks on a dedicated thread, with optional subsystem
  threads, publishing a `RenderFrame` for main to draw.
- `engine::threading::LatestValue` and `engine::threading::ThreadSafeQueue` - latest-wins and
  FIFO handoff between threads.
- `engine::KeyboardState` - value copy of keyboard state, captured on main and handed to the
  simulation thread.
- `engine::networking` transport: `publisher` / `subscriber` (topic pub/sub) and
  `requestHandler` / `responseHandler` (request/reply), for fixed-size and variable-length
  (`Bytes`) messages, with receive and reply timeouts.
- `engine::networking::sessionServer` and `sessionClient` - client-server sessions: join, roster,
  a server thread per client, snapshots in each client's update reply, reliable ordered
  messages, heartbeats and timeouts, and per-client `stats()`.
- `engine::networking::peerSession` - hybrid peer-to-peer: the server provides shared objects
  and the roster, and each peer's own entities go directly to the other peers.
- `engine::networking::sceneReplicator` - converts a `Scene`'s replicated entities to snapshot
  bytes and back, keyed by `NetId`.
- `engine::ClientId` and `engine::NetId` in `engine/ids.hpp`, and `engine::networking::Bytes` /
  `ByteView`.
- `Timeline(const std::int64_t* counter, std::int64_t unitsPerSecond)` - a root timeline on a
  counter of any rate. The default is still one unit per microsecond.

## [0.1.0] - 2026-09-06

First tagged release. Consuming repos should pin `GIT_TAG v0.1.0` instead of `main`.

### Added

- `engine::Window` - SDL-backed OS window with event pumping and a close flag.
- `engine::Renderer` - hardware-accelerated drawing: solid rects, texture loading,
  sprite sheets (`SpriteSheetLayout::grid`), entity batch draw, and text rendering
  with a per-entity rasterization cache (`deleteCachedText`, `clearTextCache`).
- `engine::ScalingMode` - `Constant` and `Proportional` logical presentation modes,
  switchable at runtime.
- `engine::Scene` - entity storage with `Transform`, `RigidBody`, `Collider`,
  `Shape`, `Text`, and `SpriteAnimation` components.
- `engine::PhysicsSystem` - gravity integration, AABB collision tests, and
  collision overlap queries.
- `engine::Timeline` and `engine::Stepper` - pausable, speed-scalable timeline with
  fixed-step iteration and dropped-tick accounting.
- `engine::InputHandler` - scancode-based keyboard state queries.
- `engine::log` - leveled logging with `{}`-style formatting.
- `engine::engine` alias target, so a typo in a consumer's `target_link_libraries`
  fails at configure time rather than silently linking nothing.
- `ENGINE_BUILD_TESTS` and `ENGINE_BUILD_EXAMPLES`, both defaulting to
  `PROJECT_IS_TOP_LEVEL`, so consumers do not build the examples or the test suite.
- macOS support: `macos-debug` / `macos-release` presets and a macOS CI leg.
- A configure-time warning when a consuming project has no `CMAKE_BUILD_TYPE`,
  since that silently compiles SDL3 and its vendored dependencies at `-O0`.
- The `format` and `docs` targets are now defined only when Deadlock is the
  top-level project, so they cannot collide with a consuming project's targets.
- MIT `LICENSE`. The repository previously had no license file, which left it
  all-rights-reserved by default.

### Known issues

- The renderer's text cache is not evicted automatically. Entries live until
  `deleteCachedText` or `clearTextCache` is called explicitly, so a game that
  renders many distinct strings without calling either will grow its texture
  memory for the lifetime of the `Renderer`. Call `clearTextCache()` on scene
  transitions. Automatic eviction is deferred past 0.1.0.
- `glm` and `fmt` are both `PUBLIC` on the `engine` target, but only `glm` is a
  supported contract. See the dependency contract section in the README.
