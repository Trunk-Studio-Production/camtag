#!/bin/sh
# Esporta ios/icon/icon.html nell'icona dell'app (PNG 1024×1024 senza trasparenza).
set -e
cd "$(dirname "$0")"
out=../CamTag/Assets.xcassets/AppIcon.appiconset/AppIcon.png
"${CHROME:-/Applications/Google Chrome.app/Contents/MacOS/Google Chrome}" --headless --disable-gpu --hide-scrollbars \
  --force-device-scale-factor=1 --window-size=1024,1024 --virtual-time-budget=2000 \
  --screenshot="$PWD/icon.png" "file://$PWD/icon.html" 2>/dev/null
# Niente canale alfa: App Store rifiuta le icone trasparenti.
sips -s format jpeg icon.png --out icon.jpg >/dev/null && sips -s format png icon.jpg --out "$out" >/dev/null
rm -f icon.png icon.jpg
echo "$out"
