import json
import time
import unittest
import urllib.error
import urllib.request

BASE = "http://localhost:8000"


def request(path, method="GET", body=None):
    data = json.dumps(body).encode() if body else None
    req = urllib.request.Request(BASE + path, data=data, method=method, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=5) as response:
        return response.status, json.load(response)


class LiveSystemTest(unittest.TestCase):
    def test_health_and_live_telemetry(self):
        _, health = request("/api/health")
        self.assertEqual(health, {"application": "ok", "database": "ok", "mqtt": "connected"})
        _, latest = request("/api/sensors/latest?device_id=esp32-01")
        for field in ("temperature_c", "humidity_pct", "mq2_raw", "water_raw", "ldr_raw"):
            self.assertIn(field, latest["readings"])
        self.assertIn("laser_beam_broken", latest["states"])
        if not latest["online"]:
            self.assertTrue(latest["stale"])
            self.assertFalse(latest["states"]["laser_beam_broken"])
            self.assertFalse(latest["laser"])

    def test_history_is_persisted(self):
        _, result = request("/api/sensors/history?device_id=esp32-01&limit=10")
        self.assertGreater(len(result["items"]), 0)

    def test_invalid_laser_command_is_rejected(self):
        with self.assertRaises(urllib.error.HTTPError) as caught:
            request("/api/devices/esp32-01/command", "POST", {"command": "MAX"})
        self.assertEqual(caught.exception.code, 422)
        caught.exception.close()

    def test_laser_round_trip(self):
        _, latest = request("/api/sensors/latest?device_id=esp32-01")
        if not latest["online"]:
            self.skipTest("ESP32 is currently offline, skipping hardware command round trip")
        for value in ("OFF", "ON"):
            _, created = request("/api/devices/esp32-01/command", "POST", {"command": value})
            for _ in range(10):
                time.sleep(0.5)
                _, status = request(f"/api/commands/{created['command_id']}")
                if status["status"] != "pending":
                    break
            self.assertEqual(status["status"], "applied")


if __name__ == "__main__":
    unittest.main()
