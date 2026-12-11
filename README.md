# HoloDoom

HoloDoom is a doom fork designed to be run over NVMe using [Holo](https://github.com/an-owl/Holo)'s "compute" branch.

## How it works

Holo passes arguments as defined [here](https://github.com/an-owl/Holo/blob/86ba3419f2c9f2359d4355e41952376c767678fc/holo-core/src/command/io/compute.rs#L11-L16). The arguments define memory ranges into the subsystem local memory to be used for the inputs, and the framebuffer/colour palette. The inputs are placed  at offset `0` into the SLM mapping. The offsets are given as a bitmap, the offset of each bit indicates it's keycode. The colour palette is placed at offset `256` into the SLM mapping, and are given as 24bit RGB values. At offset `1024` into the SLM is the framebuffer which remain as just indices into the colour palette.

## How to run it

### The target

Firstly you must set up [Holo](https://github.com/an-owl/Holo/tree/compute) using the compute branch. Which implements the SLM command set and most of the Compute command set (Note that it is missing mandatory logging for the compute command set). A simple configuration is required

```
[fabrics.tcp]
ip = "127.0.0.1"
port = [4420]

[driver]
file = {
    path = "img"
}
sys-mem = {
    size = "64MiB"
}
compute = {
    programs = [
        {
            exec = "doom"
            # args = [""]
        }
    ]
}
```
Note: A NVM-IO namespace is required (explained below)

### The host

The host side connects to the NVMe subsystem and executes commands.
The Linux kernel doesn't support the SLM & Compute command sets,
so the kernel must be patched.
I have a patch [here](https://github.com/an-owl/nvmetool/blob/master/linux-ns-patch).
This patch simply disables checking that the namespace that we are sending commands to is the one that Linux knows about,
this means an NVM-IO namespace is required.

The host must connect to the NVMe subsystem before is can send commands to it,
this can be done via `nvmecli`. This may require loading the `nvme-fabrics` kernel module.
The [nvmetool/doomtool](https://github.com/an-owl/nvmetool/blob/master/linux-ns-patch) branch contains a program in the `nvmetool-gui` package called `doomtool` which can execute doom.
But first it must be told what controller to use,
what namespace to execute from, what program to execute and what memory it can use.

The program ID (PMID) should be in the order it is given in the configuration. `nvmetool-gui` in the `nvmetool` repository can determine which namespaces use which command sets. The configuration given above will result in the namespace `1` being the compute namespace and namespace `3` being the subsystem memory namespace. The memory range is given as the expression `namespace_id->offset..+len`. Because I'm lazy `doomtool` will only use one memory region, which must contain at least `0xfe00` bytes or doom will segfault.

## Notes

* Holo has a problem with leaking processes, unless DOOM actually exits then it will stay open.
* `doomtool` can disable executing a new DOOM session, which can be used to exit the session (or snoop on another session).
* Because `doomtool` submits an `ioctl` that completes when DOOM exits `doomtool` may refuse to close.

``