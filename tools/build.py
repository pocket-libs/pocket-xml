#!/usr/bin/env python3
# tools/build.py: pocketxml.h, from pocketxml.h.in & the generated entity table
import os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)
src = open(os.path.join(root, "pocketxml.h.in")).read()
table = subprocess.check_output([sys.executable, os.path.join(here, "gen_entities.py")]).decode()
open(os.path.join(root, "pocketxml.h"), "w").write(src.replace("@ENTITIES@\n", table))
