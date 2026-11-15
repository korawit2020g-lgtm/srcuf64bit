"""Prepare loose Ginza effects and deploy compatible assets with full backups.

No RCC extraction or game/source/config edits. Plain effect formats stay intact.
Unknown group versions are staged only, never used to replace live resources.
"""
import argparse
import collections
import csv
import hashlib
import io
import json
import math
import os
import re
import shutil
import stat
import struct
import tempfile
from pathlib import Path


def digest(data):
    return hashlib.sha256(data).hexdigest().upper()


def table_from_header(path):
    text = path.read_text(encoding="latin1")
    match = re.search(r"ARRAY_EGP_VAR1\s*\[256\]\s*=\s*\{([^}]+)\}", text, re.S)
    if not match:
        raise ValueError("Native EGP table not found")
    table = bytes(int(value, 16) for value in re.findall(r"0x[0-9a-fA-F]{2}\b", match[1]))
    if len(table) != 256 or len(set(table)) != 256:
        raise ValueError("Invalid native EGP permutation")
    return table, bytes(table.index(value) for value in range(256))


def header(data):
    if len(data) < 136:
        raise ValueError("Truncated effect header")
    end = data[:128].find(b"\0")
    if end < 0 or any(data[end:128]):
        raise ValueError("Invalid effect type/padding")
    name = data[:end].decode("ascii")
    if name not in ("EFF_PROPGROUP", "default"):
        raise ValueError("Unknown effect file type: " + name)
    file_id, first_field = struct.unpack_from("<II", data, 128)
    return name, file_id, first_field


def validate_group(data):
    file_type, file_id, version = header(data)
    if file_type != "EFF_PROPGROUP" or file_id > 2:
        raise ValueError("Invalid effect-group header")
    if version not in range(0x100, 0x107):
        raise ValueError("Unsupported effect-group version 0x%04X" % version)
    floats_count = 6 if version <= 0x101 else 9
    floats = struct.unpack_from("<%df" % floats_count, data, 140)
    if not all(math.isfinite(value) for value in floats):
        raise ValueError("Non-finite top-level effect bounds/position")
    bool_offset = 140 + floats_count * 4
    valid = struct.unpack_from("<I", data, bool_offset)[0]
    if valid not in (0, 1):
        raise ValueError("Invalid effect-root BOOL")
    if valid:
        root_type, property_version, size = struct.unpack_from("<III", data, bool_offset + 4)
        if root_type > 64 or size > len(data) - bool_offset - 16:
            raise ValueError("Invalid effect-root type/block boundary")
    return version


def decode_event(source, native_reference, native_inverse):
    # This one source uses a different EGP byte permutation. Recover only the
    # entries needed from the existing same effect in the destination. Require
    # a consistent, one-to-one relation across EVERY byte, not plausible floats.
    if header(source) != ("EFF_PROPGROUP", 2, 0x200) or header(native_reference) != ("EFF_PROPGROUP", 2, 0x200):
        raise ValueError("Unexpected event EGP header")
    if len(source) != len(native_reference):
        raise ValueError("Event/reference lengths differ")
    plain = native_reference[:136] + native_reference[136:].translate(native_inverse)
    compatible = plain[:132] + struct.pack("<I", 0x106) + plain[136:]
    validate_group(compatible)
    encode, decode = {}, {}
    for original, encrypted in zip(plain[136:], source[136:]):
        if (original in encode and encode[original] != encrypted) or (encrypted in decode and decode[encrypted] != original):
            raise ValueError("Event known-pair permutation conflicts")
        encode[original], decode[encrypted] = encrypted, original
    payload = bytes(decode[value] for value in source[136:])
    if payload != plain[136:] or bytes(encode[value] for value in payload) != source[136:]:
        raise ValueError("Event full-byte round-trip mismatch")
    return source[:132] + struct.pack("<I", 0x106) + payload, len(encode)


def existing_action(destination, data):
    if not destination.exists():
        return "create", ""
    if not destination.is_file():
        raise ValueError("Destination is not a file")
    before = destination.read_bytes()
    return ("keep-identical" if before == data else "replace-with-backup"), digest(before)


def write_new(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("xb") as stream:
        stream.write(data)
    if path.read_bytes() != data:
        raise ValueError("Read-back mismatch")


def export_csv(path, rows):
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
    writer.writeheader()
    writer.writerows(rows)
    path.write_bytes(stream.getvalue().encode("utf-8-sig"))


def run(source_root, destination_root, stage_root, audit_root, bytecrypt_header):
    source_root, destination_root = source_root.resolve(strict=True), destination_root.resolve(strict=True)
    stage_root, audit_root = stage_root.resolve(), audit_root.resolve()
    if str(source_root).lower() != r"C:\RAN GINZA EP1\Data\Effect".lower() or str(destination_root).lower() != r"F:\Ran Refresh\Refresh Ran 150\Data\Effect".lower():
        raise ValueError("Source/destination must be the user-specified Effect folders")
    for output in (stage_root, audit_root):
        if output.exists() or output in source_root.parents or output in destination_root.parents or source_root in output.parents or destination_root in output.parents:
            raise ValueError("Output must be new and separate from both asset directories")
    if stage_root == audit_root or stage_root in audit_root.parents or audit_root in stage_root.parents:
        raise ValueError("Staging and backup directories must be separate")
    native_encode, native_inverse = table_from_header(bytecrypt_header)
    plan, skipped, event_reference = [], [], None
    for source in sorted(source_root.rglob("*")):
        if not source.is_file():
            continue
        relative = source.relative_to(source_root)
        if source.suffix.lower() not in (".egp", ".effskin", ".effskin_a", ""):
            skipped.append({"Relative": str(relative), "Reason": "metadata-or-backup-not-an-asset"})
            continue
        raw = source.read_bytes()
        file_type, file_id, field = header(raw)
        data, mode, supported, detail = raw, "already-readable-no-outer-cipher", True, ""
        if file_type == "EFF_PROPGROUP":
            if field == 0x200:
                if source.name.lower() != "event_16th_hw_hand.egp":
                    raise ValueError("Unverified encoded EGP: " + str(source))
                reference_path = destination_root / source.name
                reference = reference_path.read_bytes()
                data, entries = decode_event(raw, reference, native_inverse)
                mode = "Ginza-EGP-body-decoded-to-plain-0x0106"
                detail = "known-pair-bijection-%d-entries-full-byte-roundtrip" % entries
                event_reference = {"Path": str(reference_path), "SHA256": digest(reference), "KnownByteMappings": entries}
            elif field == 0x107:
                supported, detail = False, "0x0107-reader-not-supported-preserved-in-staging-only"
            else:
                validate_group(data)
        else:
            if source.suffix.lower() not in (".effskin", ".effskin_a") or file_id != 0:
                raise ValueError("Unexpected character-effect header")
            # First field is a character-effect type/list field, not an EGP
            # version. Do not decode/downgrade it using the EGP format.
            detail = "native-character-effect-header-only; body-preserved"
        destination = destination_root / relative
        action, old_hash = existing_action(destination, data) if supported else ("skip-unsupported-version", "")
        plan.append({"source": source, "relative": relative, "destination": destination, "raw_hash": digest(raw), "data": data,
                     "mode": mode, "supported": supported, "detail": detail, "action": action, "before_hash": old_hash, "file_type": file_type, "first_field": field})
    if not plan:
        raise ValueError("No effect assets found")
    print("Preflight: %d assets; %d unsupported versions kept out of live deployment." % (len(plan), sum(not item["supported"] for item in plan)), flush=True)
    stage_root.mkdir(parents=True, exist_ok=False)
    for item in plan:
        staged = stage_root / "Data" / "Effect" / item["relative"]
        write_new(staged, item["data"])
        item["staged"] = staged
    audit_root.mkdir(parents=True, exist_ok=False)
    rows = [{"Source": str(item["source"]), "RelativePath": str(item["relative"]), "Staged": str(item["staged"]), "Destination": str(item["destination"]),
             "Mode": item["mode"], "FileType": item["file_type"], "FirstField": hex(item["first_field"]), "Detail": item["detail"], "Action": item["action"],
             "SourceSHA256": item["raw_hash"], "StagedSHA256": digest(item["data"]), "BeforeSHA256": item["before_hash"], "Backup": "", "Status": "planned"} for item in plan]
    manifest_path = audit_root / "deployment-manifest.csv"
    export_csv(manifest_path, rows)
    archives = {str(path): digest(path.read_bytes()) for path in destination_root.rglob("*.rcc")}
    for item, row in zip(plan, rows):
        if item["action"] != "replace-with-backup":
            continue
        if digest(item["destination"].read_bytes()) != item["before_hash"]:
            raise ValueError("Target changed before backup")
        backup = audit_root / "OriginalFiles" / "Data" / "Effect" / item["relative"]
        backup.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(item["destination"], backup)
        if digest(backup.read_bytes()) != item["before_hash"]:
            raise ValueError("Backup hash mismatch")
        row["Backup"] = str(backup)
    export_csv(manifest_path, rows)
    print("Staged %d assets; backups complete for %d differing targets." % (len(plan), sum(bool(row["Backup"]) for row in rows)), flush=True)
    for index, (item, row) in enumerate(zip(plan, rows)):
        if digest(item["source"].read_bytes()) != item["raw_hash"]:
            raise ValueError("Source changed before deployment")
        if not item["supported"]:
            row["Status"] = "not-deployed-unsupported-version"
            continue
        current_hash = digest(item["destination"].read_bytes()) if item["destination"].exists() else ""
        if current_hash != item["before_hash"]:
            raise ValueError("Destination changed after planning")
        if item["action"] != "keep-identical":
            item["destination"].parent.mkdir(parents=True, exist_ok=True)
            fd, name = tempfile.mkstemp(prefix=".codex-ginza-effect-", suffix=".tmp", dir=item["destination"].parent)
            temporary = Path(name)
            old_mode = item["destination"].stat().st_mode if item["destination"].exists() else None
            try:
                with os.fdopen(fd, "wb") as stream:
                    stream.write(item["data"])
                if old_mode is not None:
                    os.chmod(item["destination"], old_mode | stat.S_IWRITE)
                os.replace(temporary, item["destination"])
            finally:
                if temporary.exists():
                    temporary.unlink()  # Only this explicitly-created temporary file.
                if old_mode is not None:
                    os.chmod(item["destination"], old_mode)
        if digest(item["destination"].read_bytes()) != row["StagedSHA256"]:
            raise ValueError("Deployed hash mismatch")
        row["Status"] = "verified"
        if index % 500 == 0:
            export_csv(manifest_path, rows)
            print("Validated deployment progress: %d/%d" % (index + 1, len(plan)), flush=True)
    for item in plan:
        if digest(item["source"].read_bytes()) != item["raw_hash"]:
            raise ValueError("Original source changed")
    for path, sha in archives.items():
        if digest(Path(path).read_bytes()) != sha:
            raise ValueError("Existing RCC changed")
    export_csv(manifest_path, rows)
    counts = collections.Counter(row["Action"] for row in rows)
    report = {"SourceRoot": str(source_root), "DestinationRoot": str(destination_root), "StageRoot": str(stage_root), "BackupRoot": str(audit_root),
              "PreparedAssets": len(plan), "DecodedEGP": sum(item["mode"].startswith("Ginza-EGP") for item in plan), "Actions": dict(counts),
              "VerifiedDeployed": sum(row["Status"] == "verified" for row in rows), "OriginalSourcesUnchanged": True, "ArchivesUnchanged": archives,
              "EventReference": event_reference, "SkippedMetadata": skipped, "EditorOrGameRendered": False,
              "Validation": "EGP header, supported group prefix/root-block bounds, event full-byte cipher round-trip, and file hashes. Character-effect headers only; bodies preserved.",
              "Limitations": ["Five EGP 0x0107 files staged but not deployed; no version-downgrade guessing.", "Textures/models/sounds referenced by effects were not copied or rendered.",
                              "No source-game deletion, config/executable/source/database edit or RCC extraction.", "Existing targets replaced only after verified backups."], "Files": rows}
    (audit_root / "report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    (stage_root / "report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print(json.dumps({key: report[key] for key in ("PreparedAssets", "DecodedEGP", "Actions", "VerifiedDeployed", "OriginalSourcesUnchanged")}), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--destination", required=True, type=Path)
    parser.add_argument("--stage", required=True, type=Path)
    parser.add_argument("--backup", required=True, type=Path)
    parser.add_argument("--bytecrypt-header", required=True, type=Path)
    args = parser.parse_args()
    run(args.source, args.destination, args.stage, args.backup, args.bytecrypt_header)
