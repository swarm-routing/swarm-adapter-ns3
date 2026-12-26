# Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
# SPDX-License-Identifier: MIT OR GPL-2.0-only
"""Run tools/checks/adopters.py --self-test in this process.

Loaded by path, as the tests beside it, so coverage.py measures the script
(`coverage run` over this file, reusable-python-ci.yml) and SonarQube Cloud
imports that report (ci.yml, swarm-routing/.github#425).
"""

import importlib.util
import sys
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "adopters.py"

spec = importlib.util.spec_from_file_location("adopters", SCRIPT)
module = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = module
spec.loader.exec_module(module)
sys.exit(module.main(["--self-test"]))
