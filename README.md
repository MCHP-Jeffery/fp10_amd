Welcome to the Embedded Controller firmware project.

The project is provided under the Apache 2.0 license (as found in the LICENSE file in the project’s GitHub repo).

Intel EC FW framework reference code is intended for prototyping and evaluation.

Visit documentation for getting started guide https://intel.github.io/ecfw-zephyr/index.html

---

## Build from a fresh clone (Birmanplus / AMD)

This repo is the **west manifest + application** repo. The Zephyr tree and HAL
modules are **not** stored here — they are pinned to exact revisions in
`west.yml` and fetched by `west update`, so the repo stays lightweight and every
clone builds the same sources.

Prerequisites: a Zephyr build host with **Zephyr SDK 0.13.2** and the Zephyr
Python dependencies installed.

```bash
# 1) Get this manifest/application repo
git clone <this-repo-url> ecfw-zephyr

# 2) Initialise the west workspace and fetch Zephyr + modules at pinned revisions
west init -l ecfw-zephyr
west update                 # creates ecfwwork/zephyr_fork and ecfwwork/modules/*

# 3) Build (interactive menu — choose "MEC1723 STX BirmanPlus")
cd ecfw-zephyr
./zephyrbuild.sh
#   equivalent to: west build -c -p auto -b mec1723_stxbirmanplus
#   output firmware: rom/mec1723/<board>.bin
```

> Note: never copy the `build/` folder between machines/paths — CMake caches
> absolute paths there. Always do a fresh `west build` (or pick "Delete Build"
> in the menu) after relocating the workspace.

