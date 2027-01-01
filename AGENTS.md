# Gentle release policy

Every agent sending a test build, attaching an update or publishing a release through any API must follow this policy.

1. Start from the intended source revision and the current controls-first GUIDE.txt on the default branch. Preserve newer approved edits. Update bindings, install paths, version labels, README.md and CHANGELOG.md for the build.
2. Run bash tests.sh and bash build.sh as described in BUILD.md. Record what passed and which in-game checks remain. Do not claim untested runner support.
3. From the release source root run `python3 release.py VERSION` with the bare version number. Run `python3 release.py VERSION --check` on the final archive immediately before delivery. Stop on any failure. Do not substitute an earlier ZIP or loose binary.
4. Send Gentle-VERSION.zip with exactly these root documents and plugin paths. No enclosing directory, source code, import libraries, personal settings or logs.

   - BUILD.md
   - CHANGELOG.md
   - GUIDE.txt
   - README.md
   - SECURITY.md
   - VISE-LICENSE.txt
   - plugins/Gentle.asi
   - plugins/Gentle.ini

5. Keep source separate as Gentle-VERSION-Source.zip with the matching documents, default INI, source, tests, build scripts, AGENTS.md and release.py. Verify archive integrity. Keep installation instructions clear for fresh installs and upgrades.
6. Use the verified files for delivery. Publishing a release requires user authorisation. After upload, compare the downloaded asset with the checked ZIP by SHA-256 where available.
