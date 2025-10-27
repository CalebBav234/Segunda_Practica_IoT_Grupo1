import socket
import threading
import json
import time
from collections import deque


class ServoController:
    def __init__(self, window_size=5):
        self._last_angle = 0
        self._last_distance = 0
        self._history = deque(maxlen=window_size)

    def map_distance_to_angle(self, distance: float) -> float:
        min_distance, max_distance = 0, 40
        min_angle, max_angle = 0, 180
        distance = max(min_distance, min(max_distance, distance))
        angle = max_angle - (distance - min_distance) * (max_angle - min_angle) / (
            max_distance - min_distance
        )
        return round(angle, 1)

    def update_distance(self, distance: float) -> float:
        if distance < 2 or distance > 400:
            print(f"[SERVER] Rejected out-of-range value: {distance:.2f} cm")
            return self._last_angle
        self._history.append(distance)
        avg_distance = sum(self._history) / len(self._history)
        if abs(avg_distance - self._last_distance) > 20:
            print(f"[SERVER] Ignored spike: {distance:.2f} cm (jump too large)")
            return self._last_angle
        self._last_distance = avg_distance
        self._last_angle = self.map_distance_to_angle(avg_distance)
        print(f"[SERVER] Smoothed distance {avg_distance:.1f} cm → Angle {self._last_angle:.1f}°")
        return self._last_angle


class TCPServer:
    def __init__(self, host="0.0.0.0", port=5000):
        self.host = host
        self.port = port
        self.controller = ServoController(window_size=5)
        self.sensor_conn = None
        self.actuator_conn = None

    def start(self):
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.bind((self.host, self.port))
        server.listen(2)
        print(f"[SERVER] Listening on {self.host}:{self.port}")

        while True:
            conn, addr = server.accept()
            print(f"[SERVER] Connection from {addr}")
            threading.Thread(target=self.handle_client, args=(conn,), daemon=True).start()

    def handle_client(self, conn):
        role = conn.recv(1024).decode(errors="ignore").strip()
        print(f"[SERVER] Role identified: {role}")

        if role == "ROLE:SENSOR":
            self.sensor_conn = conn
            self.handle_sensor(conn)
        elif role == "ROLE:ACTUATOR":
            self.actuator_conn = conn
            self.handle_actuator(conn)
        else:
            print("[SERVER] Unknown role. Closing connection.")
            conn.close()

    def handle_sensor(self, conn):
        buffer = ""
        while True:
            try:
                data = conn.recv(1024)
                if not data:
                    break
                buffer += data.decode().replace("\r", "")

                while "\n" in buffer:
                    line, buffer = buffer.split("\n", 1)
                    line = line.strip()
                    if not line:
                        continue

                    try:
                        distance = float(line)
                        angle = self.controller.update_distance(distance)
                        if self.actuator_conn:
                            msg = json.dumps({"angle": angle}) + "\n"
                            self.actuator_conn.sendall(msg.encode())

                    except ValueError:
                        print(f"[SERVER] Skipping invalid line: {repr(line)}")

            except Exception as e:
                print(f"[SERVER] Sensor error: {e}")
                break
        conn.close()

    def handle_actuator(self, conn):
        try:
            while True:
                time.sleep(1)
        except Exception as e:
            print(f"[SERVER] Actuator error: {e}")
        conn.close()
if __name__ == "__main__":
    TCPServer(host="0.0.0.0", port=5000).start()