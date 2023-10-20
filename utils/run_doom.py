#!/usr/bin/python3

import os
import platform
import shutil
import subprocess
import builtins
import sys

LOG_CURRENT_MASK=0

# On Windows we may build only using gcc
if platform.system() == 'Windows':
    POSTRISC_APP = "../../postrisc_release_gcc/bin/postrisc.exe"
else:
    POSTRISC_APP = "../../postrisc_release/bin/postrisc"

ARGS=[
    POSTRISC_APP,
    "--gui",
    "--log-level=0",
    f"--log-subsystem={LOG_CURRENT_MASK}",
    f"--log-file=../../postrisc/docs/doom-log.html",
    "--profiling",
    "--timing-info",
    "--instruction-limit=10000000000", # 10 billion instructions
    "--video-capture=doom-video.mp4",
    "--env=LS_COLORS=ow=1;105;30:di=1;34",
    "--env=USER=user",
    "--env=LOGNAME=user",
    "--env=HOME=/home/user", # UNIX delimiters
    "--env=NAME=DESKTOP",
    "--env=PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", # UNIX delimiters
    "--env=HOSTTYPE=postrisc",
    "--exeapp",
    "--param=doomgeneric.postrisc"
]

def main():
    subprocess.run(ARGS, cwd="../../postrisc_doom/bin", check=True)

if __name__ == "__main__":
    main()
