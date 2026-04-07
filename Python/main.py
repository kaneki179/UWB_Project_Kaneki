"""
MuséoTrack — Trilatération temps réel
Lit les 3 ports COM des ancres et calcule les positions
"""
import serial, threading, math, time

# ============================================================
# CONFIG — adapter les ports COM selon ton PC
# Windows : "COM3", "COM5", "COM7"
# Linux   : "/dev/ttyACM0", "/dev/ttyACM1", "/dev/ttyACM2"
PORTS = {
    1: "COM3",   # ← Port USB de l'Ancre 1
    2: "COM5",   # ← Port USB de l'Ancre 2
    3: "COM7",   # ← Port USB de l'Ancre 3
}
BAUD = 115200

# Coordonnées réelles des ancres dans la salle (en mètres)
# Mesure ces distances avec un mètre ruban !
ANCHORS = {
    1: (0.0, 0.0),    # Ancre 1 : coin bas-gauche
    2: (5.0, 0.0),    # Ancre 2 : coin bas-droit (5m à droite)
    3: (2.5, 4.0),    # Ancre 3 : milieu haut
}

ALERT_THRESHOLD = 0.30  # 30 cm → alerte déplacement
# ============================================================

# Stockage des distances { tag_id: { anchor_id: distance_m } }
distances = {}
references = {}
lock = threading.Lock()

def trilaterate(d1, d2, d3):
    """Calcule (x,y) à partir de 3 distances en mètres."""
    x1,y1 = ANCHORS[1]; x2,y2 = ANCHORS[2]; x3,y3 = ANCHORS[3]
    A = 2*(x2-x1); B = 2*(y2-y1)
    C = 2*(x3-x1); D = 2*(y3-y1)
    E = d1**2 - d2**2 - x1**2 + x2**2 - y1**2 + y2**2
    F = d1**2 - d3**2 - x1**2 + x3**2 - y1**2 + y3**2
    det = A*D - B*C
    if abs(det) < 1e-9: return None
    x = (E*D - B*F) / det
    y = (A*F - E*C) / det
    return (round(x,3), round(y,3))

def read_anchor(anchor_id, port):
    """Thread : lit le port série de l'ancre et stocke les distances."""
    try:
        ser = serial.Serial(port, BAUD, timeout=1)
        print(f"[Ancre {anchor_id}] Connectée sur {port}")
    except Exception as e:
        print(f"[Ancre {anchor_id}] ERREUR port {port}: {e}")
        return

    while True:
        try:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            # Format attendu : "A:1,T:1,D:150 cm"
            if line.startswith("A:") and ",T:" in line and ",D:" in line:
                parts = line.replace(" cm","").split(",")
                a_id = int(parts[0].split(":")[1])
                t_id = int(parts[1].split(":")[1], 16)
                dist_cm = int(parts[2].split(":")[1])
                dist_m = dist_cm / 100.0

                with lock:
                    if t_id not in distances:
                        distances[t_id] = {}
                    distances[t_id][a_id] = dist_m

        except Exception:
            pass

def compute_loop():
    """Thread principal : calcule et affiche les positions."""
    while True:
        time.sleep(0.5)
        with lock:
            for tag_id, dists in distances.items():
                if len(dists) < 3:
                    continue
                d1 = dists.get(1); d2 = dists.get(2); d3 = dists.get(3)
                if None in (d1, d2, d3):
                    continue

                pos = trilaterate(d1, d2, d3)
                if pos is None:
                    continue

                # Référence au premier fix
                if tag_id not in references:
                    references[tag_id] = pos
                    print(f"\n[Tag 0x{tag_id:02X}] Référence enregistrée: {pos}")
                    continue

                ref = references[tag_id]
                deplacement = math.sqrt((pos[0]-ref[0])**2 + (pos[1]-ref[1])**2)

                status = "OK"
                if deplacement > ALERT_THRESHOLD:
                    status = f"🚨 ALERTE! Déplacé de {deplacement*100:.0f}cm"

                print(f"[Tag 0x{tag_id:02X}] "
                      f"Pos: ({pos[0]:.2f}, {pos[1]:.2f})m | "
                      f"Dépl: {deplacement*100:.0f}cm | {status}")

if __name__ == "__main__":
    print("="*50)
    print("  MuséoTrack — Trilatération UWB")
    print("="*50)

    # Lancer un thread par ancre
    for aid, port in PORTS.items():
        t = threading.Thread(target=read_anchor, args=(aid, port), daemon=True)
        t.start()

    # Boucle de calcul
    compute_loop()