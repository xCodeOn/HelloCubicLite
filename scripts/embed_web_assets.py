# SPDX-License-Identifier: GPL-3.0-or-later
# PlatformIO pre-build hook, runs after package resolution; generate from current project data only.
import subprocess,sys
from pathlib import Path
from SCons.Script import DefaultEnvironment
env=DefaultEnvironment()
project=Path(env.subst('$PROJECT_DIR')).resolve()
out=Path(env.subst('$BUILD_DIR')).resolve()/'generated_web'
subprocess.check_call([sys.executable,str(project/'scripts/generate_web_assets.py'),
    '--web',str(project/'data/web'),'--output',str(out/'EmbeddedWebAssets.h'),
    '--manifest',str(out/'web-assets-manifest.json')])
env.AppendUnique(CPPPATH=[str(out)])
