# AI contributor guide — PlusLib Depot

This guide is for people and coding agents working on independent PlusLib Marketplace features. Project credit: Bird’s Aren’t Real (RECF Team 3796B). The Marketplace and its depot are independent community projects; they are not endorsed by VEX, RECF, PROS, or LemLib.

## Read before making changes

- Read `README.md` and `FEATURE_RELEASES.md` for the current SDK, package schema, validation commands, and exact publication steps. Use the Marketplace SDK version that supports the depot schema.
- The depot publishes project feature **source**, metadata, compatibility information, and hashes. The [Marketplace client](https://github.com/Official-3796B/PlusLib-Marketplace) verifies the depot's protected `main` index and installs only features the user chooses. The client's own updates are independent of depot releases.
- Never enable a feature automatically; keep stock LemLib 0.5.6 behavior unchanged when nothing is selected. Current supported V5 kernels are 4.2.1 and 4.2.2. Keep game-specific helpers separate from general-purpose motion/localization algorithms. Do not require PROS CLI for Marketplace installation or removal.
- New helper source belongs in its own declared package namespace. New additive native C++ source and public headers belong in their own validated paths. Existing shared-core modifications (custom motions, gain scheduling, wall localization) use explicit compatibility rules; do not overwrite another feature or LemLib files outside an approved, tested shared-core composition. Never reopen `namespace pluslib` (it is an alias of `lemlib`); use a unique `lemlib::addons` namespace for native additions.

## Contribution workflow

1. Fork/branch and use the SDK to initialize one independent feature or update one existing feature. Keep header/API names, units, prototypes, examples and limitations clear in the feature's documentation. Do not rename or remove unrelated functions.
2. Scope changes to that feature; include explicit version, exact supported kernels, and tested compatibility with any existing feature that shares source. Do not silently install a dependency or update another feature. If an incompatible combination is selected, refuse it with an actionable explanation.
3. Build and exercise isolated stock-LemLib projects on both supported kernels. Test install, remove, exact stock restoration, upgrade, cache, rollback after interruption, modified-file refusal, and compatibility with selected other features. Ensure generated umbrella headers include only installed features. Test actual behavior and state honestly; never claim physical hardware validation if only compilation/simulation was run.
4. Preserve user code, project settings, existing features, all upstream and third-party licensing, and author credits. Use a project copy. Never upload firmware, start a robot, execute arbitrary contributor-provided build scripts, weaken TLS or OS protections, include secrets, or disable validation to make CI pass.
5. Open a pull request into protected `main` with the source, version, docs and relevant test evidence. Only Official-3796B may directly publish its own authorized changes; other contributors need code-owner approval for each reviewed revision. Agents must not approve their own work by switching identities, bypass branch rules, modify published artifact bytes or hashes, or publish on behalf of the owner without explicit authorization. A new version uses a new immutable artifact and digest; retain earlier pins for installed projects.

Follow any applicable competition's student-centered and software rules. AI-created code and third-party packages may not be eligible for competition use; testing and publishing this repository are not a ruling that any code is allowed in a competition.
