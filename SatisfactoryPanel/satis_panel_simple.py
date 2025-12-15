import requests
import serial
import time

# ====== CONFIG SERIAL ======
PORT = "COM5"      # Puerto serie del Arduino
BAUD = 115200

ser = serial.Serial(PORT, BAUD, timeout=1)
time.sleep(2)


def clamp01(x: float) -> float:
    return max(0.0, min(1.0, x))


def get_power_stats():
    """
    Devuelve (usage, consumed, capacity) agregando TODOS los circuitos:

    - usage    = total PowerConsumed / total PowerCapacity (0..1)
    - consumed = suma de PowerConsumed (MW)
    - capacity = suma de PowerCapacity (MW)
    """
    try:
        r = requests.get("http://localhost:8080/getPower", timeout=0.5)
        data = r.json()

        # Normalizamos a lista
        if isinstance(data, dict):
            circuits = [data]
        else:
            circuits = data

        if not circuits:
            print("getPower devolvio vacio")
            return 0.0, 0.0, 0.0

        total_cap = 0.0
        total_cons = 0.0

        for d in circuits:
            if not isinstance(d, dict):
                continue
            try:
                cap = float(d.get("PowerCapacity", 0.0))
                cons = float(d.get("PowerConsumed", 0.0))
            except (TypeError, ValueError):
                continue

            total_cap += cap
            total_cons += cons

        if total_cap <= 0.0:
            print("Capacidad total <= 0, cap:", total_cap, "cons:", total_cons)
            return 0.0, total_cons, total_cap

        usage = clamp01(total_cons / total_cap)

        print(
            f"POWER: usage={usage*100:5.1f}%  "
            f"cons={total_cons:.1f} MW  cap={total_cap:.1f} MW"
        )
        return usage, total_cons, total_cap

    except Exception as e:
        print("Error get_power_stats:", e)
        return 0.0, 0.0, 0.0


while True:
    usage, cons, cap = get_power_stats()

    # De momento usamos el mismo valor como "riesgo"
    risk = usage

    # Formato:
    # P,<usage>,<consumedMW>,<capacityMW>,<risk>
    msg = f"P,{usage:.3f},{cons:.1f},{cap:.1f},{risk:.3f}\n"
    print("ENVIANDO:", msg.strip())

    try:
        ser.write(msg.encode("utf-8"))
    except Exception as e:
        print("Error enviando al Arduino:", e)

    time.sleep(0.5)
