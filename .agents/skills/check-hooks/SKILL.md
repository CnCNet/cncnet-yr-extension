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
| `phobos.txt` | Hooks and patches of Phobos, with the source file. Entries without a file are only in the release |
| `spawner.txt` | Hooks and patches of the CnCNet Spawner, with the source file. The Hardened builds have more, see step 5 |

Search them for the function's name and for its address range. If another DLL already has the behavior you want, tell the maintainer instead of adding a second version of it.

## 2. Run the script

```
python .agents/skills/check-hooks/check_hooks.py
```

It reads every hook and patch in `src/`. The exit code is 0 without conflicts, 1 with conflicts and 2 when something could not be read.

| Result | Meaning | What to do |
| --- | --- | --- |
| `CONFLICT ... overlaps` | Two changes write to the same bytes | Move the hook to other instructions. Replace a patch with a hook if the other DLL hooks that address |
| `CONFLICT ... may jump to` | The hook can jump into the middle of bytes that another DLL replaced | Return to the start of that hook or past its end. If the address is not a return address, say so in the pull request |
| `SHARED` | Several DLLs hook the same address | See step 3 |
| `NEARBY` | Another DLL changes code within 32 bytes | See step 4 |
| `NOT CHECKED` | The address or size is not a plain number | Write it as a number, or check it by hand |

## 3. Shared addresses

SyringeEx calls the hooks at an address one after the other. The first that does not return `0` ends the chain, and the rest are skipped. The order depends on how the DLLs are loaded, so both orders must work.

- Our hook must return `0` whenever the other hooks still have work to do.
- Read the other hook. If it can return an address, ours is skipped in that case whenever it runs later. Pick another address if that matters.
- If the other hook changes a register or stack value that ours reads, or the reverse, pick another address.
- `<- different size` means the DLLs disagree about how many bytes are covered. SyringeEx uses the largest size. Check in the disassembly that both sizes end on an instruction boundary.

## 4. What the script cannot see

Check these by hand, and list the ones you could not check:

- **Jumps over our hook.** Another hook earlier in the function may return to an address past ours. Read the other hooks in the function, not only the nearby ones. For Phobos and the Spawner, open the listed source file. For Ares only the name and address are known.
- **Instruction boundaries.** The address, the address plus size, and every return address must be the start of an instruction. This needs a disassembly.
- **Registers and stack.** Values read with `GET` and `GET_STACK` must be what the code expects, also after another DLL's hook ran.
- **Replaced functions.** A patch at the start of a function or in a vtable can replace the whole function. Hooks further down then never run.
- **Computed addresses.** Phobos also patches `Ares.dll` itself. Those addresses are not in the lists.

## 5. Check a real game folder

The lists describe one version of each DLL, and they leave something out: the Hardened builds of the CnCNet Spawner contain hooks that are not in its public source. Before a change is released, check it against the DLLs that are really installed, with a Hardened Spawner among them:

```
python .agents/skills/check-hooks/check_hooks.py --against "C:\Games\Yuri's Revenge"
```

This also covers other extension DLLs in the folder. It does not see patches that a DLL applies from code (`Patch::Apply_...`), so run the normal check as well.

Do not add the hooks of the Hardened builds to the lists. CnCNet hides them on purpose.

## 6. Update the lists

Rebuild a list when that DLL gets a new release, in a commit of its own. Clone the official repositories next to this one, and name a downloaded DLL after its version:

```
python .agents/skills/check-hooks/check_hooks.py --update phobos ../Phobos ../Phobos-v0.5-alpha3.dll
python .agents/skills/check-hooks/check_hooks.py --update spawner ../yrpp-spawner
python .agents/skills/check-hooks/check_hooks.py --update ares-3.0p1 ../Ares.dll
```

Several paths are merged into one list. Source code gives more than a DLL: it includes patches that are applied from code, and hooks inside `#if` blocks that were not built. Then run the check again, because old hooks may now conflict.

## 7. Report

In the pull request, give the last line of the script's output. For each new or moved hook, add its address, what else is at or near it and why both still work. Name what you could not verify.
