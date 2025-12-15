import requests
import json

r = requests.get("http://localhost:8080/getProdStats", timeout=1)
data = r.json()

print("Tipo de data:", type(data))
print("Numero de entradas:", len(data))

# Imprimir las primeras 15 entradas
for entry in data[:15]:
    if isinstance(entry, dict):
        name = entry.get("Name")
        prod = entry.get("ProducedPerMin")
        cons = entry.get("ConsumedPerMin")
        print(f"Name={name!r}  ProducedPerMin={prod}  ConsumedPerMin={cons}")
    else:
        print("Entry no es dict:", entry)
