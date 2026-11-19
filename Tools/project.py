#!/usr/bin/env python3
"""Local development entry point. Does not install or download dependencies."""
import argparse
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "WuxiaDemo.uproject"


def engine_paths(root):
    system = platform.system()
    if system == "Darwin":
        return root / "Engine/Build/BatchFiles/Mac/Build.sh", root / "Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor", "Mac"
    if system == "Windows":
        return root / "Engine/Build/BatchFiles/Build.bat", root / "Engine/Binaries/Win64/UnrealEditor.exe", "Win64"
    return root / "Engine/Build/BatchFiles/Linux/Build.sh", root / "Engine/Binaries/Linux/UnrealEditor", "Linux"


def find_engine(explicit):
    candidates = []
    if explicit:
        candidates.append(Path(explicit).expanduser())
    elif os.environ.get("UE_ROOT"):
        candidates.append(Path(os.environ["UE_ROOT"]).expanduser())
    else:
        candidates += [Path("/Users/Shared/Epic Games/UE_5.8"), Path("/Applications/UE_5.8")]
        if platform.system() == "Windows":
            candidates.append(Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Epic Games/UE_5.8")
    for candidate in candidates:
        build, editor, target = engine_paths(candidate)
        if build.is_file() and editor.is_file():
            return candidate.resolve()
    return None


def run(command):
    print("Running:", subprocess.list2cmdline([str(v) for v in command]), flush=True)
    subprocess.run([str(v) for v in command], cwd=ROOT, check=True)


def tests(sanitize=False):
    compiler = shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise RuntimeError("C++ compiler missing. Install Xcode command line tools or clang/g++.")
    with tempfile.TemporaryDirectory(prefix="wuxia-tests-") as temp:
        executable = Path(temp) / ("combat_rules.exe" if os.name == "nt" else "combat_rules")
        cmd = [compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", ROOT / "Source/WuxiaDemo",
               ROOT / "Tests/combat_rules_test.cpp", "-o", executable]
        if sanitize:
            cmd.insert(1, "-fsanitize=address,undefined")
        run(cmd)
        run([executable])
    run([sys.executable, ROOT / "Tools/check_project.py"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["doctor", "test", "build", "setup", "open", "engine-tests"])
    parser.add_argument("--engine", help="UE installation root, containing Engine/")
    parser.add_argument("--sanitize", action="store_true", help="Address/undefined behavior sanitizers for portable tests")
    args = parser.parse_args()
    engine = find_engine(args.engine)
    if args.command == "doctor":
        report = {"project": str(PROJECT), "engine": str(engine) if engine else None,
                  "engine_compile_verified": False, "blender": str(Path("/Applications/Blender.app")) if Path("/Applications/Blender.app").exists() else shutil.which("blender"),
                  "free_gib": round(shutil.disk_usage(ROOT).free / 1024**3, 1)}
        print(json.dumps(report, indent=2))
        if not engine:
            print("Unreal not found. Source and Blender assets can be inspected; build/PIE require Unreal and its toolchain.")
        return 0 if engine else 2
    if args.command == "test":
        tests(args.sanitize)
        return 0
    if not engine:
        raise RuntimeError("Unreal installation missing. Pass --engine /path/to/UE_5.8 or set UE_ROOT. No downloads were attempted.")
    build, editor, target = engine_paths(engine)
    if args.command in ["build", "setup", "engine-tests"]:
        cmd = [build, "WuxiaDemoEditor", target, "Development", "-Project=" + str(PROJECT), "-WaitMutex"]
        if os.name == "nt":
            cmd = ["cmd", "/c"] + cmd
        run(cmd)
        if args.command == "build":
            return 0
    if args.command == "setup":
        # Use the full editor: map/actor subsystems are unavailable in Python commandlets.
        command = [editor, PROJECT, "/Engine/Maps/Entry", "-ExecutePythonScript=" + str(ROOT / "Tools/Unreal/bootstrap.py"), "-NoSplash"]
        subprocess.Popen([str(v) for v in command], cwd=ROOT)
        print("Editor launched. Wait for WUXIA_SETUP_OK in Output Log, then press Play. Setup report: Docs/unreal-setup-report.json")
    elif args.command == "engine-tests":
        run([editor, PROJECT, "-unattended", "-NullRHI", "-ExecCmds=Automation RunTests Wuxia", "-TestExit=Automation Test Queue Empty",
             "-ReportExportPath=" + str(ROOT / "Saved/Automation")])
    else:
        if not (ROOT / "Content/Wuxia/Maps/L_BambooCourtyard.umap").is_file():
            raise RuntimeError("Map is not generated yet. Run Tools/project.py setup first.")
        subprocess.Popen([str(editor), str(PROJECT)], cwd=ROOT)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (RuntimeError, subprocess.CalledProcessError) as exc:
        print("ERROR:", exc, file=sys.stderr)
        sys.exit(1)
