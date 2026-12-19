"""Read local DB-5035 instances authorised in HELP. Python 3, no dependencies.
  db5035_agent.py guide  (offline, even with Agent Read OFF)
  db5035_agent.py list
  db5035_agent.py inspect INSTANCE
  db5035_agent.py capture INSTANCE MILLISECONDS
  db5035_agent.py read INSTANCE CAPTURE [BLOCK_OFFSET]
  db5035_agent.py freeze INSTANCE CAPTURE
  db5035_agent.py history INSTANCE CAPTURE
  db5035_agent.py release INSTANCE CAPTURE

Each read returns up to 32 blocks. History reads the entire frozen capture
without releasing it. The first column is capture-relative, not
project time. Freeze before comparing pages; stream positions can be unknown.
Permission is never persisted in a preset. No parameter writes, no raw audio.
"""
import json
import os
from pathlib import Path
import re
import socket
import sys


def guide():
    """Static resources only. Never discover instances or contact a host here."""
    base = Path(__file__).resolve().parent
    for root in (base, base / "DB-5035 Qing Compressor.vst3" / "Contents" / "Resources"):
        try:
            return json.loads((root / "agent-guide.json").read_text(encoding="utf-8-sig"))
        except (OSError, ValueError):
            continue
    # A user may have copied only the client out of the plug-in bundle.
    return {"type": "static_plugin_guide", "guide_requires_agent_read": False,
            "live_data_requires_agent_read": True, "read_only": True,
            "access": {"parameter": "Agent Read", "id": "agentRead", "off": 0, "on": 1,
                       "manual": "Help > AGENT READ"},
            "next_step": "See Contents/Resources/agent-guide.json. With permission enable Agent Read in the host, "
                         "list, then inspect INSTANCE. After edits start a new capture before replaying the same bars."}


def offline(status, **extra):
    return {"status": status, **extra, "guide": guide()}


def folder():
    override = Path(os.environ.get("DB5035_AGENT_DIR", ""))
    if override.is_absolute():
        return override / "DB5035-Agent"
    root = Path(os.environ["APPDATA"]) if os.name == "nt" else (
        Path.home() / ("Library" if sys.platform == "darwin" else ".config"))
    return root / "Qing Audio" / "DB5035" / "Agent"


def query(path, command):
    try:
        cfg = json.loads(path.read_text(encoding="utf-8-sig"))
        if (cfg["instance"] != path.stem or not re.fullmatch("[0-9a-f]{64}", cfg["token"])
                or not 0 < cfg["port"] <= 65535):
            raise ValueError
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.settimeout(0.6)
            s.connect(("127.0.0.1", cfg["port"]))
            s.send((cfg["token"] + " " + command).encode("ascii"))
            reply = json.loads(s.recv(8192))
        if (reply["source"] != "DB-5035" or reply["instance"] != path.stem
                or reply["interface_version"] != 1):
            raise ValueError
        return reply
    except (OSError, ValueError, TypeError, KeyError, OverflowError):
        return offline("unavailable")


def execute(args):
    if args == ["guide"]:
        return offline("ok")
    if not args:
        return offline("invalid_arguments")
    paths = [p for p in folder().glob("*.json") if re.fullmatch("[0-9a-f]{32}", p.stem)]
    if args == ["list"]:
        instances = []
        for path in paths:
            info = query(path, "inspect")
            if info["status"] == "ok":
                instances.append({"instance": info["instance"], "version": info["version"]})
        if not instances:
            return offline("no_instances", instances=[])
        return {"status": "ok", "instances": instances,
                "next_step": "Match the ID in Help, then inspect INSTANCE. Run guide for offline instructions."}
    if len(args) < 2 or not re.fullmatch("[0-9a-f]{8,32}", args[1]):
        return {"status": "invalid_instance"}
    matches = [p for p in paths if p.stem.startswith(args[1])]
    if len(matches) != 1:
        return offline("ambiguous" if matches else "not_authorised_or_closed")
    op, rest = args[0], args[2:]
    if op == "read" and len(rest) == 1:
        rest.append("0")
    if op not in ("inspect", "capture", "read", "freeze", "history", "release"):
        return {"status": "invalid_operation"}
    if len(rest) != {"inspect": 0, "read": 2}.get(op, 1):
        return {"status": "invalid_arguments"}
    if op in ("read", "freeze", "history", "release") and not re.fullmatch("[0-9a-f]{32}", rest[0]):
        return {"status": "invalid_capture"}
    if op in ("capture", "read") and not re.fullmatch("[0-9]{1,5}", rest[-1]):
        return {"status": "invalid_number"}
    if op != "history":
        return query(matches[0], " ".join([op] + rest))
    result = query(matches[0], "read " + rest[0] + " 0")
    if result["status"] != "ok":
        return result
    if result["kind"] != "frozen":
        return {"status": "still_collecting"}
    total = result["valid_blocks"]
    if not 0 < total <= 8192:
        return {"status": "invalid_history"}
    while len(result["rows"]) < total:
        offset = len(result["rows"])
        page = query(matches[0], "read " + rest[0] + " " + str(offset))
        if (page.get("status") != "ok" or page.get("capture") != rest[0]
                or page.get("offset") != offset or page.get("valid_blocks") != total
                or not page.get("rows") or len(page["rows"]) > total - offset):
            return {"status": "incomplete_history", "offset": offset}
        result["rows"].extend(page["rows"])
    return result


if __name__ == "__main__":
    if sys.argv[1:] in (["--help"], ["-h"]):
        print(__doc__)
    else:
        result = execute(sys.argv[1:])
        # Keep guide text legible to agents that read command output directly.
        # Use UTF-8 even when a Windows host redirects stdout to a pipe.
        text = json.dumps(result, ensure_ascii=False, allow_nan=False,
                          indent=2 if sys.argv[1:] == ["guide"] else None)
        sys.stdout.buffer.write((text + "\n").encode("utf-8"))
