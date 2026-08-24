function Invoke-Hz11AllocatorMatrixBuild {
    if (-not (Test-Path $Hz11Root)) {
        throw "HZ11 root not found; cannot build HZ11 matrix executable: $Hz11Root"
    }
    $Hz11Sources = @(
        (Join-Path $Hz11Root "src\hz11_size_class.c"),
        (Join-Path $Hz11Root "src\hz11_sys_alloc.c"),
        (Join-Path $Hz11Root "src\hz11_thread_cache.c"),
        (Join-Path $Hz11Root "src\hz11_public_entry.c"),
        (Join-Path $Hz11Root "src\hz11_span.c"),
        (Join-Path $Hz11Root "src\hz11_live_footprint.c")
    )
    $Hz11TransferSources = $Hz11Sources + @(
        (Join-Path $Hz11Root "src\hz11_transfer_cache.c"),
        (Join-Path $Hz11Root "src\hz11_alloc_diag.c")
    )
    $missing = $Hz11TransferSources | Where-Object { -not (Test-Path $_) }
    if ($missing.Count -gt 0) {
        throw "HZ11 source missing: $($missing -join ', ')"
    }

    foreach ($variant in @(
        @{
            Name = "hz11_span"
            Output = "bench_mixed_ws_hz11_span.exe"
            Sources = $Hz11Sources
            ExtraFlags = @()
        },
        @{
            Name = "hz11_span_transfer"
            Output = "bench_mixed_ws_hz11_span_transfer.exe"
            Sources = $Hz11TransferSources
            ExtraFlags = @("/DHZ11_TRANSFER_CENTRAL_SPAN=1")
        },
        @{
            Name = "hz11_span_transfer_fine128_win"
            Output = "bench_mixed_ws_hz11_span_transfer_fine128_win.exe"
            Sources = $Hz11TransferSources
            ExtraFlags = @(
                "/DHZ11_TLS_FASTPATH=1",
                "/DHZ11_CACHE_BYTE_ACCOUNTING=0",
                "/DHZ11_CACHE_SOA=1",
                "/DHZ11_TRANSFER_STATS=0",
                "/DHZ11_TRANSFER_CENTRAL_SPAN=1",
                "/DHZ11_CURRENT_SPAN_THREAD_EXIT=1",
                "/DHZ11_CENTRAL_CAP=65536",
                "/DHZ11_TRANSFER_BATCH=32",
                "/DHZ11_FINE_SIZE_CLASSES=1",
                "/DHZ11_FINE_LINEAR_MAX=128u"
            )
        },
        @{
            Name = "hz11_span_diag"
            Output = "bench_mixed_ws_hz11_span_diag.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_tlsfast"
            Output = "bench_mixed_ws_hz11_span_tlsfast.exe"
            Sources = $Hz11Sources
            ExtraFlags = @("/DHZ11_TLS_FASTPATH=1")
        },
        @{
            Name = "hz11_span_cache256"
            Output = "bench_mixed_ws_hz11_span_cache256.exe"
            Sources = $Hz11Sources
            ExtraFlags = @("/DHZ11_CACHE_CAP=256")
        },
        @{
            Name = "hz11_span_cache256_bumpbatch16"
            Output = "bench_mixed_ws_hz11_span_cache256_bumpbatch16.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=256",
                "/DHZ11_SPAN_BUMP_BATCH=1",
                "/DHZ11_SPAN_BUMP_BATCH_COUNT=16"
            )
        },
        @{
            Name = "hz11_span_cache256_bumpbatch16_diag"
            Output = "bench_mixed_ws_hz11_span_cache256_bumpbatch16_diag.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=256",
                "/DHZ11_SPAN_BUMP_BATCH=1",
                "/DHZ11_SPAN_BUMP_BATCH_COUNT=16",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_CLASS_DIAG=1",
                "/DHZ11_MATRIX_ATTRIB_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache256_returnedrange"
            Output = "bench_mixed_ws_hz11_span_cache256_returnedrange.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=256",
                "/DHZ11_RETURNED_PUSH_RANGE=1"
            )
        },
        @{
            Name = "hz11_span_cache256_returnedrange_diag"
            Output = "bench_mixed_ws_hz11_span_cache256_returnedrange_diag.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=256",
                "/DHZ11_RETURNED_PUSH_RANGE=1",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_CLASS_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache256_returnedrange32"
            Output = "bench_mixed_ws_hz11_span_cache256_returnedrange32.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=256",
                "/DHZ11_RETURNED_PUSH_RANGE=1",
                "/DHZ11_RETURNED_PUSH_RANGE_CHUNK=32"
            )
        },
        @{
            Name = "hz11_span_tlsfast_cache256"
            Output = "bench_mixed_ws_hz11_span_tlsfast_cache256.exe"
            Sources = $Hz11Sources
            ExtraFlags = @("/DHZ11_TLS_FASTPATH=1", "/DHZ11_CACHE_CAP=256")
        },
        @{
            Name = "hz11_span_cache256_diag"
            Output = "bench_mixed_ws_hz11_span_cache256_diag.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=256",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache256_matrixattrib"
            Output = "bench_mixed_ws_hz11_span_cache256_matrixattrib.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=256",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_MATRIX_ATTRIB_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache512"
            Output = "bench_mixed_ws_hz11_span_cache512.exe"
            Sources = $Hz11Sources
            ExtraFlags = @("/DHZ11_CACHE_CAP=512")
        },
        @{
            Name = "hz11_span_cache512_diag"
            Output = "bench_mixed_ws_hz11_span_cache512_diag.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache512_matrixattrib"
            Output = "bench_mixed_ws_hz11_span_cache512_matrixattrib.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_MATRIX_ATTRIB_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache512_classdiag"
            Output = "bench_mixed_ws_hz11_span_cache512_classdiag.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_CLASS_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache512_classbatch"
            Output = "bench_mixed_ws_hz11_span_cache512_classbatch.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_RETURNED_REFILL_BATCH=1",
                "/DHZ11_RETURNED_REFILL_BATCH_MIN_CLASS=4",
                "/DHZ11_RETURNED_REFILL_BATCH_COUNT=32"
            )
        },
        @{
            Name = "hz11_span_cache512_classbatch16"
            Output = "bench_mixed_ws_hz11_span_cache512_classbatch16.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_RETURNED_REFILL_BATCH=1",
                "/DHZ11_RETURNED_REFILL_BATCH_MIN_CLASS=4",
                "/DHZ11_RETURNED_REFILL_BATCH_COUNT=16"
            )
        },
        @{
            Name = "hz11_span_cache512_classbatch16_4_7"
            Output = "bench_mixed_ws_hz11_span_cache512_classbatch16_4_7.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_RETURNED_REFILL_BATCH=1",
                "/DHZ11_RETURNED_REFILL_BATCH_MIN_CLASS=4",
                "/DHZ11_RETURNED_REFILL_BATCH_MAX_CLASS=7",
                "/DHZ11_RETURNED_REFILL_BATCH_COUNT=16"
            )
        },
        @{
            Name = "hz11_span_cache512_classbatch16_matrixattrib"
            Output = "bench_mixed_ws_hz11_span_cache512_classbatch16_matrixattrib.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_RETURNED_REFILL_BATCH=1",
                "/DHZ11_RETURNED_REFILL_BATCH_MIN_CLASS=4",
                "/DHZ11_RETURNED_REFILL_BATCH_COUNT=16",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_MATRIX_ATTRIB_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache512_classbatch16_coldskip"
            Output = "bench_mixed_ws_hz11_span_cache512_classbatch16_coldskip.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_RETURNED_REFILL_BATCH=1",
                "/DHZ11_RETURNED_REFILL_BATCH_MIN_CLASS=4",
                "/DHZ11_RETURNED_REFILL_BATCH_COUNT=16",
                "/DHZ11_RETURNED_REFILL_COLD_SKIP=1",
                "/DHZ11_RETURNED_REFILL_COLD_SKIP_BUDGET=8"
            )
        },
        @{
            Name = "hz11_span_cache512_classbatch16_coldskip_matrixattrib"
            Output = "bench_mixed_ws_hz11_span_cache512_classbatch16_coldskip_matrixattrib.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_RETURNED_REFILL_BATCH=1",
                "/DHZ11_RETURNED_REFILL_BATCH_MIN_CLASS=4",
                "/DHZ11_RETURNED_REFILL_BATCH_COUNT=16",
                "/DHZ11_RETURNED_REFILL_COLD_SKIP=1",
                "/DHZ11_RETURNED_REFILL_COLD_SKIP_BUDGET=8",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_MATRIX_ATTRIB_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        },
        @{
            Name = "hz11_span_cache512_classbatch_diag"
            Output = "bench_mixed_ws_hz11_span_cache512_classbatch_diag.exe"
            Sources = $Hz11Sources
            ExtraFlags = @(
                "/DHZ11_CACHE_CAP=512",
                "/DHZ11_RETURNED_REFILL_BATCH=1",
                "/DHZ11_RETURNED_REFILL_BATCH_MIN_CLASS=4",
                "/DHZ11_RETURNED_REFILL_BATCH_COUNT=32",
                "/DHZ11_ENABLE_HOT_COUNTERS=1",
                "/DHZ11_SPAN_RETURNED_DIAG=1",
                "/DHZ11_CLASS_DIAG=1",
                "/DHZ_BENCH_HZ11_SUMMARY=1"
            )
        }
    )) {
        $Hz11Output = Join-Path $OutDir $variant.Output
        $Hz11Args = @(
            "/nologo",
            "/O2",
            "/DNDEBUG",
            "/std:c11",
            "/W3",
            "/MD",
            "/DHZ_BENCH_USE_HZ11=1",
            "/DHZ11_CLASSIFY_SPAN=1",
            "/DHZ_BENCH_DISABLE_REALLOC=1",
            "/I$Hz11Root\include",
            "/I$Hz11Root\src"
        )
        $Hz11Args += $variant.ExtraFlags
        $Hz11Args += $variant.Sources
        $Hz11Args += $CompareSource
        $Hz11Args += "psapi.lib"
        $Hz11Args += "/Fe:$Hz11Output"
        Write-Host "[hz11-win] building $($variant.Output)"
        & $Compiler.Source @Hz11Args
        if ($LASTEXITCODE -ne 0) {
            throw "HZ11 mixed_ws build failed for $($variant.Name) with exit code $LASTEXITCODE"
        }
    }
}
