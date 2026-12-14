# Testing

Run commands from the repository root. The command reference uses Windows PowerShell; CI runs the portable checks on Linux. For a short setup sequence, start with [Contributing](../CONTRIBUTING.md#quickstart-windows-powershell).

Python 3 and Node.js are needed for the quick checks. The configuration checks also need CMake. Pure C checks need a native C11 compiler; optional LVGL UI runners also need CMake, Ninja and the pinned managed LVGL sources fetched by a firmware build. The Modbus/device-network/Serial adapters require Windows and native Clang. The focused runners require the cached Debug LVGL library created by `tools/test_offline_ui.ps1`.

## Choose checks

| Change | Relevant checks |
| --- | --- |
| SDK setup, board selection or root CMake | [Firmware configuration](#firmware-configuration). |
| Relay, parsers, calculations, clipboard or file formats | [Core command reference](#core-command-reference); choose the affected module and any independent reference test. |
| Storage writes or incomplete CSV rows | [Storage failure boundaries](#storage-failure-boundaries), [CSV tail recovery](#csv-tail-recovery), affected app checks and a firmware build. |
| Notes loading, saving or lifecycle | [Notes storage and UI](#notes-storage-and-ui) and a firmware build. |
| Ride history loading or summary appends | [Ride history storage](#ride-history-storage) and a firmware build. |
| Ride Start, periodic recording or Stop | [Ride recording](#ride-recording) and a firmware build. |
| Ring heart-rate logging, saved timestamps or queue processing | [Ring history storage](#ring-history-storage) and a firmware build. |
| Ebook page loading or navigation | [Ebook pages](#ebook-pages) and a firmware build. |
| Ebook library enumeration | [Ebook library](#ebook-library) and a firmware build. |
| Default ebook downloads or their file publication | [Ebook downloads](#ebook-downloads) and a firmware build. |
| Default ebook worker admission, completion or restart ownership | [Ebook worker](#ebook-worker), library/download regressions and a firmware build. |
| Scope/I2C CSV writes or publication | [Capture writers](#capture-writers) and a firmware build. |
| Scope/I2C capture or saved serial CSV viewers | [CSV viewer storage and UI](#csv-viewer-storage-and-ui), existing serial-copy checks and a firmware build. |
| Files fallback text previews | [Files text previews](#files-text-previews) and a firmware build. |
| Files directory browsing | [Files directories](#files-directories) and a firmware build. |
| Offline apps, SPI or I2C editor/result flows | [Offline and peripheral UI](#offline-and-peripheral-ui). |
| Serial, saved serial logs or RTU Frames | [Serial and RTU UI](#serial-and-rtu-ui). |
| UART or RS-485 SD log writes | [Serial log writers](#serial-log-writers) and a firmware build. |
| BLE evidence export | [BLE evidence storage](#ble-evidence-storage) and a firmware build. |
| Modbus TCP, NTP, Wake-on-LAN, UDP or HTTP fixtures | [Network fixtures and UI](#network-fixtures-and-ui). |
| Shared resolver dispatch or deadline ownership | `python tools/test_resolver_dispatch.py --compiler <C-compiler>`, the existing Diagnostics/HTTP suites, and a firmware build. |
| MQTT app, packet codec or client protocol | [Lifecycle/storage](#mqtt-lifecycle-and-storage) and [client/broker fixture](#mqtt-client-and-broker-fixture). |
| HTTP/MQTT metadata appends or CSV quoting | [Metadata writes](#httpmqtt-metadata-writes), existing console storage/UI scenarios and a firmware build. |
| OTA manifest parsing and update eligibility | [OTA manifests](#ota-manifests) plus a firmware build. |
| OTA downloads, redirects or image verification | [OTA images](#ota-images) plus a firmware build. |
| OTA results, pending metadata, worker handoff or health callbacks | [OTA results](#ota-results) plus a firmware build. |
| Pins, panel, power, storage faults or OTA/recovery | [Hardware evidence](#hardware-evidence) and the manual checklist. |

Generated test binaries and captures belong under ignored `build/`. For firmware memory limits, use `ninja -C build -j 1 app` for an incremental build in an activated ESP-IDF shell; the normal repository wrapper defaults to four jobs. A clean build still belongs in pre-merge verification.

## Firmware configuration

Activate the selected SDK with its `export.ps1` or `export.sh` before configuring. Its exported `ESP_IDF_VERSION` uses major.minor (`5.4` for the pinned SDK 5.4.2). Root CMake rejects a missing or mismatched value before the SDK can regenerate `sdkconfig` with Wi-Fi Remote Kconfig sources omitted. After SDK configuration, it requires the ESP32-P4 MCU, ESP32-C6 hosted Wi-Fi target and SDIO transport. The existing compile-time checks still enforce the Tab5 SDIO pins, bus width and reset polarity.

```powershell
python tests/board_config_test.py
# If CMake is outside PATH:
python tests/board_config_test.py --cmake 'C:/path/to/cmake.exe'
```

These 20 checks execute the actual root CMake file against small SDK fixtures, including invalid exports that must leave the fixture configuration untouched. They cover both hosted-target symbol names used by the SDK 5 and 6 branches; they do not establish SDK 6 compatibility. A real pinned-SDK configure also rejected a missing export without changing the repository's generated configuration, and a subsequent configure/build with the correct export passed. The release workflow includes the portable fixture checks.

## Core command reference

Run the checks relevant to the change:

```powershell
New-Item -ItemType Directory -Force build/host-tests | Out-Null
node --test relay\worker.test.mjs
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\storage_io.c tests\storage_io_test.c -o build\host-tests\storage_io_test.exe
.\build\host-tests\storage_io_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\capture_data.c tests\capture_data_test.c -o build\host-tests\capture_data_test.exe
.\build\host-tests\capture_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\serial_log_data.c tests\serial_log_data_test.c -o build\host-tests\serial_log_data_test.exe
.\build\host-tests\serial_log_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I tests/i2c_host -I main main\i2c_register.c tests\i2c_register_test.c -o build\host-tests\i2c_register_test.exe
.\build\host-tests\i2c_register_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\electronics_math.c tests\electronics_math_test.c -o build\host-tests\electronics_math_test.exe
.\build\host-tests\electronics_math_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\byte_data.c tests\byte_data_test.c -o build\host-tests\byte_data_test.exe
.\build\host-tests\byte_data_test.exe
python tests\byte_reference_test.py .\build\host-tests\byte_data_test.exe
python tests\byte_encode_reference_test.py .\build\host-tests\byte_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -D_CRT_SECURE_NO_WARNINGS -I main main\payload_clipboard.c tests\payload_clipboard_test.c -o build\host-tests\payload_clipboard_test.exe
.\build\host-tests\payload_clipboard_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\uart_data.c tests\uart_data_test.c -o build\host-tests\uart_data_test.exe
.\build\host-tests\uart_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\modbus_data.c main\byte_data.c tests\modbus_data_test.c -o build\host-tests\modbus_data_test.exe
.\build\host-tests\modbus_data_test.exe
python tests\modbus_reference_test.py .\build\host-tests\modbus_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\modbus_data.c main\byte_data.c tests\modbus_rtu_test.c -o build\host-tests\modbus_rtu_test.exe
.\build\host-tests\modbus_rtu_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\ntp_data.c tests\ntp_data_test.c -o build\host-tests\ntp_data_test.exe
.\build\host-tests\ntp_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\ipv4_data.c tests\ipv4_data_test.c -o build\host-tests\ipv4_data_test.exe
.\build\host-tests\ipv4_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\ipv4_data.c main\wol_data.c tests\wol_data_test.c -o build\host-tests\wol_data_test.exe
.\build\host-tests\wol_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\ipv4_data.c main\subnet_data.c tests\subnet_data_test.c -o build\host-tests\subnet_data_test.exe
.\build\host-tests\subnet_data_test.exe
python tests\subnet_reference_test.py .\build\host-tests\subnet_data_test.exe
clang -std=c11 -Wall -Wextra -Werror -pedantic -I main main\resistor_data.c tests\resistor_data_test.c -o build\host-tests\resistor_data_test.exe
.\build\host-tests\resistor_data_test.exe
python -m compileall -q tools
python tools\remote_desktop.py --self-test
python tools\modbus_test_server.py --self-test
python tools\udp_device_fixture.py --self-test
python tests\http_fixture_test.py
git diff --check
.\tools\build_idf.ps1
```

## HTTP/MQTT metadata writes

```powershell
python tools/test_metadata_log.py --compiler 'C:/path/to/clang.exe'
```

This portable fixture compiles the actual HTTP/MQTT appenders and formatting helpers, both metadata typedefs and the complete shared storage helper. Its 116 HTTP and 76 MQTT cases use native files/directories and controlled clock, SDK type/error naming and I/O boundaries. Host append streams use binary mode to preserve ESP/POSIX LF bytes on Windows. Independent literal byte checks cover all HTTP methods/outcomes, URL query/fragment redaction, CSV quotes/commas, MQTT direction/QoS/retain/preview fields, empty/maximum formatting fields, existing complete rows, partial-header/row repair and 25 failure/repair/retry pairs per app.

Each directory/repair/open/seek/size/header/prefix/quoted-byte/suffix/flush/sync/close boundary can fail with or without errno while successful calls leave stale errno. Positive-count writes can carry a stream error; writes must stop immediately, skip explicit sync and preserve the first cause through a failing close. Directory failures must stop before repair/open. The preceding appenders fail 49 HTTP and 31 MQTT controls; all 192 cases now pass with closed handles. This fixture calls the synchronous appenders directly; the existing real LVGL, SDK client and loopback suites verify worker/UI behavior separately. Physical SD, TLS and device scheduling remain hardware checks.

Generated function/type/config/storage sources, full input and executable hashes, and both compile/result logs stay under `build/metadata-log/`. Linux CI retains them as `metadata-log-logs`. Input acceptance is covered by the console suites; empty or maximum formatting fields here do not establish which requests the UI accepts.

## Storage failure boundaries

```powershell
python tools/test_storage_faults.py --compiler 'C:/path/to/clang.exe'
```

This portable fixture compiles the complete actual `storage_io.c` with native files and controlled flush/sync/close/probe/remove/rename faults. Its 57 cases check sync, new-file publication, replacement and backup recovery, null arguments, first-error retention through failed cleanup/rollback, and 25 rollback/recover/republish pairs. Independent byte checks verify temporary, final and backup generations, stream ownership and closed handles. Successful boundaries deliberately leave stale errno; failed boundaries can supply no errno. The helper must use a fresh error for each operation, fall back to `EIO` when none is supplied, and reject stream errors after flush while preserving a supplied preexisting write error. A failed path probe must stop publication or recovery.

The preceding helper fails 21 controls, including false publication or recovery after an unconfirmed probe. All 57 cases now pass, as do the original storage checks, affected app fixtures and real LVGL Notes checks. The paths, publication/rollback behavior and ownership contract stay the same. The runner retains generated source, full storage/header/test hashes, executable hash and compile/result logs under `build/storage-faults/`; Linux CI retains `storage-faults-logs`. Native file checks do not establish physical FAT/SD timing, removal or power-loss recovery.

## CSV tail recovery

```powershell
python tools/test_storage_csv_tail.py --compiler 'C:/path/to/clang.exe'
```

This portable fixture compiles the actual `storage_io.c` against native files, counting stdio calls and controlling open/seek/size/read/truncate/sync/close faults. Its 52 cases check exact retained bytes, empty/missing files, LF/CRLF, binary tails, the latest complete row, 511/512/513- and 1023/1024/1025-byte boundaries, and two long unfinished rows. Recovery scans backwards using a 512-byte scratch buffer. Eight controls against the original scalar-scanning source exceed the seek budgets; a 65,536-byte partial tail drops from 65,538 stdio seeks to 130 while retaining the same complete prefix. Complete files require no block reads or truncation.

Open/seek/size/read failures preserve all bytes, including a short read or full-count read with a stream error. Each boundary uses fresh errno and falls back to `EIO`; cleanup cannot replace the first cause. Seventeen controls fail against the preceding helper, including six unconfirmed reads that incorrectly permit truncation. Truncate, sync and close failures report the first error and leave every modeled handle closed. Sync/close failures can follow a completed truncation, so those cases check the retained prefix without promising rollback or power-loss durability. These checks use the host filesystem and controlled fault boundaries; physical FAT/SD timing, removal and power cuts remain in the hardware matrix.

Generated source, full storage/header/test hashes and compile/result logs stay under `build/storage-csv-tail/`. Linux CI runs the fixture and retains those files as `storage-csv-tail-logs`, including compiler/test failures. Its 52 cases are separate from the seven-suite Windows native total.

## Notes storage and UI

```powershell
python tools/test_notes_io.py --compiler 'C:/path/to/clang.exe'
# With the cached Debug LVGL library from the offline UI runner:
python tools/test_notes_io.py --compiler 'C:/path/to/clang.exe' --lvgl-library build/offline-ui/out/lvgl_host.lib --output build/notes-ui
```

The portable runner compiles four actual Notes functions extracted from `main/main.c` and the complete `storage_io.c`. Its 63 native-file cases cover missing/empty notes, backup recovery, the former 2 KiB boundary, 5 KiB and maximum-size files, oversized and NUL-containing files, allocation/recovery/open/read/close errors, save length/UTF-8 guards, card availability, stream/publication/rollback failures and stale Save/reopen behavior. Every case independently checks final, backup and temporary bytes and closes its modeled file/allocation handles. Four original prior-source controls reproduce truncation to 2,047 bytes. The latest preparation/error controls reproduce 18 failures against the preceding callbacks: a failed open with missing errno can enable an empty draft, stale errno can replace read/write causes, and ignored directory or TMP-removal failures can allow publication. Positive-count read/probe/write errors, cleanup failures, valid existing-directory/missing-TMP responses and 25 failure/retry pairs also check the boundaries. Failed loads block stale Save events; rejected writes retain the first cause without explicit flush/sync and leave a partial TMP if cleanup fails.

The optional real LVGL mode runs 12 cases against the cached pinned library with its existing 96 KiB pool. It checks complete 65,535-byte ASCII and 65,534-byte UTF-8 load/save, an oversized original file, a multibyte draft whose byte count exceeds the limit, blocked failed loads, preparation failures, first-write-error preservation and valid existing-directory/missing-TMP responses. The preceding callbacks fail six of these controls. Twenty-five reopen cycles and 25 rejected-write/retry pairs recover identical free bytes and allocation counts. Text is installed before the character limit so LVGL uses its bulk path. Files are native; logical directory/mount responses, I/O faults and PSRAM APIs are controlled. This does not prove physical rendering, card latency, removal or power-loss durability.

Generated callbacks/config/storage source, full main/function/storage/header/test hashes and compile/result logs stay under the selected output directory. Linux CI retains the 63-case evidence as `notes-io-logs`. Windows CI runs the 12 real LVGL cases after the existing seven suites and retains separate `notes-ui-logs`; these add to the 815 existing checks and 36 CSV-viewer cases for 863 native checks. Both artifacts retain diagnostics when their test step fails.

## Ride history storage

```powershell
python tools/test_ride_history.py --compiler 'C:/path/to/clang.exe'
```

This portable fixture compiles the two actual ride-history callbacks extracted from `main/main.c` and the complete `storage_io.c`. Its 95 cases check missing/empty indexes, exact aggregate totals and appended rows, backup recovery, unavailable SD, preparation/open/read/write/flush/sync/close/publication/rollback errors and 25 history reopens. Every case independently checks final, backup and temporary bytes with no remaining modeled file handles. UI, logical directory responses and I/O error boundaries are controlled; the files use the native filesystem.

The original callback fix reproduced 24 failures, including misleading totals after recovery/read/close errors, ignored SD/preparation errors and lost first errors during cleanup. The latest boundary controls reproduce 32 failures against its successor: stale ENOENT can make a failed open look like an empty index, missing preparation/write/close errno can inherit another cause, and positive-count stream errors can allow later row writes or lose their first cause. Each operation now checks its own errno, using `EIO` when a failure supplies none. A flagged history line stops further reads before parsing; flagged copies, newlines, headers and rows stop publication before subsequent writes or explicit flush/sync. Compounded failures preserve the first cause even when close/removal fail and leave an unpublished partial or complete-looking TMP when removal fails. Twenty-five failed-open/reopen, flagged-line/reopen, preparation/retry and flagged-copy/retry pairs verify successful recovery and exact totals with closed handles. Multi-block and full-count read-error controls remain covered. These checks do not validate every CSV field or prove physical FAT/SD latency, removal, power cuts or panel rendering.

Generated callbacks/storage source, full main/function/storage/header/test hashes and compile/result logs stay under `build/ride-history/`. Linux CI runs the fixture and retains these files as `ride-history-logs`, including diagnostics when compilation or execution fails. Its 95 cases are separate from the Windows native total.

## Ride recording

```powershell
python tools/test_ride_recording.py --compiler 'C:/path/to/clang.exe'
```

This portable fixture compiles eight actual recording, button, tick and history functions from `main/main.c` with the complete `storage_io.c`. Its 41 cases use native files, directories and descriptors to check exact ride CSV, summary and backup bytes, creation errors, header/row failures, periodic flush/sync, Stop failures, known SD loss, mixed collisions, all 100 occupied names, tick wrap, admission gates and restart after a rejected header. The 25-pair recovery case preserves both generations within each pair and checks closed streams and descriptors before removing owned files between pairs.

The original recording fix reproduced 27 failures: ignored root-directory errors, stale or missing error causes, retry after a stream-creation failure, deleted partial headers and continued recording/publication after known SD loss. Failed writes retain a named TMP and preserve their first cause through close and SD error reporting. A later Stop cannot publish an aborted recording. Two further controls fail the summary-source open after the ride CSV is published, with a known or missing errno. The preceding history helper fails the missing-errno control by replacing the index and reporting a safe save. Both now preserve the completed ride and original index, report the index failure once and reload the original totals with closed resources.

UI labels, BLE sensor caches, clocks/ticks, logical paths, SD admission/error reporting and I/O faults are controlled. The fixture seeds the ride root and an existing summary before each case; the real Start creates the date directory on its first successful run. UTC fixes filenames, and Windows descriptors use binary mode for SDK LF bytes. These checks do not execute BLE, real LVGL, SDK mount/error filtering, physical FAT/SD, the panel or power cuts. A retained TMP can contain partial or complete-looking bytes without confirmed physical durability.

Full main/function/storage/header/test hashes, generated function/config/storage source and compile/result logs stay under `build/ride-recording/`. Linux CI retains `ride-recording-logs`, including available failure diagnostics. These 41 cases are separate from the Windows native total and the 95 ride-history cases.

## Ring history storage

```powershell
python tools/test_ring_history.py --compiler 'C:/path/to/clang.exe'
```

This portable fixture compiles the three actual Ring append/checkpoint/health-timer callbacks extracted from `main/main.c` and the complete `storage_io.c`. Its 59 cases use native files to check exact headers/rows, missing/empty logs, bounded long-tail loads, incomplete-tail repair, seek/size/read/close failures, short reads without an error flag, full-count reads with an error flag, stored SD errors and directory/append/flush/sync/close/repair faults. Every case verifies exact file bytes with no remaining modeled file handles. Twenty-five checkpoint reopens retain the same bytes and close every read.

The preceding callbacks fail 32 controls, including prematurely caching failed reads, consuming samples against an uncertain checkpoint, ignoring directory errors and losing seek/tell/header/row errors during close. Timer cases retain queued samples and stop history requests after failed loads, retry successfully without appending historical duplicates, clear recovered errors, retain a failed append for retry and update timeout state while storage is blocked. A cached checkpoint cannot bypass known SD unavailability. Missing I/O errno falls back to `EIO`, and an earlier successful seek cannot supply stale errno for a failed read. Sync/close errors can follow a complete append; repair failure can retain an unfinished suffix. These checks do not promise rollback, exactly-once logging or power-loss durability.

Queue/timer and SD error APIs are controlled, time conversion uses UTC for independently expected rows, and no BLE traffic occurs. They do not run FreeRTOS/NimBLE or establish physical SD removal/full-card behavior, radio delivery, scheduling or panel rendering. Generated callbacks/storage source, full main/function/storage/header/test hashes and compile/result logs stay under `build/ring-history/`. Linux CI retains these files as `ring-history-logs`, including compiler/test failures; the 59 cases are separate from the Windows native total.

## Ebook pages

```powershell
python tools/test_ebook_pages.py --compiler 'C:/path/to/clang.exe'
```

This portable runner compiles the three actual ebook load/Prev/Next callbacks extracted from `main/main.c`. Its 44 cases check empty/small/exact/full/final pages, genuine EOF, the existing text conversion, allocation/open/seek/read/close errors, zero-byte and full-count read errors, missing/stale errno, SD availability and retained page text/positions/navigation/scroll state. Thirty-one controls fail against the earlier callbacks. Three additional offscreen/invalid-position/overflow boundaries are exercised only with the new callbacks to avoid running unsafe older paths.

Retry cases use the actual navigation callbacks after storage availability is restored. Disabled clicks and invalid next positions perform no new reads. Twenty-five forward/back cycles keep one reused 8,193-byte buffer with every file handle closed; process teardown frees the fixture's buffer. Every executed case independently checks the original file bytes. UI, heap and SD APIs and I/O errors are controlled; no real LVGL or physical card is used. The tests do not establish rendering, PSRAM allocation, device timing or physical removal behavior. A short error-free EOF remains a valid final page; the fixture does not claim to detect concurrent file changes that supply no I/O error.

Reader initialization is retained and checked as source, including zero offsets and initially disabled controls; it is not compiled into the native fixture. The firmware build checks its real UI declarations. Full main/function/initialization/test hashes, generated callback/config/initialization source and compile/result logs stay under `build/ebook-pages/`. Linux CI retains these files as `ebook-pages-logs`, including compiler/test failures. These 44 cases are separate from the Windows native total.

## Ebook library

```powershell
python tools/test_ebook_library.py --compiler 'C:/path/to/clang.exe'
```

The portable runner compiles the actual `show_ebooks`, `ebook_supported` and `browser_prefix` functions and the complete `storage_io.c`. Its 55 cases include the existing 28 native-directory controls: empty/unsupported contents, case-insensitive extensions, `.txt` directory exclusion, entry/path limits, SD availability, mkdir/open/read/stat/close failures, missing/stale errno, first-error preservation, callback path ownership, download-status messages, reopening and 25 success/error/success cycles. Every listing case verifies unchanged staged file bytes and closed native directory handles; cleanup leaves no modeled timers.

The additional 27 controls create a new native BOOKS directory and exercise the welcome branch. They check the exact unchanged welcome text, a successful reopen without another write, open/write/flush/sync/close/probe/publication failures, missing errno, positive writes and flushes with a stream error, an existing final, and compounded close/removal errors. Failed creation displays its cause and suppresses the empty-library hint. Rejected writes stop before explicit flush/sync/publication; successful removal discards their TMP, while failed removal preserves its exact partial or full bytes. Commit failures retain the unpublished TMP and any existing final. Twenty-five failure/recreation/reopen cycles close all native file and directory handles. Recreation removes only the fixture's owned flat files and empty directory; reopening an existing directory does not automatically retry welcome creation. The preceding callback fails 25 welcome controls while all 28 listing controls still pass.

Windows Find APIs and POSIX directory APIs supply the entries; native dot entries are normalized. The overlong name and operation failures are injected. UI, timers, logical mount paths, download helpers and the SD error callback are controlled; successful operations deliberately leave stale errno, and failures can supply no new cause. Reopen cases restore modeled SD availability and check that a successful listing clears its warning without erasing earlier error reports. Actual LVGL cleanup, timer ticks, downloads, SDK mounts, SD callback filtering, physical SD/panel, latency and power-loss behavior remain outside this fixture. A null directory read with zero errno remains EOF.

The library retains 64 stored paths of 256 bytes. The entry-limit message means those slots filled; no extra read proves that more entries exist. Generated callback/config/storage source, full main/function/storage/header/test hashes and compile/result logs stay under `build/ebook-library/`. Linux CI retains `ebook-library-logs`, including available failure diagnostics. These 55 checks are separate from the Windows native total.

## Ebook downloads

```powershell
python tools/test_ebook_download.py --compiler 'C:/path/to/clang.exe'
```

The portable runner compiles the actual `ebook_http_event`, `ebook_default_installed` and `ebook_download_default` functions, their actual book/download types and default profiles, and the complete `storage_io.c`. Its 79 cases check all three default profiles, the existing 1,024-byte installation boundary, 200/299 success and 199/300/404 rejection, first-probe failures with existing or absent files, TMP removal/open failures, client-init/transport failures, rejected and full-count stream-flagged writes, flush/sync/close/publication errors, missing errno and compounded cleanup failures. Every case checks final/TMP bytes or retained native directories and no remaining controlled clients or file handles. Twenty-five rejected-write/retry/installed-recheck cycles verify recovery without a redundant client.

Twenty-one additional controls cover each default filename occupied by a native directory or modeled nonregular metadata at 0, 1,024 and 1,025 bytes. Directory sizes and nonregular mode are controlled; no special file or device is opened. Installation probes retain EISDIR/EINVAL, and rejected downloads leave the final path and TMP untouched with zero writer/client calls. Each profile completes 25 conflict-resolution/download/installed-recheck cycles with closed resources. All twenty-one controls fail semantically against the preceding size-only probe; the original 58 cases retain their exact results.

The preceding callbacks fail 32 controls. The transport adapter delivers all three data chunks even after the callback returns failure, matching the ignored data-callback return in the pinned SDK's body parser. The download keeps its first write cause in per-download state, stops later file writes and rejects publication even if the modeled client returns success. Cleanup cannot replace that cause; failed removal can leave a partial TMP. Separate init/transport/status cleanup controls report close/removal failures with their own cause, preserving the first close failure when removal also fails. Probe/preparation failures stop before a writer/client is opened, preserving existing files. Successful commit behavior, default URLs, TLS bundle, User-Agent, 30-second I/O timeout and 1,024-byte SDK buffer stay the same. An existing small final is preserved and leaves the completed download as an unpublished TMP when new-file publication refuses the collision.

Files and directories are native; SDK types, events, status/transport results, SD error reporting, directory sizes, nonregular metadata and I/O faults are controlled. This fixture does not execute the SDK client, the download worker/timer, LVGL, Wi-Fi/TLS, physical SD or power-loss behavior. The unflashed firmware build checks the callback/config interface against the actual SDK. Generated callbacks/types/config/storage source, full input/executable hashes and compile/result logs stay under `build/ebook-download/`. Linux CI retains `ebook-download-logs`, including available failure diagnostics. These 79 cases are separate from the Windows native total.

## Ebook worker

```powershell
python tools/test_ebook_worker.py --compiler 'C:/path/to/clang.exe'
```

The portable runner compiles the actual ebook task, timer, missing-default probe, task admission and restart guard, together with the actual book type, profiles and signal declarations. Its 42 cases check missing-SD/installed/busy admission, task-creation failure, duplicate and interleaved admission, and completion before task creation returns. Worker cases use both 100 Hz and 1,000 Hz clocks: connection before/at/after the 30-second initial wait, timeout, tick wrap, known SD loss during the wait or between books, Wi-Fi loss between books and an isolated download failure. The actual restart guard stays closed during ownership and clears after the worker finishes when other owners are idle. Timer cases check pending completion, consumption after release and one-time rendering; 25 timeout/retry/consume pairs leave no controlled task allocations.

The preceding source fails 37 controls. A baseline that keeps waiting is stopped by the adapter after 30.5 modeled seconds and remains classified as unfinished. Native C atomics perform the new admission claim; lvalue access hooks schedule a second admission immediately before that claim and inspect completion publication. Task creation can execute the worker before returning to reproduce a stale output-handle race. The worker requests no output handle, publishes completion before releasing busy, and uses `vTaskDeleteWithCaps` as required by the pinned SDK's `xTaskCreateWithCaps` contract. Task adapters use owned native allocations to model the separately owned stack/TCB; ordinary deletion retains them, and caps deletion frees them. These counts describe the adapter's allocations. Source inspection establishes the pinned SDK's allocation/deletion contract, and the unflashed firmware build checks the actual API interface. Physical scheduling and memory recovery remain open.

Wi-Fi/SD state, default-download results, clocks, task APIs, timers, rendering and other restart owners are controlled. No SDK scheduler, HTTP client, LVGL or physical SD/Wi-Fi is executed by this runner. Real scheduling latency, kernel cleanup, in-flight transport completion and TLS remain hardware checks. HTTP transfers retain the existing SDK I/O timeout and finish before worker ownership is released. Separate 55-case library and 79-case download regressions verify their behavior. Generated callbacks/types/signals/config, full input/executable hashes and compile/result logs stay under `build/ebook-worker/`. Linux CI retains `ebook-worker-logs`, including available failure diagnostics. These 42 cases are separate from the Windows native total.

## Capture writers

```powershell
python tools/test_capture_write.py --compiler 'C:/path/to/clang.exe'
```

The portable runner compiles the actual Scope save callback and I2C Start/log/finish/Stop callbacks together with complete `storage_io.c`. All 78 native-file cases pass. The original 35 writer cases verify exact CSV/TMP bytes, the 300-row Scope format, I2C success/transaction-error rows, header/row failures with and without a stream error flag, missing errno, tick-clobbered errno, first-error preservation through close, one-shot flush/sync failures, failed publication, known SD unavailability during logging or Stop, pre-flush timing, a preexisting Scope filename and 25 independent failure/success cycles per writer. The callbacks preceding the writer fix fail 16 of those original controls, including publishing rejected data during cleanup and replacing the first error.

The added 43 constructor cases use the actual I2C Start and Scope save paths with native directories, exclusive creation, stream conversion and descriptor cleanup. They check directory/stat/open/fdopen errors, fresh errno and first-error preservation, missing errno, both 100-name limits, existing CSV/TMP bytes, I2C header failures, unavailable SD admission, watch ownership and same-second restart after retained partial headers or an empty I2C TMP. Both constructors complete 25 header-failure/restart pairs while preserving the failed TMP and checking the next CSV. Scope removes its newly created empty TMP after a failed `fdopen`; I2C retains and names it. The preceding constructors fail 14 controls, including Scope retrying a stream-creation error and I2C enabling watch after a rejected directory operation with stale errno. All cases end with closed native stream/descriptor ownership and one SD report per I/O failure.

Rejected writes and I2C flush/sync failures close the stream without retrying publication. A complete-looking TMP can remain after a failed flush/sync/close; these checks do not establish physical durability or rollback. UI, clocks/ticks, channel/sample/calibration data, logical mount paths, SD error reporting and I/O faults are controlled. UTC supplies deterministic filenames; Windows descriptor creation adds binary mode to match SDK LF bytes. Drivers, ADC acquisition, real LVGL, SDK mount/error filtering, physical SD/panel and power cuts are not executed. Recovery checks preserve both generations within each pair; the fixture removes its owned files between pairs and its owned directories after all cases.

Full main/function/storage/header/test hashes, generated callback/config/storage source and compile/result logs stay under `build/capture-write/`. Linux CI retains `capture-write-logs`, including available failure diagnostics. These 78 cases are separate from the Windows native total.

## Serial log writers

```powershell
python tools/test_serial_log_write.py --compiler 'C:/path/to/clang.exe'
```

The portable runner compiles the three actual serial log start/write/Stop functions from `main/uart_tool.c` and complete `storage_io.c`. All 82 native-file cases pass across UART and RS-485; the previous functions fail 42 controls. Checks cover exact headers, RX and all 256 TX byte values, directory/stat/open/fdopen errors, missing or stale errno, partial headers/row prefixes/byte fields/newlines, first-error preservation through tick and close calls, one-shot flush/sync failures, preexisting stream errors, close/publication failures, the ten-name collision bound, the ten-second flush threshold and tick wrap. Failed logs close their native stream/descriptor ownership, report once, and cannot publish through a later Stop.

The actual start constructor creates native directories and files behind bounded logical-path adapters. Header and row recovery checks preserve the old TMP's bytes while restarting in the same second under the next filename. Each link also completes 25 row-failure/restart pairs with both generations checked and closed; the fixture removes its owned files between pairs. Existing CSV and TMP collisions remain unchanged, and all occupied names report `EEXIST` regardless of leftover errno. A failed `fdopen` closes its descriptor and attempts to remove its newly created empty TMP; rejected headers retain their partial bytes and show the TMP name.

UI status/control callbacks, clocks/ticks, SD admission and I/O failures are controlled. UTC supplies deterministic filenames; Windows descriptor creation adds binary mode to match SDK LF bytes. The fixtures do not execute serial drivers, real LVGL, SDK mount/error filtering, physical SD/panel, electrical timing or power cuts. The separate Serial UI runner checks the complete app against cached real LVGL and UART adapters.

Full serial/function/storage/header/test hashes, generated function/config/storage source and compile/result logs stay under `build/serial-log-write/`. Linux CI retains `serial-log-write-logs`, including available failure diagnostics. These 82 cases are separate from the Windows native total.

## BLE evidence storage

```powershell
python tools/test_ble_evidence.py --compiler 'C:/path/to/clang.exe'
```

This portable fixture compiles the actual BLE save callback, its status/address/property/name helpers, its three cache typedefs and the complete `storage_io.c`. Its 50 cases check exact native CSV/TMP bytes, header and each row failure, directory/probe/open/stream errors, flush/sync/close/publication failures, mixed collisions, all ten occupied names and 25 rejected-header/restart pairs. Every case checks closed streams/descriptors and balanced modeled locks. The previous callback fails 28 controls, including eight rejected writes incorrectly published as CSVs; other controls concern creation/error handling and the retained-file notice.

Healthy cases cover read/notification/indication labels, empty/truncated/unavailable values, CSV name sanitization, missing peers, invalid service indexes and all eight device/16 service/32 characteristic/64 value-byte cache limits. Mutating the shared cache after the snapshot lock exits preserves the originally captured output. Maximum-cache entries repeat controlled identities to exercise capacity; this fixture does not validate live discovery identities.

Cache contents, NimBLE type boundaries and 16-bit UUID conversion, locks, SD admission/error reporting, clocks and I/O faults are controlled. The snapshot is taken through the actual callback; no NimBLE, BLE traffic, real LVGL, SDK mount/error filtering, 32/128-bit UUID conversion or physical FAT/SD/panel/power behavior is executed. UTC fixes filenames, Windows descriptors use binary mode for SDK LF bytes, and cleanup removes only owned files and directories. Failed writes close without a publication retry and retain a named TMP; those bytes can be partial or complete-looking without confirmed physical durability.

Full BLE/function/cache-type/storage/header/test hashes, generated function/type/config/storage source and compile/result logs stay under `build/ble-evidence/`. Linux CI retains `ble-evidence-logs`, including available failure diagnostics. These 50 cases are separate from the Windows native total and live GATT tests.

## CSV viewer storage and UI

```powershell
python tools/test_csv_viewer.py --compiler 'C:/path/to/clang.exe' --lvgl-library build/offline-ui/out/lvgl_host.lib
```

This Windows runner reuses the cached Debug LVGL library and compiles both complete viewer/parser pairs plus the actual shared clipboard. Its 36 real UI/native-file cases check Scope and I2C graph values/gaps, serial copy-control admission, the 2,048/512-row limits, empty captures/logs, unsupported formats, open/allocation/seek failures, parser-header and row read faults, and close failures including missing errno and combined read/close faults. The preceding viewers fail 15 controls: close failures still construct a graph or copyable timeline, and capture buffers remain allocated on empty/failed loads.

Every case checks the original file fingerprint and retained clipboard bytes. Failed loads must release external row/text allocations before teardown. Both viewers also run 25 success/error/success cycles (75 opens/closes each) with unchanged LVGL free bytes and allocation counts in the existing 96 KiB pool. Heap and I/O failures are controlled; widgets, parsers, graph arrays and UI cleanup use real LVGL. Open/probe fallback retains its existing API contract; the new failure rule applies after header recognition. These checks do not establish physical SD, PSRAM, panel, latency or power-loss behavior.

Complete viewer/parser/clipboard snapshots, their source/header hashes, the I/O adapter/test hashes and compiler/runtime logs are retained under `build/csv-viewer/`. Windows CI runs these 36 checks after the original 820 native checks and retains `csv-viewer-logs`; this is separate from the Linux fixtures. Use `tools/test_serial_log_ui.ps1` for the existing row-copy/filter/page/inspector checks.

## Files text previews

```powershell
python tools/test_file_preview.py --compiler 'C:/path/to/clang.exe'
```

This portable runner compiles the actual `open_file` callback from `main/main.c`. Its 36 native-file cases check empty/small/exact/capped previews, missing files, open/read/close errors, zero-byte/full-count error reads, missing/stale errno, first-error preservation, SD prefix boundaries, reopen recovery, modeled CSV routing and 25 success/error/success cycles. Every case independently checks unchanged file bytes and closed handles. The preceding callback fails 29 controls; 23 reproduce ignored read/close errors or their retry cycles, while six check added details/reporting on existing open-error screens.

UI, CSV viewer probes and the SD error callback are controlled. Logical internal/SD paths map to one owned native fixture file. These checks verify callback dispatch, exact preview/error text and SD callback arguments; they do not run the shared SD callback's filtering, actual LVGL, mount handling or physical storage/panel behavior. The real CSV viewer checks above cover the delegated viewers separately. The 4,095-byte cap and existing NUL/text behavior remain in place.

Generated callback/config source, full main/function/test hashes and compile/runtime logs stay under `build/file-preview/`. Linux CI retains `file-preview-logs`, including available compiler/test failure diagnostics. These 36 cases are separate from the Windows native total.

## Files directories

```powershell
python tools/test_files_directory.py --compiler 'C:/path/to/clang.exe'
```

The portable runner compiles the actual `show_files` callback. Its 31 cases exercise native directory enumeration and `stat`, file/directory classification, explicit dot entries, empty directories, mount selection, entry/path limits, open/read/close faults, first-error preservation, stale errno, callback path ownership, reopen recovery and 25 success/error/success cycles. Windows Find APIs and POSIX directory APIs provide the host entries; native dot entries are normalized before separate dot-injection checks. Every case verifies unchanged file bytes and closed directory handles. The previous callback fails 21 controls: 14 silent read/close/recovery cases, three limit disclosures and four open-error details/reporting cases.

UI and SD callbacks, logical mount paths and directory/stat failures are controlled. A null read with zero errno remains EOF; the fixture does not claim to detect an unreported backend error. The SD callback's filtering and SDK mount implementation are not executed. These checks do not establish LVGL allocation, panel rendering, physical SD, latency or power-loss behavior. The existing 64 path slots include parent navigation; paths stay bounded to 256 bytes.

Generated callback/config source, full main/function/test hashes and compile/result logs stay under `build/files-directory/`. Linux CI retains `files-directory-logs`, including available failure diagnostics. These 31 checks are separate from the Windows native total.

## OTA manifests

```powershell
./tools/test_ota_manifest.ps1
# Select the native compiler and pinned sources explicitly:
./tools/test_ota_manifest.ps1 -Compiler 'C:/path/to/clang.exe' -IdfPath 'C:/path/to/esp-idf-v5.4.2'
```

This runner needs native Clang and ESP-IDF 5.4.2 source files, without SDK activation or LVGL. It compiles actual OTA fetch/check code and pinned cJSON with controlled HTTP events and transport results. The 379 checks cover fragmentation, response size, redirect reset, request/init/transport errors, deadline/metadata error mapping, incomplete framing/status precedence, flat/unique schema fields, raw and escaped NUL rejection, string escapes, JSON whitespace, numeric bounds, cJSON allocation failures/recovery and version/slot/URL gates. Clients, injected transports and JSON allocations return to zero after every case; malformed parsed output is cleared. No image or hash API may run in this fixture. The separate image runner below exercises actual SDK fetches, downloads and verification; see the [manifest contract](ota-manifest.md) for the hardware boundary.

CI includes this suite after Diagnostics and retains its compile/result logs. The source bundle includes cJSON's source, header and license. A private source-bundle check passes the actual manifest suite without SDK export; an orchestration control stubs the preceding five suites, verifies their order/arguments, and runs the actual sixth suite. A missing cJSON header fails before compilation or archive creation, records the suite error, and restores the temporary environment. Hosted execution passes in the `44594db` run recorded below.

## OTA images

```powershell
./tools/test_ota_image.ps1
# Select the compiler and pinned sources explicitly:
./tools/test_ota_image.ps1 -Compiler 'C:/path/to/clang.exe' -IdfPath 'C:/path/to/esp-idf-v5.4.2'
# Focus on the manual SDK redirect path:
./tools/test_ota_image.ps1 -Modes redirect-body,redirect-chain,redirect-fragmented
# Focus on actual SDK manifest framing and automatic redirects:
./tools/test_ota_image.ps1 -Modes manifest-redirect-body,manifest-incomplete-length,manifest-incomplete-chunked
# Focus on metadata cleanup and the total request budget:
./tools/test_ota_image.ps1 -Modes manifest-partial-header,manifest-trailer,manifest-informational,manifest-header-trickle
# Focus on image metadata, length declarations and the download budget:
./tools/test_ota_image.ps1 -Modes informational,trailer,narrow-length,header-trickle,description-trickle,body-trickle
# Check early rejection of oversized length-unknown image streams:
./tools/test_ota_image.ps1 -Modes oversized-stream,oversized-close-delimited,oversized-stream-matching-hash
# Inject SHA API errors and check cached description data before writing:
./tools/test_ota_image.ps1 -Modes sha-start,sha-update-first,sha-update-late,sha-finish,small-manifest
# Expire the native clock after description reads, before the first write:
./tools/test_ota_image.ps1 -Modes description-expired
```

This Windows runner needs native Clang, CMake, Ninja, Python and the pinned SDK sources, without LVGL or SDK activation. It compiles the actual updater and SDK OTA, HTTP client/parser, transport dispatch, cJSON and software SHA-256 sources. SDK source files remain unchanged; the native SHA target renames three entry points so a fixture can inject negative API returns while forwarding normal calls to the pinned implementation. Loopback HTTP serves an 8,192-byte synthetic image with an independently computed Python digest. Device partitions and boot selection are modeled in RAM; the Windows adapter preserves the P4 image header's serialized size/chip offset and verifies the real SDK application-description layout. It does not validate a physical flash image, hardware crypto faults, TLS certificates, boot or rollback.

The 52 image cases cover direct, chunked, close-delimited and fragmented transfers; empty/body/chained/fragmented redirects; hash, length and embedded-version mismatches; invalid descriptions/chip IDs; short/truncated/error responses; missing slots and begin/write/end/boot-selection faults; informational replies, complete/truncated trailers, partial/oversized headers, transport allocation/init faults, controlled SHA errors and expiry before the first write. Short and long chunked bodies with matching digests isolate the byte-count guard. Raw decimal length checks reject 64-bit/32-bit aliases before reading the description or writing the image; zero-padded matching lengths pass. Failed verification must abort before image finalization or boot selection. Direct and informational/trailer repeat cases each perform a warm-up plus 25 installs in one process, with no retained SDK allocations, transports, sockets or tasks and stable Windows handle counts. The suite records compiler/case logs, request/response hashes, the image vector and a JSON summary under `build/ota-image/`.

Three stream-bound cases supply 32 KiB over chunked/close-delimited framing against an 8 KiB manifest, including a full-body matching digest. The `9dffe34` executable reads/writes all 32 KiB before aborting. Checking the received byte count before each SDK perform call stops the new path after the first excess 1 KiB buffer: 9 KiB read/written, one abort, no finalization/boot selection and all resources released. The SDK may write the current read buffer before the updater observes the excess count.

Four SHA cases inject one negative API return at initialization, the first or a later update, and digest completion. With `6d6a42a` production code, first/later update errors still write all 8 KiB before aborting. The new check runs before each SDK perform call: the first-update error prevents partition writes, while a later error stops at 2 KiB, including the current SDK buffer. A chunked image with a 512-byte manifest also stops before partition writes because cached description data already exceeds the limit; the previous code writes 1 KiB. Initialization failure makes no request, and digest-completion failure never finalizes/selects the image. Every case releases all resources. These tests verify controlled API-error handling; they do not reproduce failures of the P4 SHA accelerator.

The actual image guard shares a cooperative five-minute deadline across connection, redirects and download, with checks around SDK download/write operations and before finalization. Three byte-trickle cases exercise header, description and body phases with a 20x host-only monotonic clock; the production timeout constant stays five minutes. They finish after 300-304 virtual seconds (about 15 wall-clock seconds), release all resources and never finalize/select a boot partition; body timeout aborts an active RAM write. JSON records both elapsed values and the scale. Prior-executable probes reproduce image informational rejection, partial-header/trailer resource-check failures, oversized-header acceptance and image reads after aliased length declarations.

The `description-expired` case advances only the native clock by 300,000,000 microseconds after 1 KiB of description data is hashed normally. The `a9788d7` executable begins a partition write and writes that 1 KiB before its timeout check. Checking time before each SDK perform call now rejects the same response with zero partition starts/writes, no finalization/boot selection and all resources released. JSON retains the clock advance and hashed byte count. This is a controlled deadline boundary, separate from the byte-trickle timing tests; it does not measure physical scheduling or flash latency.

The previous updater rejected a valid image after a 266-byte redirect body: the actual SDK drains that body through data events without emitting a redirect event. Hashing only HTTP 200 image bytes fixes this case. Four private mutations removing the response-status filter, digest comparison, byte-count guard or version comparison are rejected by the real SDK fixture. The shared HTTP adapter still passes all 79 console cases.

The same runner includes 27 manifest fetches through the real SDK HTTP client/cJSON and shared guarded HTTP transport/resolver. The original framing cases cover direct, fragmented, chunked, close-delimited, large/chained redirects, incomplete fixed-length/chunk streams, JSON/NUL/size/status failures and 64-bit length boundaries. Before the framing fix, the client returned success for a 284-byte JSON body declared as 304 bytes or sent without a final chunk, and 2,166-byte redirect bodies overflowed the final manifest buffer. The fetcher checks completion before parsing, resets each request and only copies HTTP 200 data. Independent framing checks remain effective when the SDK length becomes negative. The guarded header parser rejects the maximum 64-bit length; real EOF completes valid close-delimited responses. Four earlier private controls rejected removal of completion/header checks or both redirect protections.

New cases cover informational replies, complete/truncated trailers, partial/oversized headers, transport allocation/init failures, silent header/body waits and headers trickled one byte at a time. The actual guard bounds metadata at 8 KiB and shares one cooperative 15-second deadline across the request and redirects. The three wait/trickle cases end around 15 seconds, with no retained resources. A direct fetch and an informational/trailer fetch each repeat 25 times after warm-up with stable handles. Fetch cases never reach image or boot APIs. Prior-executable probes reproduce resource-check failures for partial headers/trailers and rejection of the final manifest after a separated informational reply; the guarded path passes them. All 79 HTTP Console cases pass after the shared transport gained response reset for redirects.

CI runs this suite seventh and retains its evidence. A separate checkout passes all 79 cases using only the extracted hosted source bundle; all 79 also pass in hosted CI. A seven-suite orchestration control stubs the preceding six suites, checks their order/arguments and runs the actual SDK suite. Earlier missing SHA/OTA header controls fail before compilation or archive creation, retain the final-suite error and restore the temporary environment.

## OTA results

```powershell
python tools/test_ota_result.py --compiler 'C:/path/to/clang.exe'
```

This portable runner extracts eleven actual functions from `main/main.c`: three OTA result functions, two health callbacks, three worker/UI callbacks, the image-state formatter, System's OTA diagnostics refresh and the storage-initialization callback. It compiles their unchanged bodies with controlled APIs and needs Python and a native C11 compiler, without LVGL or SDK activation. Its 88 cases comprise 30 result cases, 20 idle health-callback cases, 30 worker/ownership cases and eight System diagnostics cases. Result coverage includes every named image state, an unknown state, four state-read errors, rollback/non-activation, missing or unreadable pending data, unavailable NVS, write/erase/commit faults, later reconciliation and maximum-version status lengths. Both uncertain-state messages and both pending image states are checked with a 31-byte version. The `Installing ...; health pending` message needs at most 58 characters in the 64-byte result buffer. Every case closes its modeled NVS handles. Generated function source, full-main/test/function hashes and compile/result logs stay under `build/ota-result/`.

Nine controls against the `0f4a54e` result functions reproduce false `Installed` status and deletion of the pending record for unconfirmed/unreadable states, including loss of later reconciliation. Matching running versions now require a successful `VALID` state read before recording installation. `NEW`/`PENDING_VERIFY` keep their health-check status; other states or read errors retain pending metadata without opening a writable NVS handle. A later successful read can reconcile that record. The RAM store models immediate set/erase effects, so artificial commit errors do not promise rollback. These checks do not execute the NVS engine, a physical boot/rollback or the full System UI.

Four controls against the `bd28f02` health callback reproduce stale unavailable, new, pending and unconfirmed results after a later `VALID` read. The callback now invokes the result loader for an already valid image, which rechecks state before writing the result. The 20 idle health cases cover those recoveries, pending-image validation success/failure, NVS/internal-storage barriers, failed state reads, an unchanged recorded result, result write/erase/commit faults, a failed validation-state recheck, NVS reconciliation failures and a 31-byte version. Each invokes the actual timer callback, verifies one timer deletion and an elapsed window, and counts SDK validation calls.

Ten controls against the `b1ba688` functions reproduce early busy release, admission of an interleaved click before completion publication, consumption of an unreleased failure and pending-record deletion during the restart delay. The original 20 ownership cases exercise actual fetch/check/install sequencing, fallback errors, completion publication, success/restart metadata, health callbacks during an active update, deferred valid/pending reconciliation after failure (including System closed), UI completion retention, task-creation failure, busy/offline/session admission and 25 retained-worker retries. Completion uses the same atomic signal types as firmware; a native lvalue accessor observes publication and injects a click at that statement boundary. SDK/UI/notification/delay/restart calls remain controlled, and retained waits/restart requests end the modeled worker through `longjmp`. The health timer remains live at a 250 ms period while busy, then is deleted once idle. These controls verify modeled interleavings and call order, not physical task scheduling, LVGL timer duration, partition writes or restarts.

Ten additional ownership cases cover pending-version identity after successful installation. Four controls against `0bba799` reproduce stale or absent tracking after a missing boot partition, failed description read or changed description version. The worker now records the manifest version already verified by the installer, with zero additional boot/description reads. Maximum 31-byte versions, unavailable NVS, open/set/commit faults and pending-to-installed reconciliation across a modeled reboot remain covered. The RAM store and supplied running state model that reboot boundary; these cases do not execute the bootloader or prove NVS flash persistence.

Eight System cases cover displayed state/result changes after health validation, later `VALID` reconciliation, a failed diagnostic state read, deferred health processing, maximum-length versions, validation failure, offscreen validation and storage recovery after the health window. Six controls against `5c8bdde` reproduce diagnostics that retain their opening snapshot despite successful validation or reconciliation. The storage case invokes the actual initialization callback twice, checking confirmation before modeled formatting and subsequent validation/display refresh. System creation/visibility, label formatting and filesystem calls are controlled; these checks inspect label text, not LVGL layout, physical rendering, destructive formatting or NVS persistence. The prior 80 result/health/worker output rows remain identical.

The Linux `checks` job runs this fixture with GCC and retains its logs, generated function source and metadata as `ota-result-logs`. The inspected `8bdcb0b` compiler-failure artifact contains the generated functions and GCC diagnostics: the former pending-health message could need 65 bytes including its terminator. The shorter message and two maximum-version pending-state cases address that failure without changing the strict compiler flags. This verifies compiler-failure retention for this fixture; Windows native failure retention and the tag-release failure gate remain separate checks.

The `bd28f02`, `b1ba688`, `0bba799` and `5c8bdde` hosted runs pass all three jobs; downloaded artifacts verify all seven native suites and their 815 checks, all 51 SDK input hashes and the source handoff for each run. Separate Linux result artifacts verify 30, 50, 70 and 80 portable cases respectively. The expanded 88-case fixture passes locally; it does not add cases to the seven-suite Windows total.

## MQTT lifecycle and storage

The [release workflow](../.github/workflows/release.yml) defines a `native-ui` job on `windows-2025`, after the Linux firmware build. That build packages the resolved LVGL 9.5.0 native inputs and the ESP-IDF 5.4.2 HTTP client/header utilities, URI parser, MQTT 3.1.1 client/codec/outbox, transport dispatch, cJSON, OTA/application-description and software SHA-256 sources, version headers and license files from its locked dependencies. The Windows job extracts them, builds the Debug LVGL library from scratch, runs the full offline/SPI, both MQTT, HTTP Console, Network Diagnostics, OTA manifest and OTA image suites, and retains compiler/case logs, broker byte transcripts, console CSVs, image fixtures and source metadata even when a test fails. Release publication requires this job to succeed through [GitHub job dependencies](https://docs.github.com/en/actions/how-tos/write-workflows/choose-what-workflows-do/use-jobs#defining-prerequisite-jobs).

The source bundle is about 4 MB and excludes LVGL demos, documentation and optional external graphics libraries. Its 51 SDK files preserve the native source/header inputs, version/component marker and license files; it provides an SDK source subset for the test adapters. Neither SDK activation nor an embedded compiler is required on Windows. [Source packaging](../tools/package_native_ui_sources.py) rejects SDK/LVGL version or component-marker mismatches against `dependencies.lock`. [The CI runner](../tools/test_native_ui_ci.ps1) runs all seven suites without selecting smaller mode sets and stops at the first suite failure. It records terminating errors in the current suite log even when they precede compiler/test output, and restores its temporary environment after failure.

A local clean-checkout rehearsal compiles all native sources with no developer library cache or SDK export and passes nine offline/SPI checks, 154 MQTT app/codec scenarios, 16 standalone client cases, 31 complete-client console cases, 79 HTTP cases and 68 Diagnostics cases: 357 checks total. It uses the same source bundle and LVGL library throughout, with stable resource counts. Missing-client/codec/header probes reject incomplete inputs before packaging or CMake starts. Earlier negative probes rejected mismatched source metadata and confirmed an offline-suite error prevents MQTT from starting. An HTTP failure probe uses the actual orchestration with private suite stubs to verify the recorded error, skipped Diagnostics suite and restored environment; a successful control verifies all five invocations and exact compiler/SDK inputs. The workflow retains byte-fixture inputs/manifests, broker transcripts and console CSVs with the case logs.

The [2026-10-06 hosted run for `265700e`](https://github.com/DevanMetz/Tab5OS/actions/runs/37411450959) passed the firmware and Windows jobs, including all 201 MQTT and nine offline/SPI cases. Downloaded artifacts verify the cross-job source handoff, all 23 SDK file hashes, 101 client sessions, 1,030 packet hashes and 171 metadata-only CSV rows. The local and Linux-packaged SDK inputs differ only in CRLF/LF line endings. The separate Linux `checks` job failed on a UART fixture formatting warning; its Hex generator now explicitly formats a `uint8_t` value, preserving all 1-256-byte cases while keeping strict compiler warnings enabled. Artifact retention after a failing Windows test and the tag-release failure gate remain unverified.

The [2026-10-07 run for `c0e0490`](https://github.com/DevanMetz/Tab5OS/actions/runs/37721188158) passes all three hosted jobs after that fixture correction. The [expanded run for `36a6702`](https://github.com/DevanMetz/Tab5OS/actions/runs/37723205392) also passes all three jobs and all 357 native checks. Downloaded artifacts verify all 30 SDK hashes in that bundle, every HTTP/Diagnostics result, both Diagnostics configurations and 21 metadata-only HTTP rows across 16 retained files, alongside the existing MQTT byte/CSV evidence.

The [manifest run for `44594db`](https://github.com/DevanMetz/Tab5OS/actions/runs/37725660128) passes all three hosted jobs and all 729 native checks, including the 372 manifest checks. Downloaded artifacts verify all 33 SDK hashes, complete manifest compile/results with released clients/JSON allocations, and the earlier MQTT/HTTP/Diagnostics evidence. This run predates the OTA image suite and its 51-file bundle. Artifact retention after a failing Windows test and the tag-release failure gate remain unverified.

The [image run for `8882b1f`](https://github.com/DevanMetz/Tab5OS/actions/runs/37730001037) passes all three hosted jobs and all 756 native checks across seven suites. Downloaded artifacts verify all 51 SDK hashes and the 27 image cases, including the exact image vector and digest arguments, redirect-body exclusion, abort-before-finalization checks and stable handles across 26 installs. The earlier parser, MQTT byte/CSV, HTTP and Diagnostics evidence also passes verification. This run predates the 16 real SDK manifest fetches and the two new parser checks.

The [fetch-framing run for `016d3aa`](https://github.com/DevanMetz/Tab5OS/actions/runs/37733642493) passes all three hosted jobs and all 774 native checks: 357 existing app/network checks, 374 parser checks, 27 image cases and 16 actual SDK fetches. Downloaded artifacts verify all 51 SDK hashes, complete results, incomplete length/chunk rejection, signed-length boundaries, stable fetch handles and zero image/boot operations during fetches. It predates the shared guarded manifest transport and its metadata/deadline cases.

The [guarded-manifest run for `cf3831a`](https://github.com/DevanMetz/Tab5OS/actions/runs/37736494986) passes all three hosted jobs and 790 native checks: 357 existing app/network checks, 379 parser checks, 27 image cases and 27 SDK fetches. Downloaded artifacts verify all 51 SDK inputs, all seven suite results, three real-time 15-second manifest deadline cases, informational/trailer cleanup and repeated resource stability. It predates the guarded image transport and the 16 additional image cases.

The [guarded-image run for `9dffe34`](https://github.com/DevanMetz/Tab5OS/actions/runs/37740617860) passes all three hosted jobs and 806 native checks: 357 existing app/network checks, 379 parser checks, 43 image cases and 27 SDK fetches. Downloaded artifacts verify all 51 SDK hashes, all seven suites, early raw-length rejection, image metadata cleanup, repeated handles and the three 20x-clock image deadline cases. It predates the three stream-bound cases.

The [stream-bound run for `6d6a42a`](https://github.com/DevanMetz/Tab5OS/actions/runs/37742944053) passes all three hosted jobs and 809 native checks: 357 existing app/network checks, 379 parser checks, 46 image cases and 27 SDK fetches. Downloaded artifacts verify all 51 SDK hashes, all seven suites and the three oversized streams stopping at 9 KiB without finalization/boot selection, including the full-body matching digest. It predates the five controlled verification-error cases.

The [verification-failure run for `a9788d7`](https://github.com/DevanMetz/Tab5OS/actions/runs/37745766579) passes all three hosted jobs and 814 native checks: 357 existing app/network checks, 379 parser checks, 51 image cases and 27 SDK fetches. Downloaded artifacts verify all seven suites, all 51 SDK hashes, four injected SHA API errors and rejection of excess cached description data before the first partition write. It predates the controlled expiry-before-write case.

The [deadline run for `0f4a54e`](https://github.com/DevanMetz/Tab5OS/actions/runs/37747957537) passes all three hosted jobs and 815 native checks: 357 existing app/network checks, 379 parser checks, 52 image cases and 27 SDK fetches. Downloaded artifacts verify all seven suites, all 51 SDK hashes and zero partition starts/writes for the controlled expiry after description reads. It predates the separate OTA result fixture in the Linux checks job.

```powershell
./tools/test_mqtt_ui.ps1
# Focus on ownership through SD cleanup and screen re-entry:
./tools/test_mqtt_ui.ps1 -Modes log-sync,log-close,log-home,log-reentry,error-report,late-events
# Focus on background SDK actions and captured form values:
./tools/test_mqtt_ui.ps1 -Modes subscribe-stall,publish-home,queued-publish,publish-qos0,publish-bounds,actions-repeat
# Focus on active storage waits, metadata queues and reconnect:
./tools/test_mqtt_ui.ps1 -Modes active-log-home,active-log-action,active-log-overflow,active-log-error-report,active-log-ui-drop,logged-lifecycle,pending-connect-refresh
# Focus on broker settings, errors and concurrent log warnings:
./tools/test_mqtt_ui.ps1 -Modes connection-mqtt,connection-wss,connection-uri-invalid,connection-uri-bounds,connection-profile-bounds,connection-confirmation,connection-refused,connection-subscription-rejected,connection-error-storage,connection-error-overflow
# Focus on SDK receive fragments and bounded ASCII views:
./tools/test_mqtt_ui.ps1 -Modes receive-zero-start,receive-binary,receive-cap,receive-topic-view,receive-invalid,receive-home,receive-soak
# Focus on profile reload, recovery and confirmation ownership:
./tools/test_mqtt_ui.ps1 -Modes profile-load-tls,profile-load-wss,profile-invalid,profile-wrong-type,profile-read-errors,profile-read-short,profile-save-after,profile-delete-after,profile-delete-handoffs,profile-pending-actions,profile-repeat
# Focus on changed cleartext drafts and edits restored to their original text:
./tools/test_mqtt_ui.ps1 -Modes connection-confirmation-collision-uri,connection-confirmation-collision-username,connection-confirmation-collision-password,connection-confirmation-edits,connection-confirmation
# Focus on socket/TLS/certificate diagnostics and empty SDK error reports:
./tools/test_mqtt_ui.ps1 -Modes connection-transport-error,connection-transport-socket,connection-transport-tls,connection-transport-verify,connection-transport-combined,connection-transport-empty,connection-transport-extremes
# Focus on actual SDK packet encoding/decoding with independent byte fixtures:
./tools/test_mqtt_ui.ps1 -Modes wire-connect,wire-subscribe,wire-publish-qos0,wire-publish-qos1,wire-publish-qos2,wire-publish-empty,wire-receive-small,wire-receive-zero-start,wire-receive-fragments,wire-receive-home,wire-receive-abandoned,wire-header-flags,wire-lengths
```

This Windows runner reuses the cached Debug LVGL library from `test_offline_ui.ps1`, builds with one job, and places compiler temporary files inside its workspace build directory. It compiles the actual MQTT app, `storage_io.c`, pinned SDK URI parser and `mqtt_msg.c` packet codec; set `IDF_PATH`, pass `-IdfPath`, or use `.idf-path` to locate ESP-IDF 5.4.2. Bracketed IPv6 validation uses the native platform's address parser; native task notifications and a controlled SDK service model provide stop/destroy/event gates. VFS paths map to real files under `build/mqtt-ui/`, with injected repair/open/flush/sync/close errors. No broker or physical card is contacted.

154 scenarios check disabled and stale actions, task/buffer/client/start errors, late SDK events, SDK stop/destroy ownership, active and shutdown file sync/close/error reporting, Home/re-entry, pending completion, first-error logging termination, receive assembly, connection validation/status, saved profiles and metadata privacy. A completed shutdown with a waiting UI timer must still reject disabled Connect/log/profile clicks and preserve the pending status. If a control refresh enables Connect before that timer runs, the next tap must recreate the required buffers and clear the old completion before starting a new client. The runner parses actual CSV rows and checks that credentials and payloads never appear. Shutdown storage-error cases preserve two earlier complete rows and stop further appends at the first failure.

The SDK model rejects action calls on the UI thread and can stall Subscribe/Publish or hold worker dispatch. These cases check captured topic/payload/QoS/retain values after edits, one pending action, disabled-click revalidation, Home/Disconnect during a call and client lifetime through its return, and queued cancellation before dispatch. API error/outbox-full and allocation failures recover without extra calls. Bounds cover empty and 512/513-byte payloads, four-byte UTF-8 characters and 127/128-byte ASCII topics. The QoS 0 model returns the SDK's successful zero ID only when explicit storage is requested; metadata is checked for QoS 0 and 2.

Filesystem redirects also reject calls on the UI thread. Active-write checks hold sync or close while pumping LVGL, clearing history, toggling logging off, queuing a publish, or leaving and re-entering. Metadata must be written before UI draining and remain complete when 12 receive events overflow the eight-entry history ring. A stalled first write followed by 20 more events must keep only that in-flight row and the newest eight pending rows, report 12 omitted entries, and preserve the warning at shutdown. The first storage error closes its file, disables further logging and reports once; tests leave while an active error callback waits, cancel a queued SDK action and recover on the next connection. These are native files and controlled VFS boundaries, not physical-card timing guarantees.

Sixteen connection scenarios cover all four schemes, captured transport/certificate-bundle settings, 25 invalid URIs, optional/default ports, valid bracketed IPv6, preserved WS/WSS paths/queries and the 255/256-byte URI boundary. Connect and Save Profile reject 65-byte ASCII, 65-byte mixed UTF-8 and 68-byte UTF-8 credentials, while accepted 64-byte values reach the SDK configuration/profile blob unchanged. A controlled LVGL clock checks confirmation expiry; Clear, changed connection fields, Disconnect and Home require a fresh cleartext confirmation. Structured SDK errors followed immediately by disconnect preserve the diagnosis, disable stale action taps and recover on a new session. Subscription rejection is distinguished from acknowledgment success. Connection errors also remain visible with SD failure, metadata overflow or history-drop warnings, and concurrent log rows are checked independently. Previous sources reproduce the misleading cleartext status, lost broker error, false subscription success, silently shortened credential input, hidden confirmation after Clear and insufficient URI validation. These checks do not exercise SDK MQTT packets or TLS.

Twenty-four profile scenarios use a bounded retained RAM store for `mqtt/profile`, with namespace/key/access checks and NVS handles checked at app boundaries. TLS/WSS reload preserves exact 64-byte ASCII/UTF-8 credentials, a masked password and the topic filter, without auto-connect or opt-in logging/retain. Cases cover overwrite, logical deletion/expiry, thirteen malformed blobs, wrong key type, read/open errors, a shorter second read, disappearance between reads, explicit repair, active/pending callback guards and confirmation handoffs. Faults before and after modeled set/erase effects check unconfirmed persistence and idempotent deletion retries; failed overwrite is allowed to reload either the old or replacement profile according to the injected effect. Seven regressions reproduce against the preceding application source.

Four additional confirmation scenarios use the real LVGL input events with three synthetic collisions in the preceding 32-bit connection fingerprint. Changing the URI, username or password must show a fresh warning without initializing a client; the next unchanged tap must capture the exact new settings. Nine unfocused edit/restore sequences cover direct replacement, typing/backspace and forward deletion across all three fields, even when the final text matches the first warning. All four cases fail against the preceding application source. The current app invalidates confirmation on each connection value-change event, retains the five-second window and keeps the pure clock checks for expiry and wraparound. This brings connection coverage to twenty scenarios.

Six further transport cases bring connection coverage to twenty-six scenarios. Socket-only, TLS-stack-only and certificate-flags-only failures must omit `ESP_OK`; combined failures must preserve every numeric field. An all-zero report explicitly lacks SDK details, and integer extremes check signed TLS formatting without negation overflow and preservation of all verification bits. The actual status is bounded to 191 bytes and must remain byte-for-byte unchanged through disconnect, late acknowledgments and Clear, with stale actions disabled. Explicit cleanup and a new session reset it. All six cases fail against the saved preceding application. The native model uses the pinned SDK's selected error fields; the firmware build checks their real declarations. No TLS handshake or certificate verification occurs in these tests.

The pinned SDK's simple NVS handle writes/erases immediately and its valid-handle commit currently returns success. The adapter still checks that the app calls commit and injects API-boundary errors, including an artificial commit failure, without promising rollback. It does not run the actual NVS engine or retain storage across processes. Cold reboot, flash-full behavior, power loss, physical erasure and device NVS latency require the hardware checklist.

Twelve receive scenarios inject the SDK's structured data events. They cover a topic-bearing empty first fragment followed by data at offset zero, ordinary continuations, empty and binary bodies, 512/513/1024-byte bounds, 127/128-byte and transformed topic views, invalid signed lengths/pointers, gaps/overlaps, total/ID/QoS/retain mismatches, no progress, integer boundaries and repeated completion. Rejected or connection-interrupted assemblies must not resume from a stale continuation, while a new first message recovers. Final fragments can complete during blocked SDK shutdown after Home; an abandoned message produces no CSV. Both history and independently read metadata must retain the first fragment's source and full byte count. The old source logs an empty topic for the valid empty-first-fragment sequence, reproducing the regression.

Twelve raw-receive copy scenarios compare exact binary bytes, every length 0-128, 129/512/513/1024-byte rejection, empty-first-fragment assembly, invalid continuations, latest-receive identity through draft edits/transmits, ring overflow, Home completion/abandonment, Clear before UI draining and connection confirmation. A real Byte Lab paste preserves exact Hex bytes. Twenty-five receive/copy/Home cycles require stable allocations and handles, with free-byte comparison accounting only for the measured display event-array padding described below. Copy never calls the SDK or writes a metadata row. Private mutations that copy ASCII replacements, expose incomplete bytes or restore cleared queued history fail these checks.

Ten prepared-byte scenarios check explicit paste without sending, the actual Byte Lab handoff, all 0-128 publish lengths, rejection of a 129-byte clipboard store, UTF-8/excess text preservation, captured bytes/topic/QoS/retain during edits, queued cancellation, Home during an SDK wait, stale cleanup clicks, confirmation/error retention and 25 stable paste/publish/Home cycles. The exhaustive length case has a 45-second deadline; other modeled cases retain 20 seconds. Private variants using string length for binary data, copying the later clipboard or converting a preview before enqueue are rejected.

Twenty-five repeated publish/receive/Home sessions, with and without metadata logging, must leave LVGL free space/allocation counts, native handles and the one standby worker unchanged. The logged run also checks 52 complete TX/RX rows across its warm-up and measured sessions. Fifty repeated Subscribe/Publish actions preserve the active UI allocation count after representative history scrolling and settled theme animations, then require exact free-space/allocation recovery after Home. Live resized text blocks can retain different small allocator tails, so their free-byte totals are compared after the widgets are released. Result checks wait for each unique modeled SDK ID to reach the actual UI timer. The adapter shuts the standby worker down only at process teardown. Previous sources reproduce early busy release during SD sync and SDK/filesystem calls on the UI thread. A source variant with buffer recreation but the old pending-status handling reproduces the stale completion over a new client. The [MQTT lifecycle guide](mqtt-console.md) describes the user-visible behavior and remaining hardware checks.

Fifty repeated fragmented receives also compare active UI allocation counts and exact memory/handle recovery after Home. Their warm-up and measured runs must produce 55 complete RX metadata rows without payload contents. These soak cases exercise the app's event contract with controlled callbacks. The packet cases below separately run the SDK codec; the client task, transport and TLS engine remain modeled or absent.

Thirteen packet scenarios compile the unmodified pinned `mqtt_msg.c` and its headers, with native allocation declarations and a fixed `0x1234` message-ID random source. The native protocol enum now matches the SDK's declarations. [Independent byte fixtures](../tests/mqtt_ui/wire_fixtures.py) follow the [MQTT 3.1.1 packet rules](https://docs.oasis-open.org/mqtt/mqtt/v3.1.1/os/mqtt-v3.1.1-os.html). Captured app Subscribe/Publish inputs must encode byte-for-byte as expected, including QoS 0/1/2, retain, an empty payload and exact UTF-8 bytes. A standalone CONNECT vector checks protocol/client-ID/credential framing. These checks validate codec inputs and output; they do not run the client outbox or establish delivery to a broker.

Literal empty/binary/duplicate-flag PUBLISH packets and independent long-topic/large-body fixtures run the SDK's topic, data, ID, QoS, retain and length decoders. Modeled dispatch follows the selected 3.1.1 fields from `deliver_publish()`, including a topic only on the first event, cumulative data offsets and the declared full payload size. The 1,017-byte topic fills the 1,024-byte first buffer with no payload; its offset-zero continuation must preserve the original topic and metadata. The app checks complete previews/CSV, capped bodies and completion or abandonment during Home. All 256 fixed-header byte values and eight one-to-four-byte remaining-length boundary fixtures check the codec's selected helpers. Retain-bit and topic-length mutations are detected, and the real decoded empty-first-fragment sequence reproduces the archived app's lost-topic regression. The actual SDK client read/dispatch loop, malformed full-packet handling, QoS acknowledgment exchanges, sockets and TLS are still unverified by these cases.

Twenty-five profile reload/delete/save/Home cycles compare exact LVGL free space, allocation counts, native handles and the one standby worker. Warm-up and measured cycles both end after Save/Home, so the comparison uses the same widget and allocator state. Every cycle closes NVS handles and releases app buffers while retaining the saved profile in the RAM model.

## MQTT client and broker fixture

```powershell
./tools/test_mqtt_network.ps1
# Focus on real QoS handshakes and the topic-filled receive buffer:
./tools/test_mqtt_network.ps1 -Modes publish-qos2,receive-qos2,receive-zero-start
# Focus on actual console previews, metadata and Home during a receive:
./tools/test_mqtt_network.ps1 -Modes app-console,app-zero-start,app-fragments,app-home,app-abandoned,app-soak
# Require real broker acknowledgments before the SDK action API returns:
./tools/test_mqtt_network.ps1 -Modes app-early-subscribe,app-early-subscribe-rejected,app-early-publish-qos1,app-early-publish-qos2
# Hold real file calls while receiving, then cancel a pending publish with Home:
./tools/test_mqtt_network.ps1 -Modes app-log-sync-home,app-log-close-home,app-log-overflow
# Report one storage error, retain cleanup ownership and reconnect successfully:
./tools/test_mqtt_network.ps1 -Modes app-log-open-error,app-log-flush-error,app-log-sync-error,app-log-close-error,app-log-active-error,app-log-home-error
# Copy exact broker bytes and reject a newer oversized payload:
./tools/test_mqtt_network.ps1 -Modes app-copy-empty,app-copy-binary,app-copy-fragments,app-copy-oversize
# Complete Byte Lab byte-publish/receive round trips:
./tools/test_mqtt_network.ps1 -Modes app-paste-qos0,app-paste-qos1,app-paste-qos2,app-paste-empty
# Compile without opening sockets:
./tools/test_mqtt_network.ps1 -BuildOnly
```

This Windows runner compiles unmodified ESP-IDF 5.4.2 `mqtt_client.c`, `mqtt_msg.c`, `mqtt_outbox.c`, the URI parser and TCP transport dispatch with their real public/private headers. It builds standalone-client and actual-console executables; the latter includes `mqtt_tool.c`, `storage_io.c` and the cached Debug LVGL library from `test_offline_ui.ps1`. Native services provide recursive locks, event bits, tasks and the SDK's one-entry event loop; a loopback-only TCP endpoint uses real sockets. The [Python broker fixture](../tests/mqtt_network/run.py) independently parses/builds packets, checks exact bytes and retains SHA-256 byte transcripts under `build/mqtt-network/`. It uses disposable fixture credentials and contacts only `127.0.0.1`.

Sixteen cases verify CONNECT framing and authentication refusal, rejected SUBACK, retained/UTF-8 QoS 0/1/2 publishes, an empty publish, empty/binary/duplicate-flag receives, a 1,017-byte topic with an empty first fragment and an offset-zero continuation, and a 1,024-byte binary payload with socket reads capped at 17 bytes. Real SDK dispatch supplies every receive offset/topic/length/flag. The broker checks PUBACK and both directions of the PUBREC/PUBREL/PUBCOMP exchange before sending a completion marker. Invalid QoS=3 closes the connection without delivery; an interrupted 2,048-byte publish reports a transport error, remains incomplete and receives no acknowledgment. A 25-session soak combines subscribe, publish, fragmented QoS 2 receive and cleanup.

Thirty-one app cases run actual LVGL actions through the same unmodified SDK client. They check the two-tap cleartext confirmation, captured credentials/filter/payload, all three QoS modes, retain/logging choices, binary/empty/capped previews, the topic-filled first buffer and broker/subscription refusal. Every CSV row is independently parsed for topic, direction, QoS, retain, full payload size and outcome; credentials and payload bodies must be absent. Home detaches within 100 ms while a 2,048-byte receive waits on the socket. Re-entry stays STOPPING with actions disabled and the password cleared until cleanup finishes. Completing the remaining wire bytes logs one receive; closing the stream leaves no incomplete receive row. The 25-session app soak compares exact LVGL free bytes/allocation counts and native handle counts after closed screens.

Four early-ACK cases yield in the native recursive-mutex port after the SDK unlocks its action API but before the worker regains control. Only real broker packets dispatch the acknowledgment. The app must retain subscription success/refusal and QoS 1/2 publish success after action completion. These four cases fail against the previous source because its queue/request status overwrites the ACK; a private variant restoring the old offset-zero first-fragment predicate also loses the topic-filled-buffer receive. No production SDK source is modified for these controls.

Four raw-copy app cases compare the shared clipboard with independently authored empty/binary/fragmented broker payloads before a completion marker can replace the saved receive. The fragmented case uses a 1,017-byte topic to fill the SDK's 1,024-byte input buffer, forcing an empty first data event followed by contiguous payload events of at most 17 bytes until all 128 raw bytes arrive; capped socket reads alone do not guarantee separate SDK data events. The original topic preview, QoS/retain and full payload size must remain correct. A newer 129-byte message disables copying without replacing a valid clipboard. Byte transcripts and exact metadata rows prove copying adds no network exchange or payload export.

Four byte-publish cases run the actual Byte Lab Copy -> MQTT Paste/Publish -> receive Copy -> Byte Lab Paste workflow. Independent broker bytes require 128 original bytes at QoS 0/1/2 and a valid empty message, with the shared clipboard replaced after paste to prove draft independence. They verify 42 packet records, 12 metadata-only CSV rows and exact final Hex text without production SDK changes.

Nine storage cases keep the real client and console running while native file boundaries wait or fail. During held sync/close, the SDK still receives and acknowledges traffic; Home returns within 100 ms, re-entry remains disabled and a pending second publish is cancelled before dispatch. Twenty retained QoS 1 receives plus a completion marker overflow the eight pending metadata slots while one TX write waits. Independent CSV checks require the last seven burst rows and marker, plus the in-flight TX row; both active and disconnected status report 13 omitted entries. One-shot open/flush/sync/close errors disable logging, report once off the UI thread after file close and prevent further appends in that session. Flush/sync/close injections perform the real operation before reporting EIO, so a complete TX row can remain on disk while the UI correctly reports unconfirmed persistence. Held error callbacks preserve busy ownership through Home/re-entry, including after the client and app buffers are freed during shutdown. Each error case then starts a second session that writes all three expected rows with stable resources. These are controlled native boundary faults, not physical SD faults.

Pool tracing identified a retained renderer allocation that can change raw free space by 24 bytes: the display event array requests 16 bytes but TLSF allocates 24 or 48 bytes. The app soak compares exact free space after accounting for this array's measured padding, with unchanged allocation/event counts, capacity and handles plus an allocator integrity check. It reports the raw free-space range separately; other heap changes fail. Single-session cases have a 40-second process deadline and multiple-session cases have 150 seconds. Per-action UI and cleanup deadlines remain enforced. Timeout logs preserve partial output whether the native Python returns text or bytes.

Standalone sessions release every counted allocation, transport, task and socket. App sessions retain one standby cleanup worker; process teardown releases it and requires all counters to be zero. Native thread handles explicitly join before client destruction, including the SDK STOPPED event wait; this keeps its final task statements alive and strengthens that lifetime boundary without verifying board stop/destroy scheduling. Process handles compare with the first fully closed session because WinSock/CRT initialization retains some process-wide handles. Standalone clients use a one-second network timeout; the console keeps its production ten-second timeout and configuration. Both disable automatic reconnect. TLS/WebSocket are unavailable in this native port, and app integration uses an absent-profile NVS boundary. ESP-IDF event-loop/FreeRTOS timing, DNS, TLS/WSS, flash NVS, real Wi-Fi/SD faults and both panels remain unverified.

## Hardware evidence

Hardware changes also need the exact panel, firmware commit, wiring, power source, initial/final System diagnostics, logs, measured result, and corresponding [hardware smoke checklist](hardware-smoke-checklist.md) update. A USB/UI observation is not proof of voltage, timing, isolation, or high-impedance release; use the correct instrument.

## Offline and peripheral UI

The full run and `./tools/test_offline_ui.ps1 -I2cOnly` both run the gas detector unit test and the [BME688](bme688.md) app with real LVGL and the Bosch driver. A simulated I2C bus and 100 Hz scheduler check identity before writes, reset failure and minimum delay, a stuck mode during setup and sampling, calibration and alert retention, recovery, address changes, recalibration and Home. The app allows 100 ms per callback to start transactions. An in-flight transfer retains its own 50 ms timeout. Electrical timing and sensor accuracy still require hardware.

For Electronics, Byte Lab, Subnet Lab, and Resistor Lab, `./tools/test_offline_ui.ps1 -Snapshots` optionally runs the real LVGL widgets on the host, checks keyboard/input behavior and 100 open/close cycles per app, and writes PPM previews under `build/offline-ui/`. It also checks the shared byte clipboard and runs SPI Console with a driver adapter, verifying draft-only paste, malformed/overlong input rejection, exact transmitted bytes, cleanup, and another 100 lifecycle cycles. No physical pins are used. It requires the downloaded managed LVGL sources, a native C compiler, CMake, and Ninja. This does not replace physical panel/touch or electrical checks. The Subnet Lab reference test uses Python's standard-library `ipaddress` module to independently check 2,112 cases across all IPv4 prefix lengths.

Use `./tools/test_offline_ui.ps1 -SpiOnly -Snapshots` for the focused SPI editor/receive-copy checks and eight reopen cycles. This mode requires the cached LVGL library and inspects the build plan to refuse rebuilding it. Builds run with one job. The checks include actual hex keys/cursor/backspace, no-send Done/Cancel, independent draft/result clearing, invalid/Unicode/excess-length retention through immediate Home, one- and 32-byte bounds, RX differing from TX, original setting retention, stopped/Home copy without bus activity, driver failure after writing RX, and a real Byte Lab Float32 handoff. This focused run, a host release-mode syntax check and the 2026-09-29 single-job firmware build passed. Initial ST7121 editor/transfer/copy checks are recorded in the hardware checklist; electrical and broader panel validation remain open.

Use `./tools/test_offline_ui.ps1 -I2cOnly -Snapshots` for the I2C saved-read panel and actual Byte Lab handoff. It follows the same cached-library, single-job limits and checks all lengths 1-32, raw byte extremes, buffer ownership, invalid lengths, source identity, failed-read/clear invalidation, pre-action callback invocation, disabled-button revalidation, signed/Float32 decoding and eight reopen cycles. This mode exercises the panel without the legacy I2C screen. The [core command reference](#core-command-reference) includes the independent `i2c_register_test` transaction adapter; CI also runs its 192 bounded-read combinations and transaction/cleanup faults. Native checks and the 2026-09-29 single-job firmware build pass. ST7121 covers initial empty-bus scan/read, length/Watch controls and Home teardown. Known-device reads, confirmation/CSV faults, shared-pin electrical transitions and the second panel remain pending.

The Byte Lab reference test compares 4,096 signed/Float32 payloads in both byte orders with Python's standard-library decoders. Its encoder reference checks 7,272 integer/Float32/order cases using integer serialization and exact rational rounding. Modbus independently checks the rendered unsigned/signed/Float32 values for 4,096 register/order cases. Resistor Lab checks all 1,056 supported EIA-96 index/multiplier pairs against independently generated preferred values. On platforms with a separate math library, link Electronics, Byte Lab, Modbus, NTP, and Resistor Lab calculation tests with `-lm`, as CI does.

The shared IPv4 parser checks 1,024 octet-position cases plus malformed addresses and output clearing. It enforces the same full decimal syntax on the host and tablet, independently of the socket library's address parser.

## Serial and RTU UI

`./tools/test_modbus_rtu_ui.ps1 -Snapshots` checks the offline RTU Frames app using the cached Debug LVGL host library. This small Windows build compiles sequentially, starts no workers or hardware, and refuses to rebuild a missing library. It covers clipboard bytes, reply decoding, invalid input, keyboard behavior, retained Unicode/excess-length drafts, popup cleanup, and eight lifecycle cycles. Its pure companion checks CRCs against an independent polynomial calculation and compares TCP/RTU PDU decoding. See [RTU Frames](modbus-rtu.md).

`./tools/test_uart_ui.ps1 -Snapshots` runs the actual Serial terminal with real LVGL and focused Windows UART/GPIO/allocation adapters. It verifies exact transmitted bytes and suffixes, 256-byte limits, invalid/Unicode draft retention, history wrap/replay, clipboard paste without traffic, partial/failing writes, RX display, keyboard behavior, allocation failure, TX drain bounds, and 100 UART/RS-485 lifecycle cycles. PPMs go under `build/uart-ui/`; no physical pins or SD writes are used. The pure `uart_data` tests cover every message length and suffix choice plus bounded history formatting. See [Serial terminal](serial-terminal.md).

The Serial runner also checks bounded RX capture across reads, freeze/Stop/Home tails, 128-byte limits, read/drain failures, source identity, and a real-widget RTU request/Serial reply/Byte Lab clipboard round trip. Add `-Quick` for all functional checks and eight lifecycle cycles. It compiles with one job, reuses the cached Debug LVGL library, and refuses to rebuild a missing library automatically. This quick mode and the 2026-09-29 firmware build passed; ST7121 passed an empty capture and original-link retention, while wired traffic and broader hardware checks remain pending.

`./tools/test_serial_log_ui.ps1 -Snapshots` exercises the saved serial log viewer and parser against actual generated files under `build/serial-log-ui/`. It checks row identity through filters/pages, exact Hex/ASCII copy, oversized rejection, immutable files, empty/truncated logs, both allocation failures, inspector handoff and eight lifecycle cycles. The only service adapters are heap allocation and Windows CRT spellings. This serial build requires the cached Debug LVGL library and never rebuilds it or starts workers; firmware/physical validation remains separate.

## Network fixtures and UI

`python tools/test_resolver_dispatch.py --compiler <C-compiler>` compiles normalized snapshots of the complete shared resolver, its header and a deterministic core-dispatch/clock/SDK fixture. Eight cases at each of one-address and four-address capacities provide sixteen checks. Expired queued callbacks must invoke no DNS API, including when the caller has not resumed to detach. A lookup at one microsecond before expiry still succeeds; at/after expiry it returns timeout without publishing addresses. Tests also cover detached callback IDs during slot reuse, an expired lookup alongside a live lookup, address-copy canaries and 25 expired/fresh retry pairs per capacity. Ten preceding-source controls fail semantically. SDK types, locks and dispatch order are controlled; no scheduler, network, socket or UI is executed. `--resolver-source` selects a preceding source and `--output` selects an evidence directory. Linux CI retains `resolver-dispatch-logs` for 14 days, including available failure evidence. The existing 68 native Diagnostics and 79 actual-SDK/loopback HTTP checks cover integration separately.

`./tools/test_network_ping.ps1` compiles the actual Network Diagnostics ping loop with deterministic socket/clock adapters: 46 cases with IPv6 off and 74 with IPv6 on. It covers absolute probe/run deadlines under silence and continuous unrelated traffic, late/empty/retry reads, framing/source/checksum/payload validation, IPv4 options, old-run replies, interrupted I/O, setup/transfer faults, ten cancellation points and single socket cleanup. It requires native Clang, uses no raw socket or external network, and writes logs under `build/network-ping/`; the release workflow runs both configurations. DNS and actual lwIP packet delivery remain separate. See [Network Diagnostics](network-diagnostics.md).

`./tools/test_network_ui.ps1` checks the actual Diagnostics app, shared resolver and LVGL using native Windows threads and synthetic DNS/ping/mDNS services. It requires native Clang, CMake/Ninja and the cached Debug LVGL library, which it never rebuilds. Its 34 scenarios run with both one-address and four-address DNS configurations: lookup/cache/failure/timeout, bounded answer copies, two concurrent clients, Cancel/Home and stale callbacks, original target after edits, pending completion, mDNS ownership through query/result cleanup, failed task creation, retained excess input, disconnected/refresh behavior and 25 lifecycles with unchanged UI allocation and Windows handle counts. It checks all five buttons fit their action row. Use `-Modes home-dns,mdns-cleanup,resolver-concurrent`; logs and PPMs go under `build/network-ui/`. The native CI job runs both complete configurations and retains `ci.log` plus their case logs. These 68 checks use no raw socket, external DNS or tablet and do not establish physical cancellation latency or resolver-table recovery.

On Windows, `./tools/test_modbus_network.ps1` tests the actual Modbus app against a loopback-only Python fixture using real LVGL, sockets, and threads. Its 24 scenarios cover input preservation/rejection, read functions, 32-bit views, fragmented and invalid responses, confirmation gates, timeout/cancellation, and repeated resource cleanup. Seven delayed-start scenarios hold the native thread before entering the actual worker and advance its controlled monotonic clock. Expired reads/probes must create no socket; remaining time is shared with I/O, duration includes the wait, and Stop/Home cannot release busy ownership early. Twenty-five timeout/retry pairs check fresh budgets, independent peer request counts and stable native handles/LVGL memory after closing the UI. All seven delayed-start controls fail against the preceding app. The native adapters do not emulate ESP-IDF/lwIP or verify physical Wi-Fi timing.

Use `-Modes ui,views` to check layouts and saved-reply interpretations; rendered PPMs go under `build/modbus-network/`. `-ToolSource` selects a preceding app source for regression controls, and `-Output` selects an evidence directory. The runner compiles normalized source snapshots and executes its copied Python fixture, recording source/library/executable hashes, compiler/result logs and per-scenario peer request bytes. CI runs the complete suite after the existing LVGL checks and retains `modbus-network-logs` for 14 days, including available failure evidence. It uses the same native build tools plus Python and reuses the offline LVGL build, creating it if missing.

`./tools/test_device_network.ps1` uses the same Windows host setup for NTP Lab, Wake-on-LAN, and UDP Console. Its 56 scenarios cover invalid input without network activity, exact packet contents, Byte Lab/UDP clipboard round trips, oversized/wrong-peer replies, source-port conflicts, confirmation/cancellation, allocation failure, and repeated resource cleanup. Seventeen delayed-start cases hold the native worker before entry and control the modeled monotonic clock: expired requests send no packets, live requests retain only their remaining budget, displayed duration includes scheduling, and Stop/Home retain ownership through cleanup. Each app completes 25 expired-request/fresh-retry pairs with stable closed-screen LVGL allocation and native handle counts. All seventeen controls fail semantically against the preceding app sources. These checks execute actual application code, LVGL and loopback sockets; they do not execute the ESP-IDF scheduler or physical Wi-Fi.

Use `-Modes udp-clipboard,udp-echo,udp-home` to select cases, `-SourceDirectory` to select the three app sources for regression controls, and `-Output` to select an evidence directory. The runner compiles normalized source snapshots and executes the copied Python fixture, retaining input/library/executable hashes, compile/result logs, per-scenario peer request bytes and rendered PNGs under `build/device-network/`. CI runs the complete suite after Modbus, retains `device-network-logs` for 14 days including available failure evidence, and allows 25 minutes for the native job. See [Device and network tools](device-network-tools.md) and [UDP Console](udp-console.md) for manual PC fixtures and remaining hardware validation.

For HTTP Console hardware checks, run `python tools/http_test_server.py --bind <PC-LAN-IPv4> --port 18080 --mode echo` and enter `http://<PC-LAN-IPv4>:18080/` on the tablet. All methods operate on synthetic data; the fixture does not read or change files or forward requests. Its console logs omit headers, bodies and URL queries. Modes `large`, `redirect`, `short`, `silent`, `slow-headers` and `stream` exercise the preview cap, disabled redirects, incomplete bodies, and waiting/streaming peers. `informational` separates 103/100 replies from a final 200; `trailers` trickles a trailer after body `OK`. `--seconds` controls waits/trickling (0-60); `--interval` controls trickled headers/chunks/trailers. Stop each fixture with Ctrl+C before switching modes. It binds loopback unless explicitly given a LAN address. `python tests/http_fixture_test.py` independently checks all nine modes using Python's standard-library HTTP client and raw loopback sockets; it validates the fixture, not the tablet implementation.

`./tools/test_http_network.ps1` checks the actual HTTP Console, guarded transport, pinned ESP-IDF 5.4.2 HTTP client/parser and real LVGL against loopback sockets. It needs the source SDK checkout in `.idf-path` or `IDF_PATH`, Windows/native Clang, CMake/Ninja and the cached Debug LVGL library; it never rebuilds that library. Its 79 scenarios cover all four methods and exact bodies, Unicode byte-limit rejection and exact UTF-8 transmission, confirmation expiry/cancellation, original request identity after form edits and Home, preview replacement only after confirmed SEND, worker/transport allocation failure, previews, redirects, malformed/oversized/exactly-8-KiB headers and trailers, byte fragmentation, separated/coalesced/incomplete informational replies, unsupported upgrades, invalid/unfinished chunks, real EOF versus timeout, bodyless 204/304, silent peers, Cancel/Home, four transport trickle deadlines and 25 repeated request/app lifecycles after warmup. Every completed case checks that files, sockets, tasks, request allocations and tracked SDK allocations are released. Use `-Modes informational,trailers,cancel-trailers,deadline-trailers` for selected checks; PPMs go under `build/http-network/`. Host TLS fails closed and never sends cleartext; verified TLS, real Wi-Fi/DNS, physical panel and FAT/SD behavior still require the [HTTP hardware checks](http-console.md#hardware-validation).

The fixture waits for both worker teardown and UI consumption of the result within its existing 18-second deadline. A private prior-transport control injects one 240 ms display delay: the old fixed 220 ms wait fails with a pending UI result, while the bounded completion wait passes with all resources released.

The 18 logging cases run the actual `storage_io.c` repair and durable-sync code against files under `build/http-network/storage-<mode>/HTTP/`. Python independently parses each CSV, checks method/status/body counts against the peer and verifies query/fragment/header/body redaction and quote/comma escaping. Cases cover opt-in/reset, all methods, partial-header/row repair, partial writes and directory/repair/open/flush/sync/close errors, success/error/cancel/deadline log reporting, pending errors consumed by SEND/CLEAR, and Home/form edits during a blocked sync. Storage faults must be reported once on the UI thread and turn logging off; busy ownership must last through file closure. Use `-Modes log-success,log-write,log-incomplete-sync,log-busy` for these checks. The adapter maps VFS paths and injects file errors; it does not emulate a physical card.

Pending-result scenarios deliberately let the worker finish without running the UI timer. CLEAR must consume the waiting result so the next tick cannot restore its preview; a stale WORKING tap must display the result without arming or starting another request. Storage failures still report once and disable logging through either action. The confirmation scenario checks that CLEAR dismisses an armed plain-HTTP send, and the blocked-sync case checks that CLEAR cannot release active storage ownership. Use `-Modes pending-clear,pending-send,log-pending-clear,log-pending-error,gates,log-busy` for these cases.

Fourteen resolver scenarios use a separate thread for synthetic core dispatch and DNS replies. They cover cached/delayed/failed lookups, queue/memory errors, Cancel before dispatch and during lookup, stale dispatch/replies during the next request, the ten-second connect timeout, a shortened direct transport deadline, original HTTP Host/TLS-name preservation and IPv6 address formatting. HTTP peers remain real loopback sockets; DNS replies are controlled by the adapter, which does not compile the SDK's UDP DNS engine. TLS still fails closed and IPv6 cases do not establish a native IPv6 socket connection. Use `-Modes dns-cached,dns-delayed,dns-cancel,dns-queued-next,dns-late,dns-budget,dns-tls` for selected checks.

`python tests/dns_fixture_test.py` runs fourteen independent real-loopback checks of the [controlled UDP DNS fixture](dns-fixture.md), including wire fields, EDNS, bounds, malformed packets, reply timing, a bounded delay queue, shutdown, redacted logs and a resolved HTTP echo exchange. The release workflow runs these alongside the HTTP fixture checks. For later tablet tests, explicitly bind the fixture to the PC's test-LAN address on UDP port 53 and configure that LAN's DHCP DNS setting manually; the fixture supplies delayed/dropped/error answers under `fixture.test`. Device DNS/TLS checks remain open.
