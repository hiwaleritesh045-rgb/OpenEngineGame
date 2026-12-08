"""Work around SIGTRAP in Python 3.13 subprocess on this Android kernel.

On this host, CPython's default vfork-based posix_spawn/fork_exec path starts
delivering SIGTRAP to the Python process after roughly 250 compiler launches.
Passing preexec_fn forces CPython to use a plain fork before exec. We verified
this with 300/300 g++ compilations, while the default path traps at ~250.

Use with:
    PYTHONPATH=modules/openenginegame/tools python3 /usr/bin/scons ...
"""

import subprocess

_OriginalPopen = subprocess.Popen


class _ForkPopen(_OriginalPopen):
    def __init__(self, *args, **kwargs):
        if "preexec_fn" not in kwargs:
            kwargs["preexec_fn"] = lambda: None
        super().__init__(*args, **kwargs)


subprocess.Popen = _ForkPopen
