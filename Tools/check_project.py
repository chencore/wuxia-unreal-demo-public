#!/usr/bin/env python3
"""Source/asset consistency checks; this is not an Unreal compilation test."""
import ast
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def main():
    descriptor = json.loads((ROOT / "WuxiaDemo.uproject").read_text())
    assert descriptor["Modules"][0]["Name"] == "WuxiaDemo"
    manifest = json.loads((ROOT / "Content/Data/courtyard.json").read_text())
    names = {asset["name"] for asset in manifest["assets"]}
    assert len(names) == len(manifest["assets"]), "duplicate asset names"
    for asset in manifest["assets"]:
        path = ROOT / asset["fbx"]
        assert path.is_file() and path.stat().st_size > 100, f"Missing/empty FBX: {path}"
    for placement in manifest["placements"]:
        assert placement["asset"] in names
        assert all(len(placement[key]) == 3 for key in ("location", "rotation", "scale"))
        assert all(value > 0 for value in placement["scale"])
    referenced = set()
    sources = list((ROOT / "Source/WuxiaDemo").rglob("*.h")) + list((ROOT / "Source/WuxiaDemo").rglob("*.cpp"))
    for path in sources:
        source = path.read_text()
        referenced.update(re.findall(r"/Game/Wuxia/Environment/(SM_\w+)\.", source))
        includes = re.findall(r'^#include "([^"]+)"', source, re.M)
        generated = [include for include in includes if include.endswith(".generated.h")]
        if generated:
            assert includes[-1] == generated[0], f"generated include must be last in {path}"
        for include in includes:
            if include.startswith(("Combat/", "Characters/", "Core/", "Trial/", "AI/", "UI/", "Market/")):
                assert (ROOT / "Source/WuxiaDemo" / include).is_file(), f"Broken local include: {include}"
    assert referenced <= names, f"Unmapped runtime mesh references: {referenced - names}"
    scripts = list((ROOT / "Tools").rglob("*.py"))
    for script in scripts:
        ast.parse(script.read_text(), str(script))
    print(f"PASS: {len(sources)} C++ source files, {len(names)} FBXs, {len(manifest['placements'])} placements, {len(scripts)} Python scripts")
    print("Scope: consistency and Python syntax only; Unreal build/PIE/navigation are not tested.")


if __name__ == "__main__":
    main()
