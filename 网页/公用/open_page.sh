#!/bin/zsh
# open_page.sh <page> <text on that page>: serve 网页/ on this Mac only, open the page in Chrome.
cd "${0:A:h}" || exit 1
PORT="${PORT:-8765}"
URL="http://localhost:$PORT/$1"
while true; do
  if curl -fsL -m 2 "$URL" | grep -q "$2"; then
    echo "网页服务已经在运行。"; open -a "Google Chrome" "$URL"; exit 0
  fi
  curl -s -m 2 -o /dev/null "http://localhost:$PORT/" || break   # nothing is using the port
  echo "端口 $PORT 被另一个窗口占用，通常是之前打开的网页服务。"
  read "?请先关掉那个终端窗口，再回到这里按回车重试…" || exit 1
done
(sleep 1; open -a "Google Chrome" "$URL") &
echo "$2：$URL"
echo "使用时请保持本窗口打开，按 Control+C 结束。"
exec python3 serve_web.py "$PORT"
