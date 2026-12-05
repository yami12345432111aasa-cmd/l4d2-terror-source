# Left 4 Dead 2 Source

![splash](https://cdn.hackclub.com/01a246b2-f860-74f3-836f-7c239849a89a/l4d2.png)

An archival mirror of the leaked Left 4 Dead 2 / Source engine development tree. This archive contains 12,923 files, approximately 2.33 GB uncompressed.

## What's in here

- Left 4 Dead 2 client, server, and shared gameplay code under `game/`, in the `terror` directories ("Terror" was the internal codename for Left 4 Dead). This covers the survivors, survivor bots, common infected, the Witch, the HUD, and game modes like Realism.
- Source engine components, including rendering, networking, audio, particles, and scripting.
- Hammer editor source, Valve Project Creator (VPC) scripts, development tools, and precompiled libraries.
- Code directories for some other projects, including `ep3`, `cstrike2`, `infested`, `portal2`, `tf2`, and `dod`.

The presence of another project's directory does not establish that its complete source is included. This snapshot has not been built or verified as complete by this repository's maintainer.

## Known gaps

The Windows client project ([`game/client/client_left4dead2.vpc`](game/client/client_left4dead2.vpc)) links against `ceglib.lib`, Steam's CEG (Custom Executable Generation) DRM library, from `devtools/bin/ceg/A4ABE88C-9326-44d8-9CB7-B010AA12644F/`. That library is not in this archive, so the Windows client target will fail to link as shipped with `LNK1181: cannot open input file 'ceglib.lib'`.

The CEG calls in the game code are all wrapped in `#if defined(USE_CEG)`, with [empty fallbacks in `game/client/cdll_client_int.h`](game/client/cdll_client_int.h#L57-L62), so a build without CEG should be possible by editing the client VPC:

- Drop `USE_CEG` from [`$PreprocessorDefinitions`](game/client/client_left4dead2.vpc#L52).
- Drop `ceglib.lib` from [`$AdditionalDependencies`](game/client/client_left4dead2.vpc#L57).
- Remove the three `$PreLinkEvent` blocks that run [`mingle.exe`](devtools/bin/mingle.exe) ([Debug](game/client/client_left4dead2.vpc#L15-L20), [Release](game/client/client_left4dead2.vpc#L30-L35), and [all configurations](game/client/client_left4dead2.vpc#L71-L76)).
- Remove the [`$FunctionOrder`](game/client/client_left4dead2.vpc#L58) line, which reads the `functionorder.txt` that mingle generates.

## Where this came from

Details of the leak were [posted to Twitter by @gabefollower](https://x.com/gabefollower/status/2129216931857084711) which made me look into this matter. I found the actual files after looking in the VCC Discord and snagged a copy for myself. I verified that the contents of this repo match the screenshots posted by @gabefollower.

## Grab a copy yourself

One of the libraries is stored with [Git LFS](https://git-lfs.com/) due to its large size. With Git LFS installed:

```sh
git lfs install
git clone https://github.com/3kh0/left-4-dead-2.git
```

You can also use the [GitHub download ZIP](https://github.com/3kh0/left-4-dead-2/archive/refs/heads/main.zip) function to grab a copy.

## Legal

Original code and assets belong to Valve, Turtle Rock Studios, and their respective authors. This is an unofficial archive for educational purposes only. Any existing copyright and license notices are included.
