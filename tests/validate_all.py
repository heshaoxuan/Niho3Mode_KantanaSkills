"""Validate the workbench independently of CE and the game."""

import codecs
import contextlib
import hashlib
import importlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LEGACY_ROOT = ROOT / "legacy_ce"
TABLE = LEGACY_ROOT / "Nioh3_Katana_Skills.CT"
TEST = "tests/test_katana_logic.lua"
SKIP_DIRS = {".git", "backups", "downloads", "dist", "release_out", "__pycache__"}
MODULES = {
    "json_minimal": "encode decode",
    "input_xinput": "new update isDown justPressed comboJustTriggered describe",
    "aa_action_hook": "install uninstall",
    "katana_probe": ("stepIdleSnapshot stepActionChanged stepReturnToIdle inspectActionStruct "
                     "toggleRecorder scanStanceSlots"),
    "katana_skills_mod": "new tick applySkillSlots restoreSkillSlots",
    "katana_ui": "",
    "katana_init": "shutdown",
}


def check(condition, message):
    if not condition:
        raise ValueError(message)


def check_files():
    for name in ["README.md", "legacy_ce/README.md", "legacy_ce/DOJO_GUIDE.md",
                 "tools/backup_saves.ps1", "backup_now.bat", TEST]:
        check((ROOT / name).read_bytes().strip(), f"Empty file {name}")
    count = 0
    for path in ROOT.rglob("*"):
        if SKIP_DIRS.intersection(path.parts):
            continue
        if path.suffix.lower() not in {".ct", ".lua", ".json", ".md", ".ps1", ".bat", ".py"}:
            continue
        # Windows PowerShell 5.1 requires UTF-8 with BOM for Chinese UI scripts under installer/.
        if path.suffix.lower() == ".ps1" and "installer" in path.parts:
            continue
        if path.is_file():
            with path.open("rb") as stream:
                check(stream.read(3) != codecs.BOM_UTF8, f"UTF-8 BOM in {path}")
            count += 1
    print(f"PASS  No BOM in {count} source and data files")


def check_table():
    root = ET.parse(TABLE).getroot()
    check(root.tag == "CheatTable" and root.get("CheatEngineTableVersion") == "45", "Wrong table format")
    watches = {e.findtext("Address"): e.findtext("VariableType") for e in root.findall("CheatEntries/CheatEntry")}
    for offset, width in [("20", 4), ("28", 8), ("04", 4), ("14", 4)]:
        address = "katana_hook_ctrl+" + offset
        check(watches.get(address) == f"{width} Bytes", f"Missing or incorrect watch {address}")
    bootstrap = root.findtext("LuaScript") or ""
    for token in ["TrainerOrigin", "createOpenDialog", "NIOH3_KATANA_ROOT", "dofile", "katana_init.lua"]:
        check(token in bootstrap, f"Bootstrap missing {token}")
    print("PASS  Cheat table XML, watches and bootstrap")
    return bootstrap


def check_config():
    ids = ("idle engetsuken_start engetsuken_spin shihogiri_slash swallow_wing_1 swallow_wing_2 "
           "yasha_charge yasha_thrust carrier_high_lb_x carrier_mid_lb_x carrier_low_lb_x")
    expected = {
        "version": "0.1.0",
        "process_candidates": ["nioh3.exe", "NIOH3.exe", "Nioh3.exe"],
        "pointers": {
            "manual_action_id_addr": "", "action_writer_addr": "", "action_writer_aob": "",
            "comp_reg": "rcx", "action_reg": "edx", "orig_insn_bytes": "", "action_id_offset": 0,
            "requested_action_id_offset": -1, "action_time_offset": -1, "stance_offset": -1,
            "stance_values": {"high": 0, "mid": 1, "low": 2},
        },
        "action_ids": dict.fromkeys(ids.split(), -1),
        "skill_slot_table": {
            "shihogiri_skill_id": -1, "slot_high_lb_x_addr": "", "slot_mid_lb_x_addr": "", "slot_low_lb_x_addr": "",
        },
        "skills": {
            "shihogiri_direct": {
                "display_name": "四方斩·三段直放", "enabled": True, "trigger": "LB+X", "mode": "auto",
                "stances": {"high": True, "mid": True, "low": True},
            },
            "giant_thrust": {
                "display_name": "巨型突刺", "enabled": True, "trigger": "Y", "instant_thrust": True,
                "cancel_window_min_ms": 200, "cancel_window_max_ms": 1100, "preinput_buffer_ms": 120,
                "linger_after_exit_ms": 100, "override_ttl_ms": 350,
            },
        },
    }
    config = json.loads((LEGACY_ROOT / "config/katana_skills.default.json").read_text(encoding="utf-8"))
    check(config.keys() == expected.keys(), "Unexpected top-level config keys")
    for key, value in expected.items():
        # Compare JSON representations to distinguish true/false from 1/0.
        check(json.dumps(config[key], sort_keys=True) == json.dumps(value, sort_keys=True),
              f"Incorrect defaults in {key}")
    print("PASS  Default config schema and values")


# Ignore punctuation and keywords inside comments, escaped strings and embedded assembler.
LONG_OPEN = re.compile(r"\[(=*)\[")
QUOTED = re.compile(r"""(["'])(?:\\(?:z\s*|\r\n|.)|(?!\1)[^\\\r\n])*\1""", re.DOTALL)
TOKEN = re.compile(r"\s+|[A-Za-z_]\w*|.")


def lua_tokens(source, name):
    pos, line = 0, 1
    while pos < len(source):
        comment = source.startswith("--", pos)
        long_open = LONG_OPEN.match(source, pos + 2 if comment else pos)
        if long_open:
            delim = "]" + long_open[1] + "]"
            end = source.find(delim, long_open.end())
            check(end >= 0, f"{name}:{line} missing {delim}")
            end += len(delim)
            if not comment:
                yield "STRING", line
        elif comment:
            end = source.find("\n", pos)
            if end < 0:
                return
        elif source[pos] in "\"'":
            match = QUOTED.match(source, pos)
            check(match, f"{name}:{line} unterminated string")
            end = match.end()
            yield "STRING", line
        else:
            match = TOKEN.match(source, pos)
            end = match.end()
            if not match[0].isspace():
                yield match[0], line
        line += source.count("\n", pos, end)
        pos = end


def check_lua(source, name, module=False):
    opens = {"(": ")", "{": "}", "[": "]", "function": "end", "repeat": "until",
             "for": "do", "while": "do", "if": "then"}
    stack = []
    tokens = []
    returned = None
    for token, line in lua_tokens(source, name):
        tokens.append(token)
        context, expected, _ = stack[-1] if stack else ("", "", 0)
        if token in opens:
            stack.append((token, opens[token], line))
        elif token in ("else", "elseif"):
            check(context == "if" and expected == "end", f"{name}:{line} unexpected {token}")
            stack[-1] = ("if", "then", line) if token == "elseif" else ("else", "end", line)
        elif token == "do" and expected != "do":
            stack.append(("do", "end", line))
        elif token in ("then", "do", ")", "}", "]", "until", "end"):
            check(token == expected, f"{name}:{line} unexpected {token}, expected {expected or 'no closer'}")
            if token in ("then", "do"):
                stack[-1] = (context, "end", line)
            else:
                stack.pop()
        elif token == "return" and not stack:
            returned = len(tokens)
    if stack:
        context, expected, line = stack[-1]
        raise ValueError(f"{name}:{line} {context} missing {expected}")
    if module:
        result = tokens[returned:] if returned else []
        check(result and result[0] not in (";", "nil") and result[:2] != ["{", "}"],
              f"{name} must return a non-empty module")
    return " ".join(tokens)


def check_sources(bootstrap):
    check_lua(bootstrap, "LuaScript")
    files = sorted([*(LEGACY_ROOT / "ce").glob("*.lua"), *(ROOT / "tests").glob("*.lua")])
    sources, methods = {}, {}
    for path in files:
        name = path.relative_to(ROOT).as_posix()
        code = check_lua(path.read_text(encoding="utf-8"), name, path.parent.name == "ce")
        sources[path.stem] = code
        methods[path.stem] = set(re.findall(r"\bfunction \w+ [.:] (\w+) \(", code))
    for stem, required in MODULES.items():
        check((LEGACY_ROOT / f"ce/{stem}.lua").is_file(), f"Missing legacy_ce/ce/{stem}.lua")
        missing = set(required.split()) - methods[stem]
        check(not missing, f"{stem} missing methods {sorted(missing)}")

    # Link constructor calls in the loader and calls on known workbench instances.
    init = (LEGACY_ROOT / "ce/katana_init.lua").read_text(encoding="utf-8")
    bindings = dict(re.findall(r'^\s*local\s+(\w+)\s*=\s*module\("(\w+)"\)', init, re.M))
    check(set(bindings.values()) == MODULES.keys() - {"katana_init"}, "Unexpected katana_init imports")
    bindings.update({
        "app": "katana_init", "engine": "katana_skills_mod", "KatanaModEngine": "katana_skills_mod",
        "probe": "katana_probe", "hook": "aa_action_hook", "ui": "katana_ui",
        "input": "input_xinput", "inputPoller": "input_xinput", "pad": "input_xinput",
    })
    for caller, code in sources.items():
        for obj, method in re.findall(r"\b(\w+) [.:] (\w+) \(", code):
            if obj in bindings:
                dest = bindings[obj]
                check(method in methods[dest], f"{caller} calls missing {dest}.{method}")
        if caller in ("katana_skills_mod", "katana_probe"):
            for callback in set(re.findall(r"\benv \. (\w+) \(", code)):
                check(f" {callback} = " in sources["katana_init"], f"Missing env.{callback} in katana_init")
    print(f"PASS  Lua blocks, delimiters, module returns and bindings in {len(files)} files")
    return files


def run_lua(files, bootstrap):
    # Compile all modules, including CE-only files, then execute only the isolated suite.
    equals = ""
    while f"]{equals}]" in bootstrap:
        equals += "="
    chunk = f"assert(load([{equals}[{bootstrap}]{equals}], 'LuaScript'))\n"
    for path in files:
        chunk += f"assert(loadfile('{path.relative_to(ROOT).as_posix()}'))\n"
    chunk += f"assert(dofile('{TEST}'))\n"
    for command in ("lua5.3", "lua53", "lua", "lua5.4", "lua54"):
        exe = shutil.which(command)
        if exe:
            probe = subprocess.run([exe, "-v"], capture_output=True, timeout=10)
            if re.search(rb"Lua 5\.[34]\b", probe.stdout + probe.stderr):
                subprocess.run([exe, "-E", "-"], cwd=ROOT, input=chunk.encode(), check=True, timeout=60)
                print(f"PASS  Runtime tests using {exe}")
                return
    for module in ("lupa.lua53", "lupa.lua54"):
        try:
            runtime = importlib.import_module(module).LuaRuntime
        except ModuleNotFoundError:
            continue
        with contextlib.chdir(ROOT):
            runtime().execute(chunk)
        print(f"PASS  Runtime tests using {module}")
        return
    print("SKIP  No Lua 5.3/5.4 or compatible lupa found. Run the built-in CE self-test.")


def check_backup():
    ps = shutil.which("powershell") or shutil.which("pwsh")
    check(ps, "PowerShell is required for save integration tests")
    script = ROOT / "tools/backup_saves.ps1"
    with tempfile.TemporaryDirectory(prefix="nioh3-validate-") as scratch:
        saves, backups = Path(scratch) / "Savedata", Path(scratch) / "test backups"

        def invoke(action, *args, expect_error=False):
            cmd = [ps, "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File", script,
                   "-Action", action, "-SaveRoot", saves, "-BackupRoot", backups, *args]
            result = subprocess.run(cmd, cwd=scratch, capture_output=True, timeout=90)
            check((result.returncode != 0) == expect_error,
                  f"{action} returned {result.returncode}: {(result.stdout + result.stderr).decode(errors='replace')}")
            if expect_error:
                check(b"SHA-256" in result.stderr, "Restore failed for a reason other than a hash mismatch")
            return result.stdout

        # Distinct snapshots catch a Restore -Latest implementation that picks the oldest ZIP.
        saves.mkdir()
        (saves / "SYSTEM.DAT").write_bytes(b"older snapshot")
        invoke("Backup")
        earlier = set(backups.iterdir())
        payload = {"SYSTEM.DAT": bytes(range(256)), "slot 01/太刀.dat": b"\x00test\xff", "slot 01/empty": b""}
        for rel, data in payload.items():
            (saves / rel).parent.mkdir(parents=True, exist_ok=True)
            (saves / rel).write_bytes(data)

        invoke("Backup")
        archive, = set(backups.glob("*_nioh3_save.zip")) - earlier
        manifest, = set(backups.glob("*_manifest.json")) - earlier
        metadata = json.loads(manifest.read_text(encoding="utf-8"))
        check(metadata["archive"] == archive.name == metadata["timestamp"] + "_nioh3_save.zip", "Archive naming")
        check(manifest.name == metadata["timestamp"] + "_manifest.json", "Manifest naming")
        expected = {p: (len(data), hashlib.sha256(data).hexdigest()) for p, data in payload.items()}
        found = {f["path"]: (f["size"], f["sha256"].lower()) for f in metadata["files"]}
        check(found == expected, "Manifest hashes or sizes mismatch")
        listing = invoke("List").split()
        for field in [metadata["timestamp"], archive.name, str(archive.stat().st_size), str(len(payload))]:
            check(field.encode() in listing, f"List missing {field}")

        changed = b"pre-restore content"
        (saves / "SYSTEM.DAT").write_bytes(changed)
        (saves / "slot 01/太刀.dat").unlink()
        invoke("Restore", "-Latest")
        for rel, (_, digest) in expected.items():
            check(hashlib.sha256((saves / rel).read_bytes()).hexdigest() == digest, f"Restore mismatch for {rel}")
        safety, = set(backups.glob("*_manifest.json")) - earlier - {manifest}
        pre = json.loads(safety.read_text(encoding="utf-8"))
        check(pre["kind"] == "pre-restore", "Missing pre-restore safety backup")
        with zipfile.ZipFile(backups / pre["archive"]) as z:
            check(z.read("SYSTEM.DAT") == changed, "Safety backup lost the modified file")

        metadata["files"][0]["sha256"] = "0" * 64
        manifest.write_text(json.dumps(metadata), encoding="utf-8")
        (saves / "SYSTEM.DAT").write_bytes(changed)
        invoke("Restore", "-BackupName", archive.name, expect_error=True)
        check((saves / "SYSTEM.DAT").read_bytes() == changed, "Corrupt backup overwrote save data")
    check(not Path(scratch).exists(), "Temporary test directory was not removed")
    print("PASS  Backup, List, Restore -Latest, safety ZIP, hash checks and cleanup")


def main():
    check_files()
    bootstrap = check_table()
    check_config()
    files = check_sources(bootstrap)
    run_lua(files, bootstrap)
    check_backup()
    print("PASS  All required checks completed")


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        sys.exit(f"FAIL  {error}")
