# Changelog

## Next
- Log the client address and the full query for rejected requests and errors.
- Log unsupported filter/list operators once per filter instead of repeatedly.
- Fix missing return in stats `And`/`Or` line parsing error path.
- Bound concurrent client connections: the `num_client_threads` module option
  is a real limit again (default 1024, `0` disables it), and client I/O now
  uses `poll()` instead of `select()`.

## v1.6.0 (2026-11-16)
- Performance: cache host-list and service-list state aggregates; faster JSON string escaping.
- Livestatus log lines are now prefixed with a severity tag.
- Fix `statehist` returning identical rows with `Sort:`.

## v1.5.1 (2026-03-19)
- Add `check_timeout` columns for hosts and services.
- Fix `notes_url` duplication when expanding unclosed macros.

## v1.5.0 (2026-02-06)
- Add support for `timeval` columns.

## v1.4.4 (2025-06-03)
- Fix response size limit on 32-bit systems.
- Support configurable relative paths.
- Add an `empty` filter and a dedicated `time_t` column type.
- Return specific errors to users instead of a generic one.
- Add remaining columns to `downtimes_with_info` and `comments_with_info`.
- Larger listen backlog and output buffer.

## v1.4.3 (2024-11-18)
- Support more log entry types.
- Fix crash on invalid table names, and on stats queries (errors midway, `logs` table).
- Logcache: avoid reading files outside the requested time range; fix crash freeing entries.
- Estimate result size for stats queries; millisecond timestamps in logs.

## v1.4.2 (2024-01-04)
- Add `host_notification_commands` / `service_notification_commands` and `groups` to contacts.
- Fix too-low thread stack size.
- Reopen logfile when the core's last log rotation changes.
- Stop logging an error when a client disconnects.

## v1.4.1 (2023-02-01)
- Add `host_name` to service `parents`.
- Fix `g_tree_foreach` assertion failure.

## v1.4.0 (2022-11-11)
- Handle multiline check output via Livestatus.
- Improved log entry tagging.

## v1.3.0 (2021-11-04)
- `SO_REUSEPORT` made optional; fix `EADDRINUSE` on reload with TCP socket.
- Fix contacts being listed twice.

## v1.2.4.1 / v1.2.4 (2021-03)
- Fix `contacts` column on the host table; speed up contacts host/service column.

## v1.2.1 (2020-07-13)
- Fix memory leak in `open_inet_sock`.

## v1.2.0 (2020-02-17)
- Add TCP socket support.
- Backport the `statehist` table.
- Increase `max_response_size` default.
- Use a recursive mutex for the downtime/comment table.

## v1.1.0 (2019-09-02)
- Expose `last_update` timestamp.
- Send an error response on too-large results.
- Fix segfaults (incomplete log entries, downtimes/comments access) and a race condition on core reload during long queries.

## v1.0.10 (2019-03-12)
- Support unknown columns; add dependency columns and `parents` on services.
- Perl and Python APIs removed from packages.

## v1.0.9 (2018-12-18)
- Pass query handler errors back to the client; fix uninitialized buffer use.
- Adjustable `listen()` backlog.

## v1.0.8 (2018-07-09)
- Fix `wrapped_json` output format (extra brackets in `columns`).

## v1.0.0 (2015-02-12)
- Removed `livecheck`.
- Added service/host `staleness` columns.
- Fixes: malformed query crashes (SEC), log table missing archived entries, `num_services_hard_*` semantics, thread safety of downtimes/comments.
- Query execution time limit and per-logfile line limit.
- Optional libicu (>= 4.2) and pkg-config based build.
