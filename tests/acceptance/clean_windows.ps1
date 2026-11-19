# Paste this block into Windows PowerShell from the extracted ZIP directory.
& {
    $ErrorActionPreference = 'Stop'
    $root = (Get-Location).Path
    $cli = Join-Path $root 'exe_cli\wpsrecorder_cli.exe'
    if (!(Test-Path -LiteralPath $cli -PathType Leaf)) { throw 'Open PowerShell in the extracted ZIP directory.' }
    $out = (New-Item -ItemType Directory -Path (Join-Path $root ('check-' + (Get-Date -Format yyyyMMdd-HHmmss)))).FullName
    Add-Type -AssemblyName System.Windows.Forms
    Add-Type -AssemblyName System.Drawing
    if ([Windows.Forms.Screen]::AllScreens.Count -ne 1) { throw 'Prepare a single display with synthetic-only content.' }
    $form = New-Object System.Windows.Forms.Form
    $form.Text = 'wpsrecorder clean Windows fixture'
    $form.FormBorderStyle = [Windows.Forms.FormBorderStyle]::None
    $form.WindowState = [Windows.Forms.FormWindowState]::Maximized
    $form.TopMost = $true
    $label = New-Object System.Windows.Forms.Label
    $label.Text = 'wpsrecorder synthetic test window'
    $label.Dock = 'Fill'
    $label.TextAlign = 'MiddleCenter'
    $label.Font = New-Object System.Drawing.Font('Segoe UI', 20)
    $form.Controls.Add($label)
    $timer = New-Object System.Windows.Forms.Timer
    $timer.Interval = 200
    $timer.Add_Tick({
        if ($label.BackColor -eq [Drawing.Color]::Red) { $label.BackColor = [Drawing.Color]::Lime }
        else { $label.BackColor = [Drawing.Color]::Red }
    })
    $calls = New-Object 'System.Collections.Generic.List[object]'
    $backgroundStarted = $false
    $failure = $null
    $formats = @('mp4', 'mov', 'avi', 'flv')
    function Call-Wps([string]$name, [string]$arguments, [int]$timeoutSeconds = 22) {
        if ($form.IsDisposed -and $name -ne 'stop') { throw 'The test window was closed.' }
        $info = New-Object System.Diagnostics.ProcessStartInfo
        $info.FileName = $cli
        $info.Arguments = $arguments
        $info.WorkingDirectory = Split-Path -Parent $cli
        $info.UseShellExecute = $false
        $info.CreateNoWindow = $true
        $info.RedirectStandardOutput = $true
        $info.RedirectStandardError = $true
        $info.EnvironmentVariables['PATH'] = "$env:SystemRoot\System32;$env:SystemRoot"
        foreach ($key in @('QT_PLUGIN_PATH', 'QT_QPA_PLATFORM', 'QML2_IMPORT_PATH')) {
            $info.EnvironmentVariables.Remove($key)
        }
        $process = [Diagnostics.Process]::Start($info)
        try {
            $until = [DateTime]::UtcNow.AddSeconds($timeoutSeconds)
            while (!$process.HasExited -and [DateTime]::UtcNow -lt $until) {
                [Windows.Forms.Application]::DoEvents()
                if ($name -ne 'stop' -and ($form.IsDisposed -or !$form.ContainsFocus)) {
                    $process.Kill()
                    $process.WaitForExit()
                    throw 'The synthetic window lost focus. Prepare the display again.'
                }
                Start-Sleep -Milliseconds 30
            }
            if (!$process.HasExited) { $process.Kill(); $process.WaitForExit() }
            $result = [ordered]@{
                name = $name
                exit = $process.ExitCode
                stdout = $process.StandardOutput.ReadToEnd().Trim()
                stderr = $process.StandardError.ReadToEnd().Trim()
            }
            $calls.Add([pscustomobject]$result)
            Write-Host ('{0} exit={1}' -f $name, $result.exit)
            return [pscustomobject]$result
        } finally { $process.Dispose() }
    }
    try {
        $form.Show()
        $form.Activate()
        $timer.Start()
        [Windows.Forms.Application]::DoEvents()
        $null = Call-Wps 'version' '--version'
        $initial = Call-Wps 'initial-status' '--status'
        if ($initial.exit -ne 0 -or ($initial.stdout | ConvertFrom-Json).state -ne 'idle') {
            throw 'Stop the existing recording before running this check.'
        }
        foreach ($format in $formats) {
            $path = Join-Path $out "timed.$format"
            $duration = if ($format -eq 'mp4') { 30 } else { 2 }
            $null = Call-Wps "timed-$format" ('--record --duration {0} --output "{1}" --res 1920x1080 --fps 30' -f $duration, $path) 45
        }
        $background = Join-Path $out 'background.mp4'
        $backgroundStarted = $true
        $started = Call-Wps 'start' ('--start --output "{0}"' -f $background)
        if ($started.exit -eq 0) {
            try {
                $until = [DateTime]::UtcNow.AddSeconds(2)
                while ([DateTime]::UtcNow -lt $until) {
                    [Windows.Forms.Application]::DoEvents()
                    if ($form.IsDisposed -or !$form.ContainsFocus) { throw 'The synthetic window lost focus.' }
                    Start-Sleep -Milliseconds 30
                }
                $recording = Call-Wps 'recording-status' '--status'
                $status = if ($recording.exit -eq 0) { $recording.stdout | ConvertFrom-Json }
                if ($status.state -ne 'recording' -or $status.frames_written -le 0) {
                    throw 'The background recorder did not report any frames.'
                }
            } finally {
                $null = Call-Wps 'stop' '--stop'
                $backgroundStarted = $false
            }
        }
        $backgroundStarted = $false
        $final = Call-Wps 'final-status' '--status'
        if ($final.exit -ne 0 -or ($final.stdout | ConvertFrom-Json).state -ne 'idle') {
            throw 'The recorder did not return to idle.'
        }
        $failedCalls = @($calls | Where-Object { $_.exit -ne 0 } | ForEach-Object { $_.name })
        if ($failedCalls) { throw ('CLI commands failed: ' + ($failedCalls -join ', ')) }

        $expectedOutputs = @($formats | ForEach-Object { "timed.$_" }) + 'background.mp4'
        foreach ($name in $expectedOutputs) {
            $media = Get-Item -LiteralPath (Join-Path $out $name) -ErrorAction SilentlyContinue
            if (!$media -or $media.PSIsContainer -or $media.Length -eq 0) {
                throw "Missing or empty recording: $name"
            }
        }
        if (Get-ChildItem -LiteralPath $out -File -Filter '*.part') {
            throw 'Unfinished recordings remain in the output directory.'
        }
    } catch {
        $failure = $_.Exception.Message
        throw
    } finally {
        if ($backgroundStarted) {
            try { $null = Call-Wps 'stop' '--stop' }
            catch { $failure += " Background cleanup failed: $($_.Exception.Message)" }
        }
        $timer.Dispose()
        $form.Dispose()
        $os = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
        $result = [ordered]@{
            passed = !$failure
            error = $failure
            windows = "$($os.CurrentBuild).$($os.UBR)"
            edition = $os.EditionID
            cli_sha256 = (Get-FileHash -LiteralPath $cli -Algorithm SHA256).Hash
            calls = $calls.ToArray()
            outputs = @(Get-ChildItem -LiteralPath $out -File | Select-Object Name, Length,
                @{Name='sha256'; Expression={(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}})
        }
        $file = Join-Path $out 'clean-windows.json'
        [IO.File]::WriteAllText($file, ($result | ConvertTo-Json -Depth 6), (New-Object Text.UTF8Encoding($false)))
        Write-Host "Result: $file"
    }
}
