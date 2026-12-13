"""Where the TI compiler lives; ZDL_OUT is where build.py writes the effect."""
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parent
TI_ROOT = Path(os.environ.get("TI_CGT_C6000", r"C:\ti\ccs2101\ccs\tools\compiler\ti-cgt-c6000_8.5.0.LTS"))
ZDL_OUT = Path(os.environ.get("ZDL_OUT", ROOT / "release"))
