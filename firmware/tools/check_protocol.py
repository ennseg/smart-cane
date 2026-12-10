"""Build and run host checks against the firmware's actual parser and packet builder."""

import json
import os
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
libs = Path(
    os.environ.get("CANE_TEST_LIBS", root / ".pio" / "libdeps" / "esp32doit-devkit-v1")
)
gps = libs / "TinyGPSPlus" / "src"
json_lib = libs / "ArduinoJson" / "src"
if not gps.is_dir() or not json_lib.is_dir():
    raise SystemExit(
        "Run pio run in firmware first to install TinyGPSPlus and ArduinoJson."
    )
with tempfile.TemporaryDirectory(prefix="cane-host-") as temp:
    range_test = Path(temp) / "range-battery-test"
    subprocess.run(
        [
            os.environ.get("CXX", "g++"),
            "-std=c++11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-I" + str(root / "src"),
            str(root / "test" / "host" / "range_battery_test.cpp"),
            "-o",
            str(range_test),
        ],
        check=True,
    )
    subprocess.run([str(range_test)], check=True)
    startup_test = Path(temp) / "range-startup-test"
    subprocess.run(
        [
            os.environ.get("CXX", "g++"),
            "-std=c++11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-I" + str(root / "test" / "host" / "range_stubs"),
            "-I" + str(root / "include"),
            "-I" + str(root / "src"),
            str(root / "test" / "host" / "range_startup_test.cpp"),
            "-o",
            str(startup_test),
        ],
        check=True,
    )
    subprocess.run([str(startup_test)], check=True)
    executable = Path(temp) / "protocol-test"
    subprocess.run(
        [
            os.environ.get("CXX", "g++"),
            "-std=c++17",
            "-Wall",
            "-Wextra",
            "-DARDUINO=10819",
            "-DARDUINOJSON_ENABLE_ARDUINO_STRING=0",
            "-DARDUINOJSON_ENABLE_ARDUINO_STREAM=0",
            "-DARDUINOJSON_ENABLE_ARDUINO_PRINT=0",
            "-DARDUINOJSON_ENABLE_PROGMEM=0",
            "-I" + str(root / "test" / "host"),
            "-I" + str(root / "src"),
            "-I" + str(gps),
            "-I" + str(json_lib),
            str(root / "test" / "host" / "protocol_test.cpp"),
            str(gps / "TinyGPS++.cpp"),
            "-o",
            str(executable),
        ],
        check=True,
    )
    result = subprocess.run(
        [str(executable)], check=True, text=True, capture_output=True
    )
    packets = [json.loads(line) for line in result.stdout.splitlines()]
    assert len(packets) == 4
    assert packets[0]["fix"] and not packets[1]["fix"]
    assert packets[2]["type"] == "sos" and packets[2]["buffered"]
    assert packets[3]["bat_pct"] == 45
    print(result.stderr.strip())
    # Use the real server schema when launched in its Python environment.
    server = root.parent / "server"
    import sys

    sys.path.insert(0, str(server))
    try:
        from cane_server.api.schemas import TelemetryPacket
    except ImportError:
        print("Server-schema check skipped: install server requirements to enable it.")
    else:
        for packet in packets:
            TelemetryPacket.model_validate(packet)
        print("All 4 packets (including battery) are accepted by the existing server schema.")
