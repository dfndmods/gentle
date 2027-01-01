# Build Gentle on Linux

Install Python 3 with pip and venv, GCC and Bash. From the repository root run

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install ziglang==0.17.1
bash tests.sh
bash build.sh
```

The build produces the Windows x64 plugin at `plugins/Gentle.asi`. Install it alongside `plugins/Gentle.ini`. The generated import library is unnecessary.

The camera stress test runs 10,000 panel cycles per image size. The thirteen simulated host suites run against two target image sizes. They cover controls, indicators, power, poses, settings, pressure, gym events and mouse handling. In-game behaviour still needs testing on the target runner.

The VISE headers are included under the [VISE SDK licence](VISE-LICENSE.txt). No game or runner binaries are included.

The HUD comparison uses synthetic glyph metrics and the real gauge layout functions. It checks positions, dimensions, UV coordinates and RGBA values across five viewports, six sizes, two HUD styles and nine gauge types. It cannot verify the font upload or final GPU output.

The bridge suite also simulates an archive available only at startup, followed by delayed activation and overlay readiness.
The fallback suite checks missing-font layouts, delayed game font availability, rejected glyph draws and recovery.
