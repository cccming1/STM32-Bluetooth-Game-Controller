#!/bin/zsh
# open_page.sh <page> <text on that page>: serve web/ on this Mac only, open the page in Chrome.
cd "${0:A:h}" || exit 1
PORT="${PORT:-8765}"
URL="http://localhost:$PORT/$1"
while true; do
  if curl -fsL -m 2 "$URL" | grep -q "$2"; then
    echo "The web server is already running."; open -a "Google Chrome" "$URL"; exit 0
  fi
  curl -s -m 2 -o /dev/null "http://localhost:$PORT/" || break   # nothing is using the port
  echo "Port $PORT is in use, usually by an earlier web server window."
  read "?Close that terminal window, then return here and press Enter to retry..." || exit 1
done
(sleep 1; open -a "Google Chrome" "$URL") &
echo "$2: $URL"
echo "Keep this window open while playing. Press Control+C to stop."
exec python3 serve_web.py "$PORT"
