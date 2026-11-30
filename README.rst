.. SPDX-License-Identifier: GPL-2.0-or-later
.. X-2 CV Camiel Vanderhoeven 30-Nov-2026. Document the signal-after-unlock regression.
.. X-1 CV Camiel Vanderhoeven 23-Nov-2026. Document the final-AST cases.

Open POSIX tests for OpenVMS
============================

OpenVMS port of a selected Open POSIX Test Suite subset. This repository
is derived from Linux Test Project.

The initial subset includes 19 unchanged upstream conformance cases,
25 supplemental regression/stress cases, an API coverage inventory, and a
native process supervisor. Unrelated Linux kernel tests and unused LTP build
infrastructure have been removed. Upstream history and attribution are retained.

Build and run on OpenVMS
------------------------

With VSI C, native development headers and linker, from the checkout root::

    $ SET DEFAULT [.TESTCASES.OPEN_POSIX_TESTSUITE.OPENVMS]
    $ @BUILD 64 BOTH
    $ @RUN 1 1 8 2000

The build interface is::

    @BUILD [32|64] [BOTH|UPCALLS|KERNEL|NONE] [pthread_shareable_image]

The run interface is::

    @RUN [repeats [seed [threads [iterations [CONTINUE|STOP_ON_CRASH]]]]]

Examples::

    $ @BUILD 32 BOTH
    $ @RUN 1 1 4 200
    $ @BUILD 64 BOTH
    $ @RUN 100 12345 32 10000

Normal runs include ``PT_COND_REWAIT``. Each waiter repeatedly waits on the
same condition variable. Its partner releases the mutex before signalling
and checks that the waiter acknowledges every generation. The
OpenVMS_instructions_ include a command to run this case on its own.

The native QIO/AST stress case exercises asynchronous I/O completion with
128 persistent slots and different submitting and waiting threads. To run
only that case, including an aggressive 600-worker workload::

    $ @RUN_QIO 1 12345 8 200 300
    $ @RUN_QIO 10 12345 32 10000 3600
    $ @RUN_QIO 1 12345 600 10000 7200

The fifth argument is the external timeout in seconds per repetition.
600 workers are not equivalent to 600 database users; start with the smaller
run and check the detailed instructions for quotas, workload size, and limits.

Both procedures accept an optional final ``STOP_ON_CRASH`` argument::

    $ @RUN 100 12345 32 10000 STOP_ON_CRASH
    $ @RUN_QIO 100 12345 32 10000 3600 STOP_ON_CRASH

This stops the entire run after the first case classified CRASH and prints
that case's STDERR.LOG. Its summary row, logs, and any dumps are retained.
Omitting the option (or specifying CONTINUE) preserves the existing behaviour.
FAIL, UNRESOLVED, and TIMEOUT do not trigger this option. After updating the
sources, rerun ``@BUILD 64 BOTH`` (or your chosen build profile) before using it.

Defaults are 64-bit test pointers, multiple kernel threads plus upcalls,
one repetition, seed 1, eight workers, and 2000 iterations. Run one build
profile before building the next. The supervisor uses independent process
isolation and timeouts. Per-case output and SUMMARY.CSV are retained below
the port directory's [.RESULTS] tree.

The native supervisor enables image dumps for unhandled conditions in every
child process. After updating, rebuild with ``@BUILD`` to enable this in the
runner. Dumps normally go into the failing case directory; failures during
image initialization can use the supervisor's default directory instead.
Dump creation still depends on system settings, quotas, and disk availability.
``PTHREAD_DUMP.LOG`` is produced by pthread bugchecks, not by every ACCVIO.

The original disk-only ``@RUN_QIO`` remains available. The separate mixed disk,
loopback TCP, and local communication workload is selected with::

    $ @RUN_QIO_MIXED 1 12345 8 200 300 STOP_ON_CRASH

TCP stops starting new batches once the disk workers finish, and drains its
last batch before closing the sockets. Local messaging completes its configured
workload. Rebuild with ``@BUILD 64 BOTH`` after updating the test source.

The RMS AST cases compare tight polling with yielding while waiting for the
oldest outstanding read completion. Each runs a synchronous read-ahead phase
with callbacks and an asynchronous read phase. Rebuild with ``@BUILD 64 BOTH``
and run both variants with the external watchdog::

    $ @RUN_RMS_AST 1 12345 8 200 300

Disabled-AST regressions are included in normal runs and can be selected alone::

    $ @BUILD 64 BOTH
    $ @RUN_AST 1 12345 200 300
    $ @RUN_AST 100 12345 2000 300 STOP_ON_CRASH

The ten cases check main-thread disabling, overlapping worker disables, an
AST that disables a queued follower, and timer ASTs pending across condition
timed waits and worker exits. Timer variants compare minimal output, concurrent
printf calls with and without explicit flushing, serialized timestamp/CRTL
calls, and an unrelated worker enabling ASTs. Two cases release one final
queued AST while the initial thread polls or joins its worker. Callback counters determine
pass/fail; printed order does not.

The arguments are repeats, seed, iterations, timeout seconds per case, and
optional crash policy. The original three cases use the iteration count; each
timer variant runs one sequence per child process, so use repeats to run it
again. All use a fixed initial thread plus two helpers and target Alpha, IA64,
and x86 with upcalls enabled. Native validation is required on each target.
See the detailed instructions for profiles and timeout interpretation.

To deliberately crash an isolated pthread worker and check dump artifacts::

    $ @RUN_CRASH BUGCHECK
    $ @RUN_CRASH ACCVIO

These opt-in diagnostics are built by ``@BUILD`` but excluded from normal runs.
BUGCHECK requests the runtime's fatal-error log and an image dump; ACCVIO tests
image-dump creation for an unhandled worker fault. The separate checker verifies
fresh artifacts after the expected CRASH. A written dump still needs SDA
validation. See the detailed instructions before running these diagnostics.

Read the OpenVMS_instructions_ for checkout, prerequisites, build outputs,
candidate-runtime selection, workload settings, result codes, diagnostics,
coverage limits, and development checks.

.. _OpenVMS_instructions: testcases/open_posix_testsuite/openvms/README.rst

Licence and provenance
----------------------

See COPYING and testcases/open_posix_testsuite/COPYING. Original test notices
are preserved. UPSTREAM.json in the port directory records the pinned original
paths and Git blob hashes; API_COVERAGE.CSV distinguishes partial, incidental,
planned, and excluded coverage.

Upstream: https://github.com/linux-test-project/ltp
OpenVMS repository: https://github.com/iamcamiel/open-posix-testsuite-openvms
Author: iamcamiel <iamcamiel@gmail.com>
