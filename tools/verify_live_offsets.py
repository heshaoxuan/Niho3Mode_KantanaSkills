"""Read-only live checks for the x64 KatanaCustomSkills plugin.

Run with 64-bit Python after loading a Samurai Katana moveset, before enabling
the mod. Active hooks change the very bytes this verifier expects to find.
"""

import argparse
import csv
import ctypes as ct
from ctypes import wintypes as wt
import math
import re
import struct
import subprocess
import sys


EXE = "Nioh3.exe"
PROCESS_VM_READ = 0x0010
PROCESS_QUERY_INFORMATION = 0x0400
LIST_MODULES_ALL = 0x03
C4_STRIDE = 0xC4
F0_STRIDE = 0xF0
TRANSITION_SIZE = 0x80

# Exact signatures from plugin/katana_mod/katana_mod.cpp. Each ?? is one byte.
AOBS = {
    "ParamMgr": (
        "48 8B 05 ?? ?? ?? ?? 8B F3 48 8B 88 "
        "30 01 00 00 4C 8B 39 41 39 5F 04 76"
    ),
    "UnlockMgrRef": (
        "0F B7 55 18 48 8B 0D ?? ?? ?? ?? E8 "
        "?? ?? ?? ?? 84 C0 74 20 66 39 5D 2C"
    ),
    "HasSkillLearned": (
        "4C 8B 09 45 33 DB 41 8B CB 66 89 54 24 10 49 B8 25 23 "
        "22 84 E4 9C F2 CB 0F B6 44 0C 10 49 BA B3 01 00 00 00 "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "C0 74 05 49 3B C2 75 0A 41 8B CB 66 85 C9 "
        "0F 95 C0 C3 0F B7 48 1C EB F3 49 3B C0 74"
    ),
    "GetSkillLevel": (
        "4C 8B 09 45 33 DB 41 8B CB 66 89 54 24 10 49 B8 25 23 "
        "22 84 E4 9C F2 CB 0F B6 44 0C 10 49 BA B3 01 00 00 00 "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
        "C0 74 05 49 3B C2 75 05 41 0F B7 C3 C3 0F "
        "B7 40 1C C3 49 3B C0 74 F1 48"
    ),
    "ActorMgr": (
        "48 23 C1 C3 48 8B 15 ?? ?? ?? ?? 33 C0 48 85 D2 74 14 83 "
        "F9 03 77 0F 48 63 C1 48 8D 0C 40 48 8B 84 CA 60 13 00 00"
    ),
    "MasterSpawnEffect": (
        "48 8B C4 55 53 56 57 41 54 41 55 41 56 41 57 "
        "48 8D A8 88 FC FF FF 48 81 EC 38 04 00 00 "
        "0F 29 70 A8 0F 29 78 98 44 0F 29 40 88 "
        "44 0F 29 88 78 FF FF FF 44 0F 29 90 68 FF FF FF "
        "44 0F 29 98 58 FF FF FF 48 8B 05 ?? ?? ?? ?? "
        "48 33 C4 48 89 85 C0 02 00 00 48 8B 85 A0 03 00 00 "
        "33 FF 39 3D ?? ?? ?? ?? 41 8B D8"
    ),
    "OnActionChange": (
        "48 89 5C 24 10 4C 89 4C 24 20 55 56 57 41 54 41 55 41 56 41 57 "
        "48 83 EC 20 48 8B 69 28 45 33 C9 4D 8B F8 4C 8B EA 48 8B D9 "
        "48 85 ED 0F 84 ?? ?? ?? ??"
    ),
    "QueueHit": (
        "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 20 "
        "49 8B F9 49 8B F0 48 8B EA 48 8B D9 E8 ?? ?? ?? ?? "
        "84 C0 74 33 44 8B 8B 10 59 00 00 41 83 F9 32 73 22 49 69"
    ),
    "ActorTeleportPos": (
        "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 30 "
        "41 8A E8 48 8B FA 48 8B D9 E8 ?? ?? ?? ?? "
        "48 8B B3 B0 03 00 00 48 85 F6 74 46 48 8B 76 30 48 85 F6 74 3D "
        "48 8B D7 48 8B CE E8"
    ),
    "ActorSyncRot": (
        "40 53 48 83 EC 20 48 8B 99 B0 03 00 00 33 C0 48 85 DB 74 2F "
        "48 8B 4B 50 48 85 C9 74 26 89 81 A4 15 00 00 89 81 ?? 1A 00 00 "
        "89 81 ?? 1A 00 00 C6"
    ),
    "WorldRaycast": (
        "48 83 EC 48 48 8B 84 24 80 00 00 00 48 89 44 24 38 "
        "8A 44 24 78 88 44 24 30 48 8B 44 24 70 48 89 44 24 28 "
        "4C 89 4C 24 20 4D 8B C8 4C 8B C2 48 8B D1 "
        "48 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 83 C4 48 C3"
    ),
    "GetCollisionFilter": (
        "41 B9 D7 40 00 00 83 F9 02 74 61 83 F9 01 "
        "B8 D7 C0 10 00 44 0F 44 C8 49 8B C1 48 0F BA E8 11"
    ),
    "GetLocalizedText": (
        "44 8B C1 48 8B 0D ?? ?? ?? ?? 8B 91 9C 1D 00 00 E9 ?? ?? ?? ??"
    ),
    "GlobalResMgr": (
        "48 8B 0D ?? ?? ?? ?? 48 8B D3 E8 ?? ?? ?? ?? "
        "48 8B 0D ?? ?? ?? ?? 48 85 C9 74 16 48 81 C1 A8"
    ),
    "LookupG1AInBank": (
        "4C 8B 49 60 44 8B DA 33 C9 4D 85 C9 74 31 "
        "4D 8B 49 28 4D 85 C9 74 28 45 8B 51 0C 44 8B C1 45 85 D2 74 1C"
    ),
    "TmgGetClip": (
        "40 53 48 83 EC 20 48 8B D9 41 83 C8 FF 48 8B 49 08 "
        "E8 1E 00 00 00 83 F8 FF 75 08 33 C0 48 83 C4 20 5B C3 48 8B 0B 8B D0"
    ),
    "AcquireBundle": (
        "48 89 5C 24 18 48 89 54 24 10 56 57 41 56 48 83 EC 30 "
        "48 8B F1 49 8B D8 48 83 C1 20 48 8B FA E8 ?? ?? ?? ??"
    ),
    "ReleaseBundle": (
        "48 89 5C 24 20 48 89 54 24 10 55 56 57 41 56 41 57 48 8B EC 48 83 EC 40 "
        "48 8B F1 4C 8B FA 48 83 C1 20 33 FF E8 ?? ?? ?? ??"
    ),
    "LookupF0Row": (
        "4C 8B DC 49 89 5B 08 57 48 83 EC 40 81 FA FE FF 00 00 77 6B "
        "49 83 63 18 00 48 8D B9 78 01 00 00"
    ),
}

GET_LOAD_CTX_AOB = "48 8B 05 ?? ?? ?? ?? 48 85 C0 74 08 48 8B 80 38 96 3F 00 C3 C3"

UNLOCK_PROLOGUE = bytes.fromhex("4C 8B 19 44 0F B7 D2 33 C9 66 89 54 24 10")
LEARNED_AND_LEVEL_PROLOGUE = bytes.fromhex("4C 8B 09 45 33 DB 41 8B CB 66 89 54 24 10")
MASTER_SPAWN_PROLOGUE = bytes.fromhex("48 8B C4 55 53 56 57 41 54 41 55 41 56 41 57")
ON_ACTION_CHANGE_PROLOGUE = bytes.fromhex("48 89 5C 24 10 4C 89 4C 24 20 55 56 57 41 54")
QUEUE_HIT_PROLOGUE = bytes.fromhex("48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18")
LOOKUP_G1A_PROLOGUE = bytes.fromhex("4C 8B 49 60 44 8B DA 33 C9 4D 85 C9 74 31")
TMG_GET_CLIP_PROLOGUE = bytes.fromhex(
    "40 53 48 83 EC 20 48 8B D9 41 83 C8 FF 48 8B 49 08"
)
FAST_SHEATHE_ACTIONS = (
    0x044E, 0x044F, 0x0450,
    0x62D8, 0x62D9, 0x62DA, 0x62DB, 0x62DC, 0x62DD,
    0x63BA,
)


class CheckFailed(Exception):
    """An expected live invariant could not be verified."""


def require(condition, message):
    if not condition:
        raise CheckFailed(message)


def find_pid():
    output = subprocess.check_output(
        ["tasklist", "/FI", "IMAGENAME eq Nioh3.exe", "/FO", "CSV", "/NH"],
        encoding="oem", errors="replace", stderr=subprocess.STDOUT,
    )
    pids = [
        int(row[1]) for row in csv.reader(output.splitlines())
        if len(row) >= 2 and row[0].casefold() == EXE.casefold()
    ]
    require(pids, f"{EXE} is not running")
    require(len(pids) == 1, f"Multiple game processes {pids}, select one with --pid")
    return pids[0]


def windows_api():
    kernel = ct.WinDLL("kernel32", use_last_error=True)
    psapi = ct.WinDLL("psapi", use_last_error=True)
    kernel.OpenProcess.argtypes = (wt.DWORD, wt.BOOL, wt.DWORD)
    kernel.OpenProcess.restype = wt.HANDLE
    kernel.CloseHandle.argtypes = (wt.HANDLE,)
    kernel.CloseHandle.restype = wt.BOOL
    kernel.ReadProcessMemory.argtypes = (
        wt.HANDLE, ct.c_void_p, ct.c_void_p, ct.c_size_t, ct.POINTER(ct.c_size_t),
    )
    kernel.ReadProcessMemory.restype = wt.BOOL
    psapi.EnumProcessModulesEx.argtypes = (
        wt.HANDLE, ct.POINTER(wt.HMODULE), wt.DWORD, ct.POINTER(wt.DWORD), wt.DWORD,
    )
    psapi.EnumProcessModulesEx.restype = wt.BOOL
    psapi.GetModuleBaseNameW.argtypes = (wt.HANDLE, wt.HMODULE, wt.LPWSTR, wt.DWORD)
    psapi.GetModuleBaseNameW.restype = wt.DWORD
    return kernel, psapi


def image_base(psapi, handle):
    capacity = 256
    needed = wt.DWORD()
    while True:
        modules = (wt.HMODULE * capacity)()
        if not psapi.EnumProcessModulesEx(
            handle, modules, ct.sizeof(modules), ct.byref(needed), LIST_MODULES_ALL
        ):
            raise ct.WinError(ct.get_last_error())
        count = needed.value // ct.sizeof(wt.HMODULE)
        if count <= capacity:
            break
        capacity = count

    name = ct.create_unicode_buffer(260)
    for module in modules[:count]:
        if not psapi.GetModuleBaseNameW(handle, module, name, len(name)):
            raise ct.WinError(ct.get_last_error())
        if name.value.casefold() == EXE.casefold():
            return module
    raise CheckFailed(f"No {EXE} image in the selected process")


class Memory:
    def __init__(self, kernel, handle):
        self.kernel = kernel
        self.handle = handle

    def read(self, address, size):
        require(0 < address < address + size <= (1 << 64), f"Invalid read at {address:#x}")
        data = ct.create_string_buffer(size)
        copied = ct.c_size_t()
        if not self.kernel.ReadProcessMemory(
            self.handle, address, data, size, ct.byref(copied)
        ):
            error = ct.WinError(ct.get_last_error())
            raise CheckFailed(f"ReadProcessMemory at {address:#x} ({size} bytes) failed, {error}")
        require(copied.value == size, f"Short read at {address:#x} ({copied.value}/{size})")
        return data.raw

    def unpack(self, address, fmt):
        return struct.unpack(fmt, self.read(address, struct.calcsize(fmt)))

    def follow(self, slot, *offsets):
        # Dereference the global pointer slot before following the field offsets.
        for offset in (0, *offsets):
            address = slot + offset
            slot, = self.unpack(address, "<Q")
            require(slot, f"Null pointer at {address:#x} (offset {offset:#x})")
        return slot

    def rel32(self, match, displacement_offset):
        operand = match + displacement_offset
        displacement, = self.unpack(operand, "<i")
        return operand + 4 + displacement


def text_section(mem, base):
    dos = mem.read(base, 64)
    require(dos[:2] == b"MZ", "Missing DOS signature")
    nt_offset, = struct.unpack_from("<i", dos, 0x3C)
    require(nt_offset >= 64, "Invalid e_lfanew")
    nt = mem.read(base + nt_offset, 24)
    signature, machine, count = struct.unpack_from("<4sHH", nt)
    require(signature == b"PE\0\0" and machine == 0x8664, "Expected an AMD64 PE image")
    optional_size, = struct.unpack_from("<H", nt, 20)
    require(1 <= count <= 96 and optional_size >= 64, "Invalid PE header sizes")
    optional = mem.read(base + nt_offset + 24, 64)
    require(optional[:2] == b"\x0b\x02", "Expected a PE32+ optional header")
    image_size, headers_size = struct.unpack_from("<II", optional, 56)
    table = nt_offset + 24 + optional_size
    require(table + 40 * count <= headers_size <= image_size, "Invalid section table")
    sections = mem.read(base + table, 40 * count)
    for i in range(0, len(sections), 40):
        name, size, rva = struct.unpack_from("<8sII", sections, i)
        if name == b".text\0\0\0":
            require(0 < size and headers_size <= rva < rva + size <= image_size,
                    "Invalid .text virtual range")
            return base + rva, size
    raise CheckFailed("Missing .text section")


def scan_aobs(mem, base, size):
    patterns = {}
    for name, aob in AOBS.items():
        tokens = aob.split()
        regex = b"".join(
            b"." if token == "??" else re.escape(bytes.fromhex(token))
            for token in tokens
        )
        patterns[name] = re.compile(regex, re.DOTALL), len(tokens)

    counts = dict.fromkeys(patterns, 0)
    first = {}
    chunk_size = 4 * 1024 * 1024
    overlap = max(width for _, width in patterns.values()) - 1
    tail = b""
    for offset in range(0, size, chunk_size):
        data = tail + mem.read(base + offset, min(chunk_size, size - offset))
        for name, (regex, width) in patterns.items():
            # Skip matches wholly inside the previous chunk, even for shorter AOBs.
            pos = max(0, len(tail) - width + 1)
            while True:
                match = regex.search(data, pos)
                if match is None:
                    break
                counts[name] += 1
                first.setdefault(name, base + offset - len(tail) + match.start())
                pos = match.start() + 1  # Include overlapping matches.
        tail = data[-overlap:]

    unique = {}
    for name, count in counts.items():
        if count == 1:
            unique[name] = first[name]
            print(f"[PASS] AOB {name}  match_count=1  address={first[name]:#x}")
        else:
            print(f"[FAIL] AOB {name}  match_count={count}  expected 1")
    return unique


def resolve(mem, hits, name):
    require(name in hits, f"{name} has no unique match")
    # Signed disp32 offsets, measured from the start of the matched AOB.
    offsets = {"ParamMgr": 3, "ActorMgr": 7, "UnlockMgrRef": 12, "GlobalResMgr": 3}
    if name in offsets:
        return mem.rel32(hits[name], offsets[name])
    return hits[name]


def prologue(mem, hits, source, expected):
    target = resolve(mem, hits, source)
    actual = mem.read(target, len(expected))
    require(actual == expected,
            f"{target:#x} got {actual.hex(' ')}  expected {expected.hex(' ')}")
    return f"{target:#x}  all {len(expected)} bytes match"


def c4_row(mem, hits, target_key=0x4743):
    header = mem.follow(resolve(mem, hits, "ParamMgr"), 0x130, 0x00)
    count, = mem.unpack(header + 4, "<I")
    require(200 <= count <= 5000, f"Invalid C4 count {count}")
    rows = mem.read(header + 8, count * C4_STRIDE)
    reason = f"Skill key {target_key:#x} missing at row offset +0x18"
    for i in range(0, len(rows), C4_STRIDE):
        key, = struct.unpack_from("<H", rows, i + 0x18)
        if key == target_key:
            weapon, category = rows[i + 0xAC], rows[i + 0xB9]
            fields = f"row={header + 8 + i:#x}  WeaponType={weapon}  Category={category}"
            if weapon == category == 0:
                return fields
            reason = f"{fields}  expected both to be zero"
    raise CheckFailed(reason)


def katana_table(mem, hits):
    manager_slot = resolve(mem, hits, "ActorMgr")
    moveset = mem.follow(manager_slot, 0x1360, 0x3B0, 0x08, 0x1F0)
    # +0x88, +0x90, +0x98 are two pointers followed by a uint16 count.
    begin, end, count = mem.unpack(moveset + 0x88, "<QQH")
    require(100 <= count <= 2048, f"Invalid F0 count {count}")
    require(begin and end - begin >= count * F0_STRIDE,
            f"Invalid F0 range {begin:#x}..{end:#x} for {count} rows")
    table = mem.read(begin, count * F0_STRIDE)
    first_id, = struct.unpack_from("<I", table)
    require(first_id == 0x61A8, f"first_id={first_id:#x}, expected 0x61A8")
    return table


def transitions(mem, table, action, minimum, maximum):
    for i in range(0, len(table), F0_STRIDE):
        action_id, = struct.unpack_from("<I", table, i)
        if action_id != action:
            continue
        p_t2, start, cnt = struct.unpack_from("<QHH", table, i + 0x50)
        fields = f"p_t2={p_t2:#x}  start={start}  cnt={cnt}"
        require(p_t2 and minimum <= cnt <= maximum,
                f"{fields}  expected a pointer and {minimum}..{maximum} entries")
        # Validate the base and the indexed slice of the 64-bit pointer array.
        try:
            if start:
                mem.read(p_t2, 8)
            pointers = mem.unpack(p_t2 + start * 8, f"<{cnt}Q")
            require(any(pointers), "No transition rows")
            for pointer in pointers:
                if pointer:
                    mem.read(pointer, TRANSITION_SIZE)
        except CheckFailed as error:
            raise CheckFailed(f"{fields}  {error}") from error
        return fields
    raise CheckFailed("Action is missing from the F0 table")


def check(label, function, *args):
    try:
        detail = function(*args)
    except CheckFailed as error:
        print(f"[FAIL] {label}  {error}")
        return False
    print(f"[PASS] {label}  {detail}")
    return True


def find_f0(table, action):
    for i in range(0, len(table), F0_STRIDE):
        action_id, = struct.unpack_from("<I", table, i)
        if action_id == action:
            return i
    raise CheckFailed("Action is missing from the F0 table")


def check_d20_skill_key(mem, table, action, allowed_keys):
    off = find_f0(table, action)
    d20, = struct.unpack_from("<Q", table, off + 0x20)
    require(d20, "Null d20 pointer")
    key, = mem.unpack(d20 + 0xDC, "<I")
    require(key in allowed_keys,
            f"d20={d20:#x} d20+0xDC={key:#x}  expected one of {[hex(k) for k in allowed_keys]}")
    return f"d20={d20:#x}  d20+0xDC={key:#x}"


def check_tenpu_action(mem, table):
    off = find_f0(table, 0x6402)
    d20, = struct.unpack_from("<Q", table, off + 0x20)
    require(d20, "Null d20 pointer")
    key, = mem.unpack(d20 + 0xDC, "<I")
    require(key == 0x43A7, f"d20+0xDC={key:#x}, expected 0x43A7")
    spd, start_f, end_f = mem.unpack(d20 + 0xB8, "<HHH")
    require((spd, start_f, end_f) == (50, 100, 127),
            f"d20+0xB8=({spd}, {start_f}, {end_f}), expected (50, 100, 127)")
    p_atk, atk_start, atk_cnt = struct.unpack_from("<QHH", table, off + 0x40)
    require(p_atk and atk_cnt >= 5, f"Invalid AttackRow array p_atk={p_atk:#x} cnt={atk_cnt}")
    atk4, = mem.unpack(p_atk + (atk_start + 4) * 8, "<Q")
    require(atk4, "Null AttackRow[4]")
    ar = mem.read(atk4, 0x50)
    f_start, = struct.unpack_from("<H", ar, 0x08)
    sh = ar[0x37]
    u38, = struct.unpack_from("<H", ar, 0x38)
    b3e = ar[0x3E]
    u40, = struct.unpack_from("<I", ar, 0x40)
    require(f_start == 110 and sh == 0 and b3e == 50 and (u40 & 2) != 0,
            f"AttackRow[4] mismatch f={f_start} sh={sh} b3e={b3e} u40={u40:#x}")
    return f"d20={d20:#x}  atk4={atk4:#x}  u38={u38} ({u38 * 6.0 / 100.0:.1f}m)"


def check_sheathe_router(mem, table):
    off = find_f0(table, 0x638B)
    p_t2, start, cnt = struct.unpack_from("<QHH", table, off + 0x50)
    require(p_t2 and 1 <= cnt <= 64, f"Invalid 0x638B table cnt={cnt}")
    ptrs = mem.unpack(p_t2 + start * 8, f"<{cnt}Q")
    tenpu_rows = 0
    for ptr in ptrs:
        if not ptr:
            continue
        dst = mem.unpack(ptr, "<H")[0]
        key = mem.unpack(ptr + 0x3C, "<I")[0]
        if dst == 0x6402 and key == 0x43A7:
            tenpu_rows += 1
    require(tenpu_rows >= 1, "No 0x6402/0x43A7 rows found in 0x638B")
    return f"cnt={cnt}  tenpu_rows={tenpu_rows}"


def check_fast_sheathes(mem, table):
    for aid in FAST_SHEATHE_ACTIONS:
        off = find_f0(table, aid)
        p_t2, start, cnt = struct.unpack_from("<QHH", table, off + 0x50)
        require(p_t2 and 1 <= cnt <= 126, f"0x{aid:04X} invalid cnt={cnt}")
    return f"all {len(FAST_SHEATHE_ACTIONS)} fast-sheathe actions present (cnt <= 126)"


def check_skill_text_mgr(mem, hits):
    st_mgr = mem.follow(resolve(mem, hits, "ParamMgr"), 0x598)
    header, = mem.unpack(st_mgr + 0x00, "<Q")
    hash_tbl, = mem.unpack(st_mgr + 0x20, "<Q")
    vec_begin, vec_end = mem.unpack(st_mgr + 0x28, "<QQ")
    require(header and hash_tbl and vec_begin and vec_end > vec_begin,
            f"Invalid SkillTextMgr fields header={header:#x} hash={hash_tbl:#x}")
    count, = mem.unpack(header + 4, "<I")
    vec_cnt = (vec_end - vec_begin) // 8
    require(200 <= count <= 5000 and 200 <= vec_cnt <= 5000,
            f"Invalid SkillText counts header={count} vec={vec_cnt}")
    return f"stMgr={st_mgr:#x}  count={count}  vec_cnt={vec_cnt}"


def check_dragon_flash_slash_slot(mem, table):
    off_src = find_f0(table, 0x63DC)
    off_dst = find_f0(table, 0x6316)
    b8_src, = struct.unpack_from("<I", table, off_src + 0xB8)
    b8_dst, = struct.unpack_from("<I", table, off_dst + 0xB8)
    require(b8_src == b8_dst, f"0x6316 F0+0xB8={b8_dst:#x} != 0x63DC F0+0xB8={b8_src:#x}")
    return f"0x6316 present  F0+0xB8={b8_dst:#x} (matches 0x63DC)"


def check_godai_rinten_assets(mem, hits):
    grm = mem.follow(resolve(mem, hits, "GlobalResMgr"))
    head, _ = mem.unpack(grm, "<QQ")
    require(head, "Null GlobalResMgr RB-tree head")

    def find_bundle(target_key):
        _, cur, _ = mem.unpack(head, "<QQQ")
        for _ in range(64):
            if not cur or cur == head:
                return 0
            left, _, right, _, isnil = mem.unpack(cur, "<QQQBB")
            if isnil:
                return 0
            node_key, node_val = mem.unpack(cur + 0x20, "<QQ")
            if node_key == target_key:
                return node_val
            cur = left if target_key < node_key else right
        return 0

    kat_val = find_bundle(0x000600000184)
    ds_val = find_bundle(0x00060000019F)
    require(kat_val and ds_val, f"Missing weapon bundles kat={kat_val:#x} ds={ds_val:#x}")

    kat_g1a, = mem.unpack(kat_val + 0x2F8, "<Q")
    ds_g1a, = mem.unpack(ds_val + 0x2F8, "<Q")
    ds_obj18, = mem.unpack(ds_val + 0x18, "<Q")
    ds_ms, = mem.unpack(ds_obj18 + 0x468, "<Q")
    f0_start, _, f0_cnt = mem.unpack(ds_ms + 0x88, "<QQH")
    raw_f0 = mem.read(f0_start, f0_cnt * F0_STRIDE)
    ds_63f6 = None
    for i in range(0, len(raw_f0), F0_STRIDE):
        if struct.unpack_from("<I", raw_f0, i)[0] == 0x63F6:
            ds_63f6 = raw_f0[i:i + F0_STRIDE]
            break
    require(ds_63f6 is not None, "Dual Swords 0x63F6 missing")
    d20_ptr, = struct.unpack_from("<Q", ds_63f6, 0x20)
    atk_cnt, = struct.unpack_from("<H", ds_63f6, 0x4A)
    anim_id, = mem.unpack(d20_ptr + 0x20, "<I")
    g1a_hash, = mem.unpack(d20_ptr + 0xF0, "<I")
    require(anim_id == 0x1504 and g1a_hash == 0xD9A12D7B and 1 <= atk_cnt <= 32,
            f"Unexpected 0x63F6 anim={anim_id:#x} g1aHash={g1a_hash:#x} atk_cnt={atk_cnt}")

    def has_g1a(bank, target_hash):
        d60, = mem.unpack(bank + 0x60, "<Q")
        tbl, = mem.unpack(d60 + 0x28, "<Q")
        cnt, = mem.unpack(tbl + 0x0C, "<I")
        ids_p, = mem.unpack(tbl + 0x38, "<Q")
        ids = struct.unpack(f"<{cnt}I", mem.read(ids_p, cnt * 4))
        return target_hash in ids

    require(has_g1a(ds_g1a, g1a_hash) and not has_g1a(kat_g1a, g1a_hash),
            "G1A hash presence check failed")
    return f"DualSw 0x63F6 anim={anim_id:#x} g1aHash={g1a_hash:#x} atk={atk_cnt}"


def check_phys_comp_yaw(mem, hits):
    manager_slot = resolve(mem, hits, "ActorMgr")
    lp = mem.follow(manager_slot, 0x1360)
    phys_comp = mem.follow(manager_slot, 0x1360, 0x3B0, 0x30)
    fx, _fy, fz, _fw = mem.unpack(lp + 0x140, "<4f")
    require(math.isfinite(fx) and math.isfinite(fz) and (fx * fx + fz * fz > 0.5),
            f"Invalid lp+0x140 forward ({fx}, {fz})")
    lp_yaw = math.atan2(fx, fz)
    phys_yaw, = mem.unpack(phys_comp + 0xA4, "<f")
    saved_yaw, = mem.unpack(phys_comp + 0x200, "<f")
    lerp_t, lerp_tgt, _lerp_cnt = mem.unpack(phys_comp + 0xBC, "<ffI")
    turn_t, = mem.unpack(phys_comp + 0xE4, "<f")
    for label, val in (("physYaw", phys_yaw), ("savedYaw", saved_yaw),
                       ("lerp_t", lerp_t), ("lerp_tgt", lerp_tgt), ("turn_t", turn_t)):
        require(math.isfinite(val), f"Non-finite {label}={val}")
    diff_lp = abs(math.remainder(phys_yaw - lp_yaw, 2.0 * math.pi))
    require(diff_lp < 0.05,
            f"physYaw={phys_yaw:.4f} differs from lpYaw={lp_yaw:.4f} (diff={diff_lp:.4f})")
    require(abs(saved_yaw) <= math.pi + 0.05,
            f"savedYaw={saved_yaw:.4f} out of [-pi, pi]")
    return (f"physComp={phys_comp:#x}  lpYaw={lp_yaw:.4f}  physYaw={phys_yaw:.4f}  "
            f"savedYaw={saved_yaw:.4f}  lerp={lerp_t:.2f}")


def check_get_load_ctx(mem, text_base, text_size):
    tokens = GET_LOAD_CTX_AOB.split()
    regex = re.compile(
        b"".join(b"." if t == "??" else re.escape(bytes.fromhex(t)) for t in tokens),
        re.DOTALL,
    )
    width = len(tokens)
    chunk_size = 4 * 1024 * 1024
    overlap = width - 1
    tail = b""
    matches = []
    for offset in range(0, text_size, chunk_size):
        data = tail + mem.read(text_base + offset, min(chunk_size, text_size - offset))
        pos = max(0, len(tail) - width + 1)
        while True:
            m = regex.search(data, pos)
            if m is None:
                break
            matches.append(text_base + offset - len(tail) + m.start())
            pos = m.start() + 1
        tail = data[-overlap:]
    require(len(matches) >= 1, "GetLoadCtx AOB matched 0 times")
    targets = {mem.rel32(addr, 3) for addr in matches}
    require(len(targets) == 1, f"GetLoadCtx AOB matched inconsistent targets: {targets}")
    target = next(iter(targets))
    return f"matches={len(matches)}  first={matches[0]:#x}  ripTarget={target:#x}"


def verify(mem, base):
    text, size = text_section(mem, base)
    print(f"[PASS] {EXE}  base={base:#x}  .text={text:#x}  size={size:#x}")
    hits = scan_aobs(mem, text, size)
    passed = len(hits) == len(AOBS)
    passed &= check("GetLoadCtx (consistent RIP-rel)", check_get_load_ctx, mem, text, size)
    # Evaluate every independent check even if a different signature failed.
    passed &= check("IsSkillUnlocked", prologue, mem, hits, "UnlockMgrRef", UNLOCK_PROLOGUE)
    for name in ("HasSkillLearned", "GetSkillLevel"):
        passed &= check(name, prologue, mem, hits, name, LEARNED_AND_LEVEL_PROLOGUE)
    passed &= check("MasterSpawnEffect", prologue, mem, hits, "MasterSpawnEffect", MASTER_SPAWN_PROLOGUE)
    passed &= check("OnActionChange", prologue, mem, hits, "OnActionChange", ON_ACTION_CHANGE_PROLOGUE)
    passed &= check("QueueHit", prologue, mem, hits, "QueueHit", QUEUE_HIT_PROLOGUE)
    passed &= check("LookupG1AInBank", prologue, mem, hits, "LookupG1AInBank", LOOKUP_G1A_PROLOGUE)
    passed &= check("TmgGetClip", prologue, mem, hits, "TmgGetClip", TMG_GET_CLIP_PROLOGUE)
    passed &= check("C4 0x4743 (四方斩)", c4_row, mem, hits, 0x4743)
    passed &= check("C4 0x7883 (斩钉截铁 template)", c4_row, mem, hits, 0x7883)
    passed &= check("C4 0xCCF6 (斩钉截铁 重 vanilla)", c4_row, mem, hits, 0xCCF6)
    passed &= check("C4 0x6CB8 (暗影朗月 vanilla)", c4_row, mem, hits, 0x6CB8)
    passed &= check("C4 0xAC06 (总卷 vanilla)", c4_row, mem, hits, 0xAC06)
    passed &= check("C4 0xF2F5 (秘剑·泽雾 vanilla)", c4_row, mem, hits, 0xF2F5)
    passed &= check("SkillTextMgr (ParamMgr+0x598)", check_skill_text_mgr, mem, hits)
    passed &= check("Godai Rinten DualSw assets (GlobalResMgr)", check_godai_rinten_assets, mem, hits)
    passed &= check("Player physComp yaw (charComp+0x30)", check_phys_comp_yaw, mem, hits)

    try:
        table = katana_table(mem, hits)
    except CheckFailed as error:
        print(f"[FAIL] Samurai Katana moveset  {error}")
        return False
    print(f"[PASS] Samurai Katana moveset  first_id=0x61A8  count={len(table) // F0_STRIDE}")
    passed &= check("0x05CF (LB+X router, Slot 0x28)", transitions, mem, table, 0x05CF, 4, 64)
    passed &= check("0x06B0 (LB+Y router, Slot 0x31)", transitions, mem, table, 0x06B0, 1, 64)
    passed &= check("0x638C (Hold Y router, Slot 0x03)", transitions, mem, table, 0x638C, 4, 64)
    passed &= check("0x638F (Quick+LB+X router, Slot 0x23)", transitions, mem, table, 0x638F, 1, 64)
    passed &= check("0x630F (燕返　贰)", transitions, mem, table, 0x630F, 1, 254)
    passed &= check("0x6339 (四方斩 Takumi key)", check_d20_skill_key, mem, table, 0x6339, (0x578B, 0x40BA, 0x4743))
    passed &= check("0x6404 (夜叉一文字 连)", check_d20_skill_key, mem, table, 0x6404, (0x058E,))
    passed &= check("0x6402 (天风 speed/wave)", check_tenpu_action, mem, table)
    passed &= check("0x638B (Sheathe router)", check_sheathe_router, mem, table)
    passed &= check("10x Ki Pulse fast-sheathe", check_fast_sheathes, mem, table)
    passed &= check("0x6392 (龙闪 突进)", check_d20_skill_key, mem, table, 0x6392, (0x711C, 0xCCF6, 0xD701))
    passed &= check("0x63DC (斩钉截铁 重 5连斩)", check_d20_skill_key, mem, table, 0x63DC, (0xCCF6,))
    passed &= check("0x6316 (龙闪 大范围5连斩 slot)", check_dragon_flash_slash_slot, mem, table)
    passed &= check("0x6335 (暗影朗月 source)", check_d20_skill_key, mem, table, 0x6335, (0x6CB8,))
    passed &= check("0x6407 (苇名流-一字斩 slot)", check_d20_skill_key, mem, table, 0x6407, (0x058E, 0x6CB8, 0xD703))
    passed &= check("0x6359 (五大轮转 Katana slot)", check_d20_skill_key, mem, table, 0x6359, (0xFFFFFFFF, 0xD702))
    passed &= check("0x63DA (总卷 source)", check_d20_skill_key, mem, table, 0x63DA, (0xAC06,))
    passed &= check("0x635C (紫雷总卷 Kunimatsu slot)", check_d20_skill_key, mem, table, 0x635C, (0xFFFFFFFF, 0xD704))
    passed &= check("0x16BC (秘剑·泽雾 dash-slash source)", check_d20_skill_key, mem, table, 0x16BC, (0xF2F5,))
    passed &= check("0x63E6 (秘剑·泽雾 control-probe source)", check_d20_skill_key, mem, table, 0x63E6, (0xF2F5,))
    passed &= check("0x63E5 (秘剑·泽雾 re-sheathe source)", check_d20_skill_key, mem, table, 0x63E5, (0xF2F5,))
    passed &= check("0x6268 (瞬步·泽雾 Dash slot)", check_d20_skill_key, mem, table, 0x6268, (0xFFFFFFFF, 0xD705))
    passed &= check("0x6269 (瞬步·泽雾 Sheathe slot)", check_d20_skill_key, mem, table, 0x6269, (0xFFFFFFFF, 0xD705))
    return passed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pid", type=int, help="Nioh3.exe PID instead of tasklist discovery")
    args = parser.parse_args()
    try:
        require(sys.platform == "win32" and ct.sizeof(ct.c_void_p) == 8,
                "Use 64-bit Python on Windows")
        pid = args.pid if args.pid is not None else find_pid()
        require(0 < pid <= 0xFFFFFFFF, f"Invalid PID {pid}")
        kernel, psapi = windows_api()
        handle = kernel.OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, False, pid)
        if not handle:
            raise ct.WinError(ct.get_last_error())
        try:
            print(f"Checking PID {pid} with read-only process access")
            passed = verify(Memory(kernel, handle), image_base(psapi, handle))
        finally:
            kernel.CloseHandle(handle)
    except (CheckFailed, OSError, subprocess.SubprocessError, ValueError) as error:
        print(f"[FAIL] {error}")
        return 1

    if passed:
        print("[PASS] All live offset checks passed.")
        return 0
    print("[FAIL] Live offset verification failed. Check the moveset and disable hooks before testing.")
    return 1


if __name__ == "__main__":
    # Redirected Windows output may use a code page without the action name.
    sys.stdout.reconfigure(errors="backslashreplace")
    sys.exit(main())
