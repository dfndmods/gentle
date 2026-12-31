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

The eight simulated host suites run against two target image sizes. They cover controls, indicators, power, poses, settings, pressure, gym events and mouse handling. In-game behaviour still needs testing on the target runner.

The VISE headers are included under the [VISE SDK licence](VISE-LICENSE.txt). No game or runner binaries are included.
