"""Run with path to the processor test binary and an isolated DB5035_AGENT_DIR."""
from contextlib import contextmanager
import json
import os
from pathlib import Path
import subprocess
import sys
import time
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import db5035_agent as client


@contextmanager
def host():
    process = subprocess.Popen([sys.argv[1], "--agent-host"], stdin=subprocess.PIPE,
                               stdout=subprocess.PIPE, text=True)
    try:
        ready = process.stdout.readline().strip()
        assert ready.startswith("ready "), ready
        yield process, ready.split()[1]
    finally:
        if process.poll() is None:
            process.communicate("quit\n", timeout=6)
            assert process.returncode == 0


def send(proc, command):
    proc.stdin.write(command + "\n")
    proc.stdin.flush()
    assert proc.stdout.readline().strip() == "done"


def verify_guide():
    with patch.object(client, "folder", side_effect=AssertionError("discovery")), \
            patch.object(client.socket, "socket", side_effect=AssertionError("connection")):
        result = client.execute(["guide"])
    guide = result["guide"]
    assert result["status"] == "ok" and guide["type"] == "static_plugin_guide"
    assert not guide["guide_requires_agent_read"] and guide["live_data_requires_agent_read"]
    assert guide["access"]["id"] == "agentRead" and guide["access"]["parameter"] == "Agent Read"
    assert (guide["access"]["off"], guide["access"]["on"]) == (0, 1)
    assert guide["history_graph"]["format"] == "block_peaks_not_image"
    assert guide["capabilities"]["when_off"] and guide["capabilities"]["when_on"]
    assert guide["after_edit"]["replay_same_range"] and "history INSTANCE CAPTURE" in guide["commands"]
    assert "current" not in result and "rows" not in result and "instance" not in result
    raw = subprocess.check_output([sys.executable, client.__file__, "guide"]).decode("utf-8")
    assert guide["start_here"] in raw and json.loads(raw) == result
    print("PASS: offline guide without discovery, host, or socket")
    return guide


def run():
    assert Path(os.environ["DB5035_AGENT_DIR"]).is_absolute()
    guide = verify_guide()
    assert client.execute(["list"]) == {"status": "no_instances", "instances": [], "guide": guide}
    with host() as (a, first), host() as (b, second):
        def call(op, *rest, who=first, status="ok"):
            result = client.execute([op, who[:8], *map(str, rest)])
            assert result["status"] == status, (op, result.get("status"), status)
            return result

        result = json.loads(subprocess.check_output([sys.executable, client.__file__, "list"]))
        assert {i["instance"] for i in result["instances"]} == {first, second}, result
        # Access and capture are separate: neither startup nor a settings
        # query should arm history, even across playback with the switch on.
        assert "capture" not in call("inspect")
        send(a, "feed")
        info = call("inspect")
        assert "capture" not in info
        assert info["guide"]["replay_same_range"] and not info["guide"]["settings_require_playback"]
        assert info["guide"]["compare_audio_requires_new_capture"]
        current = info["current"]
        assert set(guide["parameter_ids"]) == set(current) - {"match", "sidechain"}
        assert current["agentRead"]["normalized"] == 1
        assert current["match"] == {"status": "disabled"} and current["threshold"]["value"] == -25
        call("capture", 10001, status="invalid_duration")
        cap = call("capture", 3000, status="armed")["capture"]
        call("capture", 1, status="busy")
        call("read", cap, who=second, status="unknown_capture")
        empty = call("read", cap, status="no_data")
        assert empty["rows"] == [] and empty["next_step"]
        send(a, "feed")
        live = call("read", cap)
        assert live["kind"] == "realtime" and live["valid_blocks"] == 60
        assert live["rows"][0][:6] == [0, 256, 48000, 2, 0, None], live["rows"][0]
        assert max(row[8] for row in live["rows"]) > 0
        assert len(call("read", cap, 32)["rows"]) == 28
        call("history", cap, status="still_collecting")
        call("read", cap, 61, status="invalid_offset")
        frozen = call("freeze", cap)
        send(a, "feed")
        assert frozen == call("read", cap) and frozen["kind"] == "frozen"
        assert len(call("history", cap)["rows"]) == 60
        assert call("inspect")["capture_review"]["changed_parameters"] == []
        send(a, "edit")
        edited = call("inspect")
        assert edited["current"]["threshold"]["value"] == -12
        assert edited["capture_review"]["kind"] == "frozen"
        assert edited["capture_review"]["changed_parameters"] == ["threshold"]
        assert frozen == call("read", cap) and frozen["settings_at_request"]["threshold"]["value"] == -25
        call("release", cap, status="released")
        call("read", cap, status="unknown_capture")
        fresh = call("capture", 3000, status="armed")["capture"]
        assert fresh != cap and call("read", fresh, status="no_data")["valid_blocks"] == 0
        send(a, "feed")
        new = call("freeze", fresh)
        assert new["valid_blocks"] == 60 and new["settings_at_request"]["threshold"]["value"] == -12
        call("release", fresh, status="released")
        print("PASS: changed threshold, unchanged frozen data, empty new window until replay")

        for cmd, reason in (("offline", "offline"), ("reset", "stream_changed")):
            cap = call("capture", 100, status="armed")["capture"]
            send(a, cmd)
            assert call("read", cap, status="no_data")["reason"] == reason
            call("release", cap, status="released")
        cap = call("capture", 100, status="armed")["capture"]
        send(a, "lufs")
        data = call("read", cap)
        assert data["valid_blocks"] == 19 and data["reason"] == "duration"
        assert data["rows"][0][5] is not None
        assert data["settings_at_request"]["match"]["status"] == "disabled"
        match = call("inspect")["current"]["match"]
        assert match["status"] == "valid" and -6 <= match["target_gain_db"] <= 20
        call("release", cap, status="released")
        send(a, "external")
        assert call("inspect")["current"]["externalSidechain"]["value"] == 1
        assert call("inspect")["current"]["sidechain"]["mode"] == "EX"
        cap = call("capture", 1, status="armed")["capture"]
        time.sleep(5.3)
        assert call("read", cap, status="no_data")["reason"] == "timeout"
        call("release", cap, status="released")
        start = time.monotonic()
        send(a, "revoke")
        print("revoke ms", round((time.monotonic() - start) * 1000, 1))
        closed = call("inspect", status="not_authorised_or_closed")
        assert closed["guide"] == guide and "current" not in closed
        cap = call("capture", 10000, who=second, status="armed")["capture"]
        b.stdin.write("stress\n")
        b.stdin.flush()
        counts = []
        for _ in range(160):
            info = client.execute(["read", second, cap])
            assert info["status"] in ("ok", "no_data"), info["status"]
            counts.append(info["valid_blocks"])
            time.sleep(0.004)
        assert b.stdout.readline().strip() == "done"
        assert counts == sorted(counts) and any(0 < n < 500 for n in counts)
        assert call("read", cap, who=second)["valid_blocks"] == 500
        print("PASS: 160 reads during 500 blocks, reference audio and GUI peaks intact")
        b.kill()  # Only our disposable test fixture. No DAW is used.
        b.wait()
        absent = client.execute(["list"])
        assert not absent["instances"] and absent["guide"] == guide
        call("inspect", who=second, status="unavailable")
    print("PASS: two local instances, readout, continuity, timeout, revocation and disconnect")


if __name__ == "__main__":
    run()
