#!/bin/bash

if (( EUID != 0 )); then
  echo "Error: must run script as root" >&2
  exit 1
fi

echo "Connecting to TAMU_WiFi..."
sudo nmcli conn up "TAMU_WiFi"

sleep 10
ip a > $HOME/ip_a.txt
