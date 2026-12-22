---
name: check-hooks
description: Checks hooks and memory patches for conflicts with Ares, Phobos and the CnCNet Spawner. Use it before choosing a hook address, after adding, moving or removing a DEFINE_HOOK, DEFINE_PATCH, DEFINE_JUMP or Patch::Apply call, and when reviewing a pull request that does.
---

# Check hooks

Four DLLs change the same `gamemd.exe`. Two changes to the same bytes usually crash the game or silently switch off a feature of the other DLL, and the build does not notice.

## 1. Before you choose an address

Look for what the other DLLs already do in the function you want to change. The lists in `known/` are sorted by address, and the first line of each names the version it was made from:

| List | Contents |
| --- | --- |
| `ares-3.0p1.txt` | Hooks of Ares 3.0p1 |
| `phobos-0.4.0.2.txt` | Hooks and patches of the Phobos in the CnCNet YR client package, with the source file |
| `phobos-develop.txt` | The same for the newest Phobos, which the package will get one day |
| `spawner.txt` | Hooks and patches of the public CnCNet Spawner source, with the source file. Players get a build with many more, see step 5 |

Search them for the function's name and for its address range. The DLLs name the same function differently (`TechnoClass_AI`, `TechnoClass_Update`), so the address range counts. `check_hooks.py --near 512` lists everything within 512 bytes of your hooks. If another DLL already has the behavior you want, tell the maintainer instead of adding a second version of it. If only `phobos-develop.txt` has it, players do not have it yet: import it as the [import-from-phobos skill](../import-from-phobos/SKILL.md) describes, and do not write your own version.

## 2. Run the script

```
python .agents/skills/check-hooks/check_hooks.py
python .agents/skills/check-hooks/check_hooks.py --client-package
```

It reads every hook and patch in `src/`. Run it both ways: the first compares with the lists, the second with the DLLs that players get, see step 5. The exit code is 0 without conflicts, 1 with conflicts and 2 when something could not be read.

| Result | Meaning | What to do |
| --- | --- | --- |
| `CONFLICT ... overlaps` | Two changes write to the same bytes | Move the hook to other instructions. Replace a patch with a hook if the other DLL hooks that address |
| `CONFLICT ... may jump to` | The hook can jump into the middle of bytes that another DLL replaced | Return to the start of that hook or past its end. If the address is not a return address, say so in the pull request |
| `OVERLAP` | A conflict that is meant to be there. A comment in the file names the address of our hook or patch and the other DLL: `// Overlap: 0x517FF5 with Phobos, because ...` | Read the reason. A new one needs the agreement of the maintainer |
| `COPY` | The code moved here from the spawner, which still has it as well, at the same address and with the same size. The file has a `TODO(spawner-copy)` comment | Nothing for a hook with the same name. Patches have no name in a DLL, and the hooks of an import have other names in the spawner, so compare a new line of these with the spawner's file. [SPAWNER-TODO.md](../../../SPAWNER-TODO.md) says when the spawner can drop it |
| `SHARED` | Several DLLs hook the same address | See step 3 |
| `NEARBY` | Another DLL changes code within 32 bytes | See step 4 |
| `NOT CHECKED` | The address or size is not a plain number | Write it as a number, or check it by hand |

## 3. Shared addresses

SyringeEx calls the hooks at an address one after the other. The first that does not return `0` ends the chain, and the rest are skipped. The order depends on how the DLLs are loaded, so both orders must work.

- Our hook must return `0` whenever the other hooks still have work to do.
- Read the other hook. If it can return an address, ours is skipped in that case whenever it runs later. Pick another address if that matters.
- If the other hook changes a register or stack value that ours reads, or the reverse, pick another address.
- If ours has to replace the other hook, only one order works. Say so in the file and in the pull request, and get the agreement of the maintainer.
- `<- different size` means the DLLs disagree about how many bytes are covered. SyringeEx uses the largest size. Check in the disassembly that both sizes end on an instruction boundary.

## 4. What the script cannot see

Check these by hand, and list the ones you could not check:

- **Jumps over our hook.** Another hook earlier in the function may return to an address past ours. Read the other hooks in the function, not only the nearby ones. For Phobos and the Spawner, open the listed source file. Ares has no source here, but `Ares.dll` exports its hook functions, so a disassembler such as `objdump` shows what they return.
- **Instruction boundaries.** The address, the address plus size, and every return address must be the start of an instruction. This needs a disassembly.
- **Registers and stack.** Values read with `GET` and `GET_STACK` must be what the code expects, also after another DLL's hook ran.
- **Replaced functions.** A patch at the start of a function or in a vtable can replace the whole function. Hooks further down then never run.
- **Computed addresses.** Phobos also patches `Ares.dll` itself. Those addresses are not in the lists.

## 5. The DLLs that players get

`--client-package` downloads `Ares.dll`, `Phobos.dll` and `CnCNet-Spawner.dll` from the `develop` branch of the [CnCNet YR client package](https://github.com/CnCNet/cncnet-yr-client-package), which becomes its next release. This matters most for the Spawner: the package ships its own build, with more than twice the hooks of the public release.

A DLL does not show the patches that it applies from code (`Patch::Apply_...`), nor source files. The lists do, so neither check replaces the other.

To check any other set of DLLs, such as a mod with its own extensions:

```
python .agents/skills/check-hooks/check_hooks.py --against "C:\Games\Yuri's Revenge"
```

The shipped Spawner also has hooks with scrambled names. CnCNet hides those on purpose, so do not add them to the lists and do not explain them in the pull request. Only make sure that your hook does not cover their address.

## 6. Update the lists

Rebuild a list when that DLL gets a new release, in a commit of its own. Clone the official repositories next to this one:

```
python .agents/skills/check-hooks/check_hooks.py --update phobos-develop ../Phobos
python .agents/skills/check-hooks/check_hooks.py --update spawner ../yrpp-spawner
python .agents/skills/check-hooks/check_hooks.py --update ares-3.0p1 ../Ares.dll
```

When the client package gets a new Phobos, check out the tag of that version, build a list with its version in the name and delete the old `phobos-<version>.txt`.

Several paths are merged into one list. Source code gives more than a DLL: it includes patches that are applied from code, and hooks inside `#if` blocks that were not built. Then run the check again, because old hooks may now conflict.

## 7. Report

In the pull request, give the last line of the output of both commands. For each new or moved hook, add its address, what else is at or near it and why both still work. Name what you could not verify.
