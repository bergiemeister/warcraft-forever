# Warcraft - Forever Online Relay Server

Leichtgewichtiger UDP-Relay- & Room-Browser-Server (`war_relay_server.c`) fuer **Online Co-op** und **Online Skirmish** ohne Router-Port-Forwarding auf Spielerseite (funktioniert auch hinter CGNAT / DS-Lite).

## Schnellstart mit Installations-Script (Ubuntu V-Server)

1. Diesen gesamten `Server/`-Ordner auf deinen Ubuntu V-Server kopieren, z. B.:

```bash
scp -r Server user@DEINE-SERVER-IP:~/warcraft-server
ssh user@DEINE-SERVER-IP
cd ~/warcraft-server
```

2. Installations-Script ausfuehren (installiert bei Bedarf Docker + Compose, oeffnet `25566/udp` in `ufw` und startet den Container):

```bash
chmod +x install-docker.sh
./install-docker.sh
```

> Hinweis: Falls dein V-Server-Anbieter (z. B. Hetzner, Netcup, IONOS, Contabo, Oracle) zusaetzlich eine Cloud-/Web-Firewall im Kundenpanel hat, dort ebenfalls **UDP Port `25566`** eingehend freigeben.

---

## Manuell mit Docker Compose starten (Alternative)

1. **Docker & Docker Compose installieren** (falls noch nicht vorhanden):

```bash
sudo apt update
sudo apt install -y ca-certificates curl
curl -fsSL https://get.docker.com | sudo sh
sudo usermod -aG docker $USER
```

*(Danach einmal neu per SSH einloggen, damit die `docker`-Gruppe aktiv ist.)*

2. **UDP-Port `25566` in der Firewall oeffnen:**

```bash
sudo ufw allow 25566/udp
sudo ufw status
```

> Hinweis: Falls dein V-Server-Anbieter (z. B. Hetzner, Netcup, IONOS, Contabo, Oracle) zusaetzlich eine Cloud-/Web-Firewall im Kundenpanel hat, dort ebenfalls **UDP Port `25566`** eingehend freigeben.

---

## Starten mit Docker Compose (empfohlen)

1. Diesen gesamten `Server/`-Ordner auf deinen Ubuntu V-Server kopieren, z. B.:

```bash
scp -r Server user@DEINE-SERVER-IP:~/warcraft-server
ssh user@DEINE-SERVER-IP
cd ~/warcraft-server
```

2. Container bauen und im Hintergrund starten:

```bash
docker compose up -d --build
```

3. Pruefen, ob der Server laeuft:

```bash
docker compose ps
docker compose logs -f
```

Erwartete Ausgabe im Log:

```text
Warcraft - Forever Relay Server listening on UDP port 25566 (max rooms 128)
```

---

## Verwaltung & Betrieb

- **Stoppen:** `docker compose down`
- **Neustarten:** `docker compose restart`
- **Nach einem Beta-Update aktualisieren:** Neuen `Server/`-Ordner hochladen und erneut ausfuehren:
  ```bash
  docker compose up -d --build
  ```
- **Anderen UDP-Port nutzen:** In `docker-compose.yml` sowohl `ports` (z. B. `"25570:25570/udp"`) als auch `WAR_RELAY_PORT=25570` anpassen und in der Firewall freigeben.

---

## Spiel-Client verbinden

Der Spiel-Client verbindet sich im Hintergrund automatisch mit dem vorkonfigurierten Online-Server (Port `25566/udp`):

1. Im Spiel **Multiplayer -> Online -> Coop Game / Skirmish** oeffnen.
2. Ein Spieler erstellt ueber **Host Online** einen Raum (Public fuer die Raumliste oder Private nur per 6-stelligem Raumcode), der andere Spieler tritt ueber die Raumliste oder den Raumcode bei.

*(Hinweis fuer eigene Test-Server: Fuer lokale Entwickler-Tests kann optional ueber die Umgebungsvariablen `WAR_NET_ONLINE_SERVER` und `WAR_NET_ONLINE_PORT` umgeleitet werden.)*

---

## Direkt ohne Docker kompilieren (optional)

```bash
gcc -std=c11 -O2 -Wall -Wextra war_relay_server.c -o warcraft-relay
./warcraft-relay --port 25566
```
