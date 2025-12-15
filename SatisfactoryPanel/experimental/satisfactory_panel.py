import requests
import serial
import time

# ====== CONFIG SERIAL ======
PORT = "COM5"      # <-- DEJA COM5, ME HAS DICHO QUE ES EL BUENO
BAUD = 115200

ser = serial.Serial(PORT, BAUD, timeout=1)
time.sleep(2)

IRON_INGOT = "Iron Ingot"
COPPER_INGOT = "Copper Ingot"


def clamp01(x: float) -> float:
    return max(0.0, min(1.0, x))


def get_power_usage() -> float:
    """Uso de potencia (0..1) = PowerConsumed / PowerCapacity."""
    try:
        r = requests.get("http://localhost:8080/getPower", timeout=0.3)
        data = r.json()
        if not data:
            return 0.0

        d = data[0]
        cap = float(d.get("PowerCapacity", 0.0))
        cons = float(d.get("PowerConsumed", 0.0))

        if cap <= 0.0:
            return 0.0

        usage = cons / cap
        usage = clamp01(usage)
        print(f"POWER {usage*100:5.1f}%")
        return usage

    except Exception as e:
        print("Error get_power_usage:", e)
        return 0.0


def get_item_stats(name: str):
    """
    Devuelve (prod_sec, cons_sec, usage) para el item 'name':
    - prod_sec = CurrentProd total / 60
    - cons_sec = CurrentConsumed total / 60
    - usage    = totalCons / totalProd (0..1)
    """
    try:
        r = requests.get("http://localhost:8080/getProdStats", timeout=0.4)
        data = r.json()

        total_prod = 0.0
        total_cons = 0.0

        for row in data:
            if row.get("Name") != name:
                continue

            p = row.get("CurrentProd", 0)
            c = row.get("CurrentConsumed", 0)

            total_prod += float(p)
            total_cons += float(c)

        if total_prod <= 0 and total_cons <= 0:
            return 0.0, 0.0, 0.0

        prod_sec = total_prod / 60.0
        cons_sec = total_cons / 60.0
        usage = total_cons / total_prod if total_prod > 0 else 0.0
        usage = clamp01(usage)

        print(f"{name}: P={prod_sec:.2f}/s C={cons_sec:.2f}/s U={usage*100:5.1f}%")
        return prod_sec, cons_sec, usage

    except Exception as e:
        print(f"Error get_item_stats({name}):", e)
        return 0.0, 0.0, 0.0


while True:
    power = get_power_usage()

    Fe_p, Fe_c, Fe_u = get_item_stats(IRON_INGOT)
    Cu_p, Cu_c, Cu_u = get_item_stats(COPPER_INGOT)

    # power, Fe_prod, Fe_cons, Fe_usage, Cu_prod, Cu_cons, Cu_usage
    msg = f"{power:.3f},{Fe_p:.3f},{Fe_c:.3f},{Fe_u:.3f},{Cu_p:.3f},{Cu_c:.3f},{Cu_u:.3f}\n"
    print("Enviando:", msg.strip())

    try:
        ser.write(msg.encode())
    except Exception as e:
        print("Error enviando al Arduino:", e)

    time.sleep(0.5)
