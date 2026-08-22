# HZ8 Medium Transition Resolve L1

## Problem

`h8_medium_free_inner()` used to retry
`h8_medium_remote_publish(run, ptr)` forever when publication returned
`H8_PUBLISH_OWNER_TRANSITION`. During owner exit, the medium owner lease closes
before `h8_medium_owner_detach_all()` stores `owner_word = 0`. Once detached,
publishing the same run can never succeed, so backoff only changes the loop
from busy yield to periodic sleep.

The bug is nondeterministic because the consumer may publish before owner exit,
after detach, or during the closed-owner interval. It is a liveness failure,
not a throughput cliff.

## Contract

The normal remote-free path remains one lockless publish. Only an observed
owner transition enters the resolver.

The resolver follows the established lock order:

```text
medium registry lock
  -> locate the currently registered run for ptr
  -> inspect current owner word
  -> optionally acquire run lock
  -> release registry lock
```

Resolution outcomes are:

```text
REPUBLISH:
  run is still attached to a foreign owner; retry against current authority

LOCKED_LOCAL:
  run was adopted by the current thread; finish through owner-local free

LOCKED_DETACHED:
  owner_word is zero; finish through the existing locked scaffold

INVALID:
  no registered run contains ptr; fail closed
```

Holding the registry lock while acquiring the run lock is already the owner
detach and unregister order. It prevents the resolved run from disappearing
between lookup and lock acquisition. Direct free is forbidden while a foreign
owner remains attached.

## Liveness

After every `OWNER_TRANSITION`, the next attempt re-resolves registry and owner
state instead of trusting the stale fast-path run. If owner exit owns the
registry lock, the resolver waits behind detach and subsequently observes
`owner_word == 0`. If the resolver arrives first, it releases the lock before
republishing and applies bounded backoff, allowing detach to proceed.

This does not impose an arbitrary retry limit that could turn a valid HZ8
pointer into an invalid free. Progress comes from synchronizing with the owner
transition and switching to the existing detached free path.

## Validation

The focused test must race a medium allocation owner exit against a remote
consumer free and repeat enough rounds to exercise both publication and
detached resolution. BenchLab additionally runs isolated R90 rows with a
process-tree timeout so any liveness regression is recorded without blocking
the matrix.

## Result

The implementation passed the following gates on 2026-08-22:

```text
Windows diagnostic smoke:
  retry=74, republish=58, local=0, detached=16, invalid=0

Linux/WSL diagnostic smoke:
  retry=90, republish=74, local=0, detached=16, invalid=0

Linux/WSL safety stress:
  PASS with medium hard-zero gates clean

BenchLab focused repeat:
  identical q64 reproduction 30/30 PASS

BenchLab scaling matrix:
  11 workloads x repeat 3 = 33/33 PASS, timeout 0

Original carryover guard:
  5 workloads x repeat 3 = 15/15 PASS, timeout 0
  pc-r90-4k-a8192-t4 median about 6.99M ops/s
```

The result confirms that the resolver is exercised rather than merely avoided:
each diagnostic smoke observed exactly 16 detached resolutions from its 16
owner-exit race rounds.
