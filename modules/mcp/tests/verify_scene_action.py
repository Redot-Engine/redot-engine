#!/usr/bin/env python3
"""Regression test for MCP scene_action instance/inherited-scene save bugs.

Self-contained: embeds the editor-produced ground-truth fixtures (originally
from the companion game project's issue/ folder) and runs against a throwaway
project directory, so no external game project is needed.

Covers the three data-loss bugs fixed for MCP scene_action, plus the uid
preservation constraint and the composition round-trip smoke:

  A  set_prop on a node that only exists inside an instantiated child scene
     must persist an override (editable-children mechanism) or return an
     explicit error. Silent success + zero bytes written is a failure.
  B  a mutating action on a root-instance / inherited scene must preserve the
     instance= reference and write only the real diff. Inlining the base is a
     failure.
  C  the instance action must not pin base-scene properties nobody changed;
     only real diffs get written.
  uid  gd_scene headers and ext_resources keep their uid= attributes across
     saves — preserved, not regenerated (the text saver truncates the target
     file before querying its uid callback, so the MCP server captures the
     header uid just before saving and hands it to the callback).
  comp  a plain composition scene (plain root + child instance) still
     round-trips: file-owned edits persist, instance entries stay clean, and
     the saved file reloads.

Adapted from reproduce_mcp_scene_action_bug.py with inverted assertions:

    exit 0 = all checks pass (no regression)
    exit 1 = at least one check failed (regression)
    exit 2 = infrastructure failure (server could not run)

Usage:
    python3 verify_scene_action.py --binary /path/to/redot.linuxbsd.editor.x86_64
    # or set $REDOT_BIN; falls back to `redot` on PATH.
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

# ---------------------------------------------------------------------------
# Ground-truth fixtures (editor-produced). Embedded so the test is portable.
# ---------------------------------------------------------------------------

BASE_FILE_TSCN = """[gd_scene load_steps=3 format=3 uid="uid://siq7np4xxary"]

[sub_resource type="SphereMesh" id="SphereMesh_dm26i"]

[sub_resource type="SphereShape3D" id="SphereShape3D_s1l6a"]

[node name="BaseFile" type="RigidBody3D"]
mass = 10.0

[node name="MeshInstance3D" type="MeshInstance3D" parent="."]
mesh = SubResource("SphereMesh_dm26i")

[node name="CollisionShape3D" type="CollisionShape3D" parent="."]
shape = SubResource("SphereShape3D_s1l6a")

[node name="Camera3D" type="Camera3D" parent="."]
"""

NEW_INHERITED_BASE_FILE_TSCN = """[gd_scene load_steps=3 format=3 uid="uid://bjbcjuvtmbver"]

[ext_resource type="PackedScene" uid="uid://siq7np4xxary" path="res://issue/Base_file.tscn" id="1_4amlf"]

[sub_resource type="BoxMesh" id="BoxMesh_4amlf"]
size = Vector3(2, 2, 2)

[node name="BaseFile" instance=ExtResource("1_4amlf")]

[node name="MeshInstance3D" parent="." index="0"]
mesh = SubResource("BoxMesh_4amlf")
"""

BASE_FILE_UID = "uid://siq7np4xxary"
NEW_INHERITED_BASE_FILE_UID = "uid://bjbcjuvtmbver"


# ---------------------------------------------------------------------------
# Minimal MCP stdio client (JSON-RPC 2.0, one message per line)
# ---------------------------------------------------------------------------

class McpServer:
    def __init__(self, binary, project):
        self.proc = subprocess.Popen(
            [binary, "--headless", "--path", str(project), "--mcp-server"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, text=True, bufsize=1)
        self.responses = {}
        self.stderr_lines = []
        self._next_id = 1
        threading.Thread(target=self._read_stdout, daemon=True).start()
        threading.Thread(target=self._read_stderr, daemon=True).start()

    def _read_stdout(self):
        for line in self.proc.stdout:
            line = line.strip()
            if not line:
                continue
            try:
                msg = json.loads(line)
            except Exception:
                continue
            if isinstance(msg, dict) and "id" in msg:
                self.responses[msg["id"]] = msg

    def _read_stderr(self):
        for line in self.proc.stderr:
            self.stderr_lines.append(line.rstrip())

    def _send(self, obj):
        self.proc.stdin.write(json.dumps(obj) + "\n")
        self.proc.stdin.flush()

    def _wait(self, rid, timeout):
        deadline = time.time() + timeout
        while time.time() < deadline:
            if rid in self.responses:
                return self.responses.pop(rid)
            if self.proc.poll() is not None:
                raise RuntimeError(
                    f"server exited with code {self.proc.returncode}")
            time.sleep(0.05)
        raise TimeoutError(f"no response for request id {rid} within {timeout}s")

    def start(self):
        self._next_id += 1
        self._send({"jsonrpc": "2.0", "id": self._next_id, "method": "initialize",
                    "params": {"protocolVersion": "2024-11-05", "capabilities": {},
                               "clientInfo": {"name": "scene-action-regression",
                                              "version": "1.0"}}})
        self._wait(self._next_id, 60)
        self._send({"jsonrpc": "2.0", "method": "notifications/initialized"})

    def call_tool(self, name, arguments, timeout=90):
        self._next_id += 1
        rid = self._next_id
        self._send({"jsonrpc": "2.0", "id": rid, "method": "tools/call",
                    "params": {"name": name, "arguments": arguments}})
        resp = self._wait(rid, timeout)
        if "error" in resp:
            raise RuntimeError(f"JSON-RPC error: {resp['error']}")
        result = resp.get("result", {})
        texts = [c.get("text", "") for c in (result.get("content") or [])
                 if isinstance(c, dict) and c.get("type") == "text"]
        text = "\n".join(texts) if texts else json.dumps(result)
        return bool(result.get("isError")), text

    def close(self):
        try:
            self.proc.terminate()
            self.proc.wait(timeout=5)
        except Exception:
            self.proc.kill()


def scene_action(server, label, **args):
    """Run one scene_action call; print the server's verbatim response."""
    is_error, text = server.call_tool("scene_action", args)
    status = "ERROR" if is_error else "OK   "
    print(f"  [{status}] {label}: {text.strip()}")
    return is_error, text


def dump(text, prefix="        | "):
    for line in text.rstrip("\n").splitlines():
        print(prefix + line)


def node_entry_props(text: str, node_name: str, require_instance: bool = False) -> list[str]:
    """Property lines under the [node name="<node_name>" ...] entry.

    With require_instance=True only entries carrying an instance= reference match."""
    props: list[str] = []
    in_entry = False
    for line in text.splitlines():
        if line.startswith("["):
            in_entry = line.startswith(f'[node name="{node_name}"') and (
                not require_instance or "instance=" in line
            )
            continue
        if in_entry and line.strip():
            props.append(line.strip())
    return props


# ---------------------------------------------------------------------------
# Checks
# ---------------------------------------------------------------------------

def check_a(server, issue_dir):
    """Bug A (+C baseline): nested-instance edit persistence; clean instance entry."""
    print("\n=== Check A: silent drop of edits inside an instantiated scene ===")
    target = issue_dir / "mcp_repro_a_silent_drop.tscn"
    res_target = "res://issue/mcp_repro_a_silent_drop.tscn"

    is_err, _ = scene_action(server, "create empty scene",
                             action="create", scene_path=res_target,
                             node_type="Node3D", node_name="ReproRoot")
    if is_err:
        raise RuntimeError("create failed — cannot continue check A")

    is_err, _ = scene_action(server, "instance Base_file.tscn under '.'",
                             action="instance", scene_path=res_target,
                             node_path=".",
                             instance_path="res://issue/Base_file.tscn")
    if is_err:
        raise RuntimeError("instance failed — cannot continue check A")

    baseline = target.read_text()
    print("  file after create+instance:")
    dump(baseline)

    # Bug C: we set NO properties, so a faithful instance entry carries none.
    # Base_file's root has mass=10.0 (non-default), so the pre-fix code pinned it.
    base_props = node_entry_props(BASE_FILE_TSCN, "BaseFile")
    pinned = node_entry_props(baseline, "BaseFile", require_instance=True)
    c_ok = True
    if pinned and all(p in base_props for p in pinned):
        print(f"  -> FAIL: instance entry re-pins {len(pinned)} base-scene propert"
              f"{'y' if len(pinned) == 1 else 'ies'} we never set:")
        for p in pinned:
            print("        | " + p)
        c_ok = False
    elif pinned:
        print(f"  -> instance entry carries properties not in Base_file's root: {pinned}")
    else:
        print("  -> instance entry is clean (nothing re-pinned; bug C fixed)")

    # uid constraint on the same artifact.
    if f'uid="{BASE_FILE_UID}"' not in baseline:
        print(f"  -> FAIL: ext_resource uid {BASE_FILE_UID} missing after save")
        c_ok = False
    else:
        print("  -> ext_resource uid preserved")

    # Bug A: edit a node that only exists INSIDE the instantiated scene.
    is_err, _ = scene_action(server, "set_prop BaseFile/Camera3D far=1234.5",
                             action="set_prop", scene_path=res_target,
                             node_path="BaseFile/Camera3D",
                             property="far", value=1234.5)

    after = target.read_text()
    print("  file after set_prop:")
    dump(after)

    a_ok = True
    if is_err:
        print("  -> server returned an explicit error (acceptable: no silent loss)")
    elif "Camera3D" in after and "far" in after:
        print("  -> override entry written (bug A fixed via editable children)")
        if '[editable path="BaseFile"]' not in after:
            print("  -> FAIL: [editable path] entry missing")
            a_ok = False
    else:
        print("  -> FAIL: server reported SUCCESS but the file is UNCHANGED:")
        print("     the edit existed only in memory and vanished at save time.")
        a_ok = False

    # The scene's own header uid (generated at create time) must survive the
    # next save unchanged — the saver truncates the file before querying the
    # uid callback, so this exercises the pre-save capture path.
    uid_before = re.search(r'\[gd_scene [^\]]*uid="([^"]+)"\]', baseline)
    uid_after = re.search(r'\[gd_scene [^\]]*uid="([^"]+)"\]', after)
    if not uid_before or not uid_after:
        print("  -> FAIL: gd_scene header uid missing")
        a_ok = False
    elif uid_before.group(1) != uid_after.group(1):
        print(f"  -> FAIL: gd_scene header uid regenerated across saves: "
              f"{uid_before.group(1)} -> {uid_after.group(1)}")
        a_ok = False
    else:
        print("  -> gd_scene header uid stable across saves (capture path)")

    return a_ok, c_ok


def check_b(server, issue_dir):
    """Bug B: inherited (root-instance) scene must keep its instance= reference."""
    print("\n=== Check B: inherited-root scene flattened on save ===")
    src_text = NEW_INHERITED_BASE_FILE_TSCN
    target = issue_dir / "mcp_repro_b_flattened.tscn"
    res_target = "res://issue/mcp_repro_b_flattened.tscn"

    # Write the editor-produced reference file as-is (uid intact — the save
    # must preserve it, not replace or strip it).
    target.write_text(src_text)

    is_err, _ = scene_action(server, "set_prop '.' mass=2.5",
                             action="set_prop", scene_path=res_target,
                             node_path=".", property="mass", value=2.5)

    after = target.read_text()
    print("  file after MCP set_prop on the inherited root:")
    dump(after)

    b_ok = True
    if is_err:
        print("  -> server returned an explicit error (acceptable: no flattening)")
        return b_ok

    if "instance=ExtResource" not in after:
        print("  -> FAIL: the instance= reference is GONE — the base scene was")
        print("     inlined into this file (bug B).")
        b_ok = False
    else:
        print("  -> instance= reference survived the save (bug B fixed)")

    if "mass = 2.5" not in after:
        print("  -> FAIL: the mass=2.5 edit did not persist as an override")
        b_ok = False

    # Anti-flatten: base nodes must not be inlined into this file.
    if 'type="RigidBody3D"' in after or "SphereMesh" in after:
        print("  -> FAIL: base-scene content was inlined (bug B)")
        b_ok = False

    if f'uid="{BASE_FILE_UID}"' not in after:
        print(f"  -> FAIL: ext_resource uid {BASE_FILE_UID} missing after save")
        b_ok = False
    else:
        print("  -> ext_resource uid preserved")

    m = re.search(r'\[gd_scene [^\]]*uid="([^"]+)"\]', after)
    if not m:
        print("  -> FAIL: gd_scene header lost its uid= attribute")
        b_ok = False
    elif m.group(1) != NEW_INHERITED_BASE_FILE_UID:
        print(f"  -> FAIL: gd_scene header uid was regenerated: expected "
              f"{NEW_INHERITED_BASE_FILE_UID}, got {m.group(1)}")
        b_ok = False
    else:
        print("  -> gd_scene header uid preserved (not regenerated)")

    # Idempotency: a second save must preserve the same header uid, keep the
    # instance= reference, and leave exactly one override behind.
    is_err, _ = scene_action(server, "reload + re-set '.' mass=2.5",
                             action="set_prop", scene_path=res_target,
                             node_path=".", property="mass", value=2.5)
    after2 = target.read_text()
    if is_err:
        print("  -> FAIL: saved inherited file did not reload")
        b_ok = False
    elif "instance=ExtResource" not in after2:
        print("  -> FAIL: instance= reference lost on the second save")
        b_ok = False
    elif after2.count("mass = 2.5") != 1:
        print(f"  -> FAIL: expected exactly one 'mass = 2.5' override after reload, "
              f"found {after2.count('mass = 2.5')}")
        b_ok = False
    else:
        m2 = re.search(r'\[gd_scene [^\]]*uid="([^"]+)"\]', after2)
        if not m2 or m2.group(1) != NEW_INHERITED_BASE_FILE_UID:
            print(f"  -> FAIL: gd_scene header uid changed on the second save: "
                  f"{m2.group(1) if m2 else 'missing'}")
            b_ok = False
        else:
            print("  -> second save idempotent: instance= kept, one override, "
                  "header uid stable")

    return b_ok


def check_composition(server, issue_dir):
    """Composition smoke: plain root + child instance, mutating file-owned nodes."""
    print("\n=== Check comp: composition-style round-trip ===")
    target = issue_dir / "mcp_comp_roundtrip.tscn"
    res_target = "res://issue/mcp_comp_roundtrip.tscn"

    is_err, _ = scene_action(server, "create RigidBody3D root",
                             action="create", scene_path=res_target,
                             node_type="RigidBody3D", node_name="CompRoot")
    if is_err:
        raise RuntimeError("create failed — cannot continue composition check")

    is_err, _ = scene_action(server, "instance Base_file.tscn under '.'",
                             action="instance", scene_path=res_target,
                             node_path=".",
                             instance_path="res://issue/Base_file.tscn")
    if is_err:
        raise RuntimeError("instance failed — cannot continue composition check")

    # Mutate a FILE-OWNED node only (the plain root itself).
    is_err, _ = scene_action(server, "set_prop '.' mass=7.5",
                             action="set_prop", scene_path=res_target,
                             node_path=".", property="mass", value=7.5)

    after = target.read_text()
    print("  file after set_prop on the plain root:")
    dump(after)

    comp_ok = True
    if is_err:
        print("  -> FAIL: mutating a file-owned node errored")
        comp_ok = False
    elif "mass = 7.5" not in after:
        print("  -> FAIL: file-owned edit did not persist")
        comp_ok = False
    else:
        print("  -> file-owned edit persisted")

    if "instance=ExtResource" not in after:
        print("  -> FAIL: child instance entry lost")
        comp_ok = False
    elif node_entry_props(after, "BaseFile", require_instance=True):
        print("  -> FAIL: child instance entry carries pinned properties")
        comp_ok = False
    else:
        print("  -> child instance entry clean")

    if f'uid="{BASE_FILE_UID}"' not in after:
        print(f"  -> FAIL: ext_resource uid {BASE_FILE_UID} missing after save")
        comp_ok = False

    # Reload verification: the next call loads the saved file; if it is
    # corrupt or unparseable this errors out. Setting the same value again
    # must leave exactly one override behind.
    is_err, _ = scene_action(server, "reload + re-set '.' mass=7.5",
                             action="set_prop", scene_path=res_target,
                             node_path=".", property="mass", value=7.5)
    after2 = target.read_text()
    if is_err:
        print("  -> FAIL: saved file did not reload")
        comp_ok = False
    elif after2.count("mass = 7.5") != 1:
        print(f"  -> FAIL: expected exactly one 'mass = 7.5' override after reload, "
              f"found {after2.count('mass = 7.5')}")
        comp_ok = False
    else:
        print("  -> saved file reloads cleanly; override stable across round-trip")

    return comp_ok


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--binary", default=None,
                        help="redot executable (default: $REDOT_BIN or 'redot')")
    parser.add_argument("--keep-temp", action="store_true",
                        help="keep the temporary project directory for inspection")
    args = parser.parse_args()

    binary = args.binary or os.environ.get("REDOT_BIN") \
        or shutil.which("redot") or "redot"
    if not os.path.exists(binary):
        print(f"ERROR: binary not found: {binary} — pass --binary /path/to/redot")
        return 2

    # Throwaway project with the embedded ground-truth fixtures.
    project = Path(tempfile.mkdtemp(prefix="mcp_scene_action_test_"))
    try:
        (project / "issue").mkdir()
        (project / "project.godot").write_text(
            'config_version=5\n\n[application]\n\nconfig/name="MCP Scene Action Test"\n')
        (project / "issue" / "Base_file.tscn").write_text(BASE_FILE_TSCN)

        print(f"binary : {binary}")
        print(f"project: {project} (temporary)")

        try:
            server = McpServer(binary, project)
        except FileNotFoundError:
            print(f"ERROR: cannot launch '{binary}'")
            return 2

        try:
            server.start()
            a_ok, c_ok = check_a(server, project / "issue")
            b_ok = check_b(server, project / "issue")
            comp_ok = check_composition(server, project / "issue")
        except Exception as exc:
            print(f"\nINFRASTRUCTURE FAILURE: {exc}")
            if server.stderr_lines:
                print("--- server stderr (tail) ---")
                for line in server.stderr_lines[-20:]:
                    print(line)
            return 2
        finally:
            server.close()

        print("\n================ SUMMARY ================")
        print(f"Check A  (nested-instance edit persists):    "
              f"{'PASS' if a_ok else 'FAIL'}")
        print(f"Check B  (inherited root keeps instance=):   "
              f"{'PASS' if b_ok else 'FAIL'}")
        print(f"Check C  (no base properties re-pinned):     "
              f"{'PASS' if c_ok else 'FAIL'}")
        print(f"Check comp (composition round-trip):         "
              f"{'PASS' if comp_ok else 'FAIL'}")

        if a_ok and b_ok and c_ok and comp_ok:
            print("Exit 0: all checks passed — no regression.")
            return 0
        print("Exit 1: at least one check failed (regression).")
        return 1
    finally:
        if args.keep_temp:
            print(f"\nTemporary project kept at: {project}")
        else:
            shutil.rmtree(project, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())