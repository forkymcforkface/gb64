A gameboy emulator meant to run on N64 hardware.

If you just want to use the emulator go here
[https://lambertjamesd.github.io/gb64/romwrapper/romwrapper.html](https://lambertjamesd.github.io/gb64/romwrapper/romwrapper.html)

## Build with Docker

Docker is the supported build environment. Supply your own Game Boy or Game
Boy Color ROM as `data/game.gb`, then run:

```sh
docker build -t gb64-build .
docker run --rm -v "$PWD:/workspace" gb64-build make -j2 FINAL=YES
```

PowerShell uses the same commands with `${PWD}` in the volume argument. The
N64 ROM is written to `bin/gb.z64`.

## Build without Docker

Install CrashOverride95's Modern SDK, RGBDS 0.5.2, and `rsp2dwarf`. Set
`ROOT=/etc/n64`, add `/opt/crashsdk/bin` and `/etc/n64/usr/sbin` to `PATH`,
and set `N64_LIBGCCDIR` and `RSP2DWARF` to their installed paths. Then run:

```sh
make -j2 FINAL=YES
```