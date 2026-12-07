#!/usr/bin/env bash
set -euo pipefail

PORT="${WAR_RELAY_PORT:-25566}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=== Warcraft - Forever Online Relay Server (Docker Setup) ==="

if [ "${EUID:-$(id -u)}" -eq 0 ]; then
    SUDO=""
else
    SUDO="sudo"
fi

if ! command -v docker >/dev/null 2>&1; then
    echo "[1/4] Docker wird installiert..."
    $SUDO apt-get update
    $SUDO apt-get install -y ca-certificates curl
    curl -fsSL https://get.docker.com | $SUDO sh
    if [ -n "${USER:-}" ] && [ "$USER" != "root" ]; then
        $SUDO usermod -aG docker "$USER" || true
    fi
else
    echo "[1/4] Docker ist bereits installiert."
fi

if ! $SUDO docker compose version >/dev/null 2>&1; then
    echo "[2/4] Docker Compose Plugin wird installiert..."
    $SUDO apt-get update
    $SUDO apt-get install -y docker-compose-plugin
else
    echo "[2/4] Docker Compose ist verfuegbar."
fi

if command -v ufw >/dev/null 2>&1; then
    if $SUDO ufw status | grep -qi "Status: active"; then
        echo "[3/4] Oeffne UDP-Port ${PORT} in UFW..."
        $SUDO ufw allow "${PORT}/udp"
    else
        echo "[3/4] UFW installiert aber inaktiv (kein Regel-Update noetig)."
    fi
else
    echo "[3/4] Hinweis: Kein ufw gefunden. Falls eine Firewall aktiv ist, UDP-Port ${PORT} freigeben."
fi

echo "[4/4] Baue und starte Container (warcraft-forever-relay)..."
$SUDO docker compose up -d --build
$SUDO docker compose ps

echo ""
echo "Fertig! Server lauscht auf UDP-Port ${PORT}."
echo "Logs ansehen:  ${SUDO:+sudo }docker compose logs -f"
echo "Neu starten:    ${SUDO:+sudo }docker compose restart"
echo "Stoppen:        ${SUDO:+sudo }docker compose down"
