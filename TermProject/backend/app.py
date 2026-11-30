import json
import os
import threading
import uuid
from contextlib import asynccontextmanager
from datetime import datetime, timedelta, timezone
from pathlib import Path

import paho.mqtt.client as mqtt
from fastapi import FastAPI, HTTPException, Query
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import FileResponse
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel
from pymongo import ASCENDING, DESCENDING, MongoClient

DEVICE_ID = "esp32-01"
ROOT_TOPIC = f"smarthome/home/{DEVICE_ID}"
MQTT_HOST = os.getenv("MQTT_HOST", "mqtt")
MQTT_PORT = int(os.getenv("MQTT_PORT", "1883"))
MQTT_USERNAME = os.getenv("MQTT_USERNAME", "smarthome")
MQTT_PASSWORD = os.getenv("MQTT_PASSWORD", "")
MONGO_URI = os.getenv("MONGO_URI", "mongodb://database:27017")
STATIC_DIR = Path(os.getenv("STATIC_DIR", "/app/static"))

mongo = MongoClient(MONGO_URI, serverSelectionTimeoutMS=2000)
db = mongo.smarthome
readings = db.sensor_readings
devices = db.device_status
events = db.event_logs
commands = db.commands
state_lock = threading.Lock()
last_states: dict[str, dict] = {}


def utc_now() -> datetime:
    return datetime.now(timezone.utc)


def iso(value: datetime | None):
    if not value:
        return None
    return (value if value.tzinfo else value.replace(tzinfo=timezone.utc)).isoformat()


def create_indexes():
    readings.create_index([("device_id", ASCENDING), ("boot_id", ASCENDING), ("seq", ASCENDING)], unique=True)
    readings.create_index([("device_id", ASCENDING), ("received_at", DESCENDING)])
    devices.create_index("device_id", unique=True)
    events.create_index("event_id", unique=True)
    events.create_index([("device_id", ASCENDING), ("received_at", DESCENDING)])
    commands.create_index("command_id", unique=True)


def record_transitions(payload: dict, received_at: datetime):
    device_id = payload.get("device_id", DEVICE_ID)
    current = payload.get("states", {})
    monitored = ("gas_warning", "flame_detected", "water_detected", "dark", "laser_beam_broken")
    with state_lock:
        previous = last_states.get(device_id, {})
        last_states[device_id] = current.copy()
    value_fields = {"gas_warning": "mq2_raw", "water_detected": "water_raw", "dark": "ldr_raw", "laser_beam_broken": "ldr_raw"}
    for name in monitored:
        if name in previous and current.get(name) != previous.get(name):
            event = {
                "event_id": str(uuid.uuid4()), "device_id": device_id, "type": name,
                "active": bool(current.get(name)), "value": payload.get("readings", {}).get(value_fields.get(name, "")),
                "received_at": received_at,
            }
            events.insert_one(event)


def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        client.subscribe([(f"{ROOT_TOPIC}/telemetry", 0), (f"{ROOT_TOPIC}/status", 1), (f"{ROOT_TOPIC}/laser/status", 1)])


def on_message(client, userdata, message):
    try:
        payload = json.loads(message.payload.decode("utf-8"))
        now = utc_now()
        is_retained = bool(message.retain)
        if message.topic.endswith("/telemetry"):
            document = {**payload, "device_id": payload.get("device_id", DEVICE_ID), "received_at": now}
            try:
                readings.insert_one(document)
            except Exception as error:
                if "duplicate key" not in str(error).lower():
                    raise
            record_transitions(payload, now)
            devices.update_one({"device_id": document["device_id"]}, {"$set": {"online": True, "last_seen": now, "last_telemetry_at": now, "latest_sample": payload, "laser": payload.get("laser")}}, upsert=True)
        elif message.topic.endswith("/laser/status"):
            update_data = {"laser": payload.get("laser")}
            if not is_retained:
                update_data["last_seen"] = now
            devices.update_one({"device_id": payload.get("device_id", DEVICE_ID)}, {"$set": update_data}, upsert=True)
            if payload.get("command_id") and not is_retained:
                commands.update_one({"command_id": payload["command_id"]}, {"$set": {"status": payload.get("result", "applied"), "ack_at": now}})
        elif message.topic.endswith("/status"):
            online = payload.get("online", False)
            update_data = {"online": online, "boot_id": payload.get("boot_id")}
            if not is_retained:
                update_data["last_seen"] = now
            elif not online:
                update_data["online"] = False
            devices.update_one({"device_id": payload.get("device_id", DEVICE_ID)}, {"$set": update_data}, upsert=True)
    except Exception as error:
        print(f"MQTT message error: {error}", flush=True)


mqtt_client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="smarthome-application")
if MQTT_USERNAME:
    mqtt_client.username_pw_set(MQTT_USERNAME, MQTT_PASSWORD)
mqtt_client.on_connect = on_connect
mqtt_client.on_message = on_message


@asynccontextmanager
async def lifespan(app: FastAPI):
    create_indexes()
    mqtt_client.connect_async(MQTT_HOST, MQTT_PORT, keepalive=30)
    mqtt_client.loop_start()
    yield
    mqtt_client.loop_stop()
    mqtt_client.disconnect()


app = FastAPI(title="Smart Home API", version="1.0.0", lifespan=lifespan)
app.add_middleware(CORSMiddleware, allow_origins=["http://localhost:5173"], allow_methods=["*"], allow_headers=["*"])


class LaserCommand(BaseModel):
    command: str


@app.get("/api/health")
def health():
    try:
        mongo.admin.command("ping")
        database_ok = True
    except Exception:
        database_ok = False
    return {"application": "ok", "database": "ok" if database_ok else "unavailable", "mqtt": "connected" if mqtt_client.is_connected() else "disconnected"}


@app.get("/api/devices")
def list_devices():
    return {"items": [serialize_device(item) for item in devices.find({}, {"_id": 0})]}


def serialize_device(item: dict):
    for field in ("last_seen", "last_telemetry_at"):
        item[field] = iso(item.get(field))
    return item


@app.get("/api/devices/{device_id}")
def get_device(device_id: str):
    item = devices.find_one({"device_id": device_id}, {"_id": 0})
    if not item:
        raise HTTPException(404, "Device not found")
    return serialize_device(item)


@app.get("/api/sensors/latest")
def latest(device_id: str = DEVICE_ID):
    item = devices.find_one({"device_id": device_id}, {"_id": 0}) or {}
    sample = item.get("latest_sample", {})
    last_telemetry_at = item.get("last_telemetry_at")
    last_seen = last_telemetry_at or item.get("last_seen")
    stale = not last_telemetry_at or utc_now() - last_telemetry_at.replace(tzinfo=timezone.utc) > timedelta(seconds=10)
    is_online = bool(item.get("online")) and not stale
    raw_states = sample.get("states", {})
    if not is_online:
        states = {k: False if isinstance(v, bool) else None for k, v in raw_states.items()}
        laser_state = False
    else:
        states = raw_states
        laser_state = item.get("laser", sample.get("laser"))
    return {"device_id": device_id, "online": is_online, "stale": stale, "last_seen": iso(last_seen), "received_at": iso(last_telemetry_at), "readings": sample.get("readings", {}), "states": states, "quality": sample.get("quality", {}), "laser": laser_state}


@app.get("/api/sensors/history")
def history(device_id: str = DEVICE_ID, metric: str | None = None, limit: int = Query(60, ge=1, le=1000)):
    projection = {"_id": 0, "received_at": 1, "readings": 1, "states": 1}
    items = list(readings.find({"device_id": device_id}, projection).sort("received_at", DESCENDING).limit(limit))
    for item in items:
        item["received_at"] = iso(item["received_at"])
        if metric:
            item["readings"] = {metric: item.get("readings", {}).get(metric)}
    return {"items": list(reversed(items))}


@app.get("/api/events")
def list_events(device_id: str = DEVICE_ID, limit: int = Query(20, ge=1, le=200)):
    items = list(events.find({"device_id": device_id}, {"_id": 0}).sort("received_at", DESCENDING).limit(limit))
    for item in items:
        item["received_at"] = iso(item["received_at"])
    return {"items": items}


@app.post("/api/devices/{device_id}/command", status_code=202)
def command(device_id: str, request: LaserCommand):
    value = request.command.upper()
    if value not in {"ON", "OFF"}:
        raise HTTPException(422, "command must be ON or OFF")
    status = latest(device_id)
    if not status["online"]:
        raise HTTPException(409, "ESP32 is offline or stale")
    command_id = str(uuid.uuid4())
    document = {"command_id": command_id, "device_id": device_id, "command": value, "status": "pending", "requested_at": utc_now(), "ack_at": None, "error": None}
    commands.insert_one(document)
    info = mqtt_client.publish(f"smarthome/home/{device_id}/laser/set", json.dumps({"command_id": command_id, "command": value}), qos=1, retain=False)
    if info.rc != mqtt.MQTT_ERR_SUCCESS:
        commands.update_one({"command_id": command_id}, {"$set": {"status": "failed", "error": "MQTT publish failed"}})
        raise HTTPException(503, "MQTT publish failed")
    return {"command_id": command_id, "status": "pending"}


@app.get("/api/commands/{command_id}")
def command_status(command_id: str):
    item = commands.find_one({"command_id": command_id}, {"_id": 0})
    if not item:
        raise HTTPException(404, "Command not found")
    requested_at = item["requested_at"].replace(tzinfo=timezone.utc)
    if item["status"] == "pending" and utc_now() - requested_at > timedelta(seconds=5):
        item["status"], item["error"] = "timeout", "No acknowledgement from ESP32"
        commands.update_one({"command_id": command_id}, {"$set": {"status": item["status"], "error": item["error"]}})
    item["requested_at"], item["ack_at"] = iso(item["requested_at"]), iso(item.get("ack_at"))
    return item


if STATIC_DIR.exists():
    app.mount("/assets", StaticFiles(directory=STATIC_DIR / "assets"), name="assets")

    @app.get("/{path:path}")
    def spa(path: str):
        candidate = STATIC_DIR / path
        return FileResponse(candidate if path and candidate.is_file() else STATIC_DIR / "index.html")
