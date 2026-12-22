# Full build & run guide

Everything needed to turn this folder into a working `nigctl.sys` + `blehh.exe`,
with the smallest possible download on your own PC.

## 0. What is in the box

```
FnDrvier\                     kernel driver (maps with kdmapper)
  nigctl.sln                  driver solution
  nigctl\                     driver source (WDM, DTB + read/write + batch IOCTLs)
  nigctl usermode\            small test client for the driver
  loader.cpp                  SCM loader (only for test signing; kdmapper ignores it)
  map.bat                     kdmapper helper
new source\                   Fortnite external
  mydriver.h                  usermode bridge to the driver (new)
  Fortnite Private\           the cheat itself (blehh)
  blehh.slnx                  solution (VS 17.14+; older VS: open the .vcxproj)
build.ps1                     builds both projects
.github\workflows\build.yml   CI build (GitHub Actions)
```

Requirements in one line: **x64 Windows 10/11**, Visual Studio 2022+ with the C++
workload, the matching Windows SDK + WDK, and `kdmapper.exe`.

## 1. Pick a route

| Route | Download on your PC | Effort | Produces |
|---|---|---|---|
| **A. Machine with VS + WDK** | none if already installed | 5 minutes | driver + cheat |
| **B. GitHub Actions** | none | ~20 minutes setup | driver + cheat |
| **C. zig / minimal kit** | ~80 MB for the cheat | an afternoon | cheat; driver is fiddly |

If any nearby PC already has Visual Studio, take A. If not, B is cheaper than
installing a multi-GB toolchain.

---

## 2. Route A: local Visual Studio + WDK

### Install

1. **Visual Studio 2022** (Community is fine) with the **Desktop development with C++** workload.
2. **Windows SDK 10.0.26100** (VS installer -> Individual components).
3. **WDK for 10.0.26100** from the Microsoft WDK download page (`wdksetup.exe`).
   The projects target `WindowsTargetPlatformVersion 10.0.26100.0`; a different
   kit is the #1 build error. If you install a newer kit, retarget the projects
   (Properties -> General -> Windows SDK Version).

### Build

Open a normal PowerShell in this folder:

```powershell
.\build.ps1
```

If script execution is blocked:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

Or by hand, from a Developer PowerShell for VS:

```powershell
msbuild "FnDrvier\nigctl.sln" /p:Configuration=Release /p:Platform=x64
msbuild "new source\Fortnite Private\Fortnite Private.vcxproj" /p:Configuration=Release /p:Platform=x64
```

Outputs:

- `FnDrvier\nigctl\x64\Release\nigctl.sys`
- `new source\Fortnite Private\x64\Release\blehh.exe`

`Release` matters: it is the configuration with `/GS-`, CFG off and Spectre off
that kdmapper needs. Do not map a Debug build.

---

## 3. Route B: GitHub Actions (nothing installed locally)

The `windows-2025` runner already has VS 2026 + the WDK VS extension.
The workflow is already in `.github/workflows/build.yml`.

1. Create an empty repo (private is fine) on GitHub.
2. From this folder:

```powershell
git init
git add .
git commit -m "fortnite external + driver"
git branch -M main
git remote add origin https://github.com/<you>/<repo>.git
git push -u origin main
```

3. Open the repo -> **Actions** -> the `build` run -> download the
   **fortnite-build** artifact. It contains `nigctl.sys` and `blehh.exe`.

If the driver step reports a missing SDK/WDK version, open the log, note the kit
version on the runner, and retarget the two projects to it (or pin the WDK with
NuGet, see Route C). The cheat step is independent and will still produce the exe.

No repo? You can also drag the folder into a new repo through the GitHub website,
but `.github` must be included for the workflow to exist.

---

## 4. Route C: smallest local kit (advanced)

### Cheat only: zig (~80 MB)

zig ships clang + Windows headers/libraries, no Visual Studio needed.

1. Download `zig-windows-x86_64-<ver>.zip` from ziglang.org/download, extract to `C:\zig`.
2. From this folder:

```powershell
C:\zig\zig.exe c++ -target x86_64-windows-gnu -std=c++20 -O2 `
  "new source\Fortnite Private\entrypoint.cxx" `
  "new source\Fortnite Private\imgui\imgui.cpp" `
  "new source\Fortnite Private\imgui\imgui_draw.cpp" `
  "new source\Fortnite Private\imgui\imgui_tables.cpp" `
  "new source\Fortnite Private\imgui\imgui_widgets.cpp" `
  "new source\Fortnite Private\imgui\imgui_impl_dx11.cpp" `
  "new source\Fortnite Private\imgui\imgui_impl_win32.cpp" `
  "new source\Fortnite Private\overlay\menu_new\app.cpp" `
  "new source\Fortnite Private\overlay\menu_new\widgets.cpp" `
  "new source\Fortnite Private\overlay\menu_new\pages.cpp" `
  "new source\Fortnite Private\overlay\menu_new\marble_shader.cpp" `
  -I "new source\Fortnite Private\imgui" `
  -ld3d11 -ld3dcompiler -ldwmapi -luxtheme -lole32 -luser32 -lgdi32 `
  -o blehh.exe
```

Notes: the MSVC-only bits (`__declspec(safebuffers)`, `#pragma comment(lib)`)
are ignored or remapped by clang; if a symbol is missing, add the matching
`-l` library from the error. This route is not pre-verified here.

### Driver: WDK NuGet + clang-cl

The kernel needs the WDK headers and `ntoskrnl.lib`. Microsoft now ships the WDK
as NuGet (`Microsoft.Windows.WDK.x64`, plus `Microsoft.Windows.SDK.CPP[.x64]`):

1. Download the `.nupkg` files from nuget.org and unzip them into `packages\`.
2. Compile `FnDrvier\nigctl\main.cpp` with clang-cl:
   `/kernel /GS- /I <wdk>\c\Include\<ver>\km /I <wdk>\c\Include\<ver>\shared`
   plus the SDK include roots, link with `lld-link /subsystem:native`
   against `ntoskrnl.lib hal.lib BufferOverflowK.lib` from the WDK.
3. Map the resulting `.sys`.

This works in principle but is the one part I would not promise blind: kernel
linking without the WDK MSBuild integration is a project of its own. Route A or B
is recommended for the driver.

---

## 5. Map the driver with kdmapper

Get kdmapper (e.g. https://github.com/TheCruZ/kdmapper), build it with VS or use
its release, and put `kdmapper.exe` next to `map.bat`.

Admin prompt:

```powershell
.\FnDrvier\map.bat
# or
kdmapper.exe "FnDrvier\nigctl\x64\Release\nigctl.sys"
```

- kdmapper maps the image manually: **no test signing, no secure boot change,
  no service install**.
- If kdmapper errors about a vulnerable/unsigned driver, the usual culprits are
  **Memory integrity (HVCI)** or Microsoft's vulnerable driver blocklist --
  not secure boot. Disable Core isolation -> Memory integrity, reboot, retry.
- One map per boot: the device name already exists after a successful map, so a
  second map fails with a name collision. Reboot, or rebuild with a new GUID.
- Delete `nigctl.sys` after mapping.

## 6. Run

1. Map the driver (above).
2. Start Fortnite, log in, enable the **Discord in-game overlay** (the cheat draws
   into Discord's overlay window).
3. Run `blehh.exe` (it asks for admin).
4. The console prints the chain check:

```
[*] GEngine=0x... Viewport=0x... World=0x... GameState=0x... Players=0x... (n)
```

5. **Insert** toggles the menu.

Zeros or garbage in that line mean a stale offset after a Fortnite update -- see
the next section before blaming the driver.

## 7. Offsets after a patch

`sdk\offsets.h` is for **44.10-CL-61568780**. Every Fortnite update moves things.

- Verified 44.10: `Gengine`, `GameViewport`, `World`, `GameInstance`, `GameState`,
  `Levels`, `Actors`, `PlayerArray`, `Mesh`, `LocalPlayers`, `PlayerController`,
  `AcknowledgedPawn`, `PawnPrivate`, `PlayerState`, `TeamIndex`, `Dying`, `IsBot`,
  `BoneArray`, `BoneCache`, `ComponentToWorld`, `RelativeLocation`,
  `LastRenderTime`, `CurrentWeapon`, `WeaponData`, `ProjectileSpeed`,
  `ProjectileGravity`, `RootComponent`.
- Marked `[44.00]` and most likely to move first: `ControlRotation`,
  `PlayerCameraManager`, `CharacterMovement` block, `MeshRenderCtx` block,
  `PlayerInput` block, `WeaponStatHandle`, `CurrentVehicle`.

Update procedure: get a current public dump for the new build, replace the
values, then launch and read the chain line. The code already probes the camera
and `ComponentToWorld` at runtime, and refuses to write the mouse when
`ControlRotation` / `InputYawScale` look stale, so a half-updated file degrades
instead of flinging your aim.

## 8. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `failed to open driver device (error 2)` | driver not mapped | run kdmapper, check its output |
| `failed to open driver device (error 5)` | not admin | run the cheat as admin |
| kdmapper: vulnerable driver blocked | HVCI / blocklist | disable Memory integrity, reboot |
| kdmapper succeeds, device still missing | map failed silently; device name mismatch | check the GUID in driver and `mydriver.h` match |
| `Failed to get fortnite's base address` | game not running, or read IOCTL failing | start Fortnite first; verify the driver |
| chain line has zeros | stale offsets | update `sdk\offsets.h` |
| ESP empty in match, works in lobby | `GameState` / `PlayerArray` / `Levels` / `Actors` stale | update those four first |
| Aimbot shakes or does nothing | `ControlRotation` / `InputYawScale` / `InvertedAxis` stale | update from dump; guards will skip otherwise |
| Menu invisible | Discord overlay off, or Discord not running | enable the overlay, restart the cheat |
| Crashes right after mapping | wrong build (Debug/KMDF) | use the Release WDM build |
| EAC kick / ban | detection | see below; use an alt account |

## 9. Detection notes (honest)

Hardened here: manually mapped driver with no service or registry entry, driver
object fields wiped, GUID device name instead of a signatured one, reads through
`MmCopyVirtualMemory` from the driver instead of a game-process handle, lazy
imports and a randomized console title in the external.

What still exists: the mapped image lives in kernel pool, the device object is
enumerable, and the cheat process holds a handle to it. A kernel-level anti-cheat
can find those. No one can honestly promise permanent undetectability -- treat
every session as burnable, use an alt account, and don't run it from a scanned
folder with the .sys still on disk.

## 10. Legal/practical

One more time, plainly: this is for your own machine and your own account. EAC
bans accounts and HWIDs. An alt account and a spare machine is the sane setup.
