#!/bin/bash
# go.sh script.txt out.png  -> ejecuta y convierte la última captura
ROM="/mnt/user-data/uploads/New Super Mario Bros. (USA)/0434 - New Super Mario Bros. (USA).nds"
/home/claude/tools_dl/harness/harness "$ROM" "$1" 2>&1 | tail -${3:-3}
python3 -I -c "
from PIL import Image; Image.open('/tmp/shot.ppm').save('$2')"
