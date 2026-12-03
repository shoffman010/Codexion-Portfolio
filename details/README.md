# Details mode

This directory contains optional diagnostics that are intentionally excluded
from the mandatory `codexion` executable. A future details build can call
`details_print_thread()` from each coder routine when `--details` is enabled.

The displayed value is the opaque `pthread_t` object representation, not the
operating system's numeric kernel thread ID. Code must use `pthread_equal()`
when checking whether two `pthread_t` values identify the same thread.
