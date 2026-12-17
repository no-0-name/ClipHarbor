if (!(Test-Path variable:refresh)) { $refresh = $false }
if (!(Test-Path variable:needDeno)) { $needDeno = $false }
$ErrorActionPreference='Stop'; $ProgressPreference='SilentlyContinue';
[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false);
[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12;
$dir=Join-Path $env:LOCALAPPDATA 'ClipHarbor'; Set-Location -LiteralPath $dir;
# Stream to disk so the GUI receives progress even during large downloads.
function Fetch($u, $p, $attempts = 2) {
  for ($i = 1; $i -le $attempts; $i++) {
    $response = $null; $inputStream = $null; $outputStream = $null
    try {
      Remove-Item -LiteralPath $p -Force -ErrorAction SilentlyContinue
      Write-Output ('GET ' + $u + ' (attempt ' + $i + '/' + $attempts + ')')
      $request = [Net.HttpWebRequest]::Create($u)
      $request.UserAgent = 'ClipHarbor/1.3'
      $request.Timeout = 30000
      $request.ReadWriteTimeout = 30000
      $response = $request.GetResponse()
      $total = $response.ContentLength
      $inputStream = $response.GetResponseStream()
      $outputStream = [IO.File]::Open((Join-Path $dir $p), [IO.FileMode]::Create)
      $buffer = New-Object byte[] 65536
      $received = [long]0
      $clock = [Diagnostics.Stopwatch]::StartNew()
      $last = -1000
      while (($count = $inputStream.Read($buffer, 0, $buffer.Length)) -gt 0) {
        $outputStream.Write($buffer, 0, $count)
        $received += $count
        if ($clock.ElapsedMilliseconds - $last -ge 1000) {
          $speed = $received / 1MB / [Math]::Max(0.001, $clock.Elapsed.TotalSeconds)
          if ($total -gt 0) {
            $pct = [Math]::Min(100, [int][Math]::Floor(100.0 * $received / $total))
            Write-Output ('[setup] {0}% | {1:N1}/{2:N1} MiB | {3:N2} MiB/s' -f $pct, ($received / 1MB), ($total / 1MB), $speed)
          } else {
            Write-Output ('[setup] {0:N1} MiB | {1:N2} MiB/s' -f ($received / 1MB), $speed)
          }
          $last = $clock.ElapsedMilliseconds
        }
      }
      if ($received -eq 0 -or ($total -ge 0 -and $received -ne $total)) { throw 'Incomplete response' }
      Write-Output '[setup] 100% | Download complete'
      return
    } catch {
      Write-Output ('Download error: ' + $_.Exception.Message)
      if ($i -eq $attempts) { throw }
    } finally {
      if ($outputStream) { $outputStream.Dispose() }
      if ($inputStream) { $inputStream.Dispose() }
      if ($response) { $response.Dispose() }
    }
    Start-Sleep -Seconds (3 * $i)
  }
}
function Verify($p,$expected) { if ($expected -notmatch '^[a-fA-F0-9]{64}$' -or (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash -ne $expected) { throw 'SHA256 verification failed' } };
function ReadSum($p,$name) {
  $pattern='^([a-fA-F0-9]{64})\s+\*?'+[regex]::Escape($name)+'\s*$';
  $m=Select-String -LiteralPath $p -Pattern $pattern | Select-Object -First 1;
  if (!$m) { throw ('Missing checksum for '+$name) }; return $m.Matches[0].Groups[1].Value
};
function InstallFFmpeg {
  $ok=$false;
  foreach($source in @('Gyan','GitHub')) {
    try {
      Write-Output ('FFmpeg source: '+$source);
      if ($source -eq 'Gyan') {
        $base='https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip';
        Fetch ($base+'.sha256') 'ffmpeg.sha256';
        $m=[regex]::Match((Get-Content -LiteralPath 'ffmpeg.sha256' -Raw),'[a-fA-F0-9]{64}');
        $expected=$m.Value; Fetch $base 'ffmpeg.zip';
      } else {
        $base='https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/latest/';
        $name='ffmpeg-master-latest-win64-gpl.zip';
        Fetch ($base+'checksums.sha256') 'ffmpeg.sha256';
        $expected=ReadSum 'ffmpeg.sha256' $name; Fetch ($base+$name) 'ffmpeg.zip';
      };
      Verify 'ffmpeg.zip' $expected;
      Remove-Item -LiteralPath 'ffmpeg-stage' -Recurse -Force -ErrorAction SilentlyContinue;
      Write-Output 'Extracting verified FFmpeg archive...';
      Expand-Archive -LiteralPath 'ffmpeg.zip' -DestinationPath 'ffmpeg-stage' -Force;
      $f=Get-ChildItem -LiteralPath 'ffmpeg-stage' -Recurse -File -Filter 'ffmpeg.exe' | Select-Object -First 1;
      $p=Get-ChildItem -LiteralPath 'ffmpeg-stage' -Recurse -File -Filter 'ffprobe.exe' | Select-Object -First 1;
      if (!$f -or !$p) { throw 'Missing FFmpeg binaries' };
      Copy-Item -LiteralPath $f.FullName -Destination 'ffmpeg.exe' -Force;
      Copy-Item -LiteralPath $p.FullName -Destination 'ffprobe.exe' -Force;
      $ok=$true; Write-Output ('FFmpeg ready from '+$source); break
    } catch { Write-Output ('FFmpeg '+$source+' failed: '+$_.Exception.Message) }
    finally { Remove-Item -LiteralPath 'ffmpeg-stage','ffmpeg.zip','ffmpeg.sha256' -Recurse -Force -ErrorAction SilentlyContinue }
  };
  if (!$ok) { throw 'Both FFmpeg sources failed. Manual option: copy ffmpeg.exe and ffprobe.exe from a trusted Windows x64 build to %LOCALAPPDATA%\ClipHarbor and retry.' }
};
try {
  if ($refresh -or !(Test-Path -LiteralPath 'yt-dlp.exe')) {
    $base='https://github.com/yt-dlp/yt-dlp/releases/latest/download/';
    Fetch ($base+'SHA2-256SUMS') 'yt-dlp.sums'; Fetch ($base+'yt-dlp.exe') 'yt-dlp.tmp';
    Verify 'yt-dlp.tmp' (ReadSum 'yt-dlp.sums' 'yt-dlp.exe'); Move-Item -LiteralPath 'yt-dlp.tmp' -Destination 'yt-dlp.exe' -Force
  };
  if (!(Test-Path -LiteralPath 'ffmpeg.exe') -or !(Test-Path -LiteralPath 'ffprobe.exe')) { InstallFFmpeg };
  if ($needDeno -and !(Test-Path -LiteralPath 'deno.exe')) {
    $base='https://github.com/denoland/deno/releases/latest/download/deno-x86_64-pc-windows-msvc.zip';
    Fetch ($base+'.sha256sum') 'deno.sha256';
    $expected=[regex]::Match((Get-Content -LiteralPath 'deno.sha256' -Raw),'[a-fA-F0-9]{64}').Value;
    Fetch $base 'deno.zip'; Verify 'deno.zip' $expected; Remove-Item -LiteralPath 'deno-stage' -Recurse -Force -ErrorAction SilentlyContinue;
    Expand-Archive -LiteralPath 'deno.zip' -DestinationPath 'deno-stage' -Force;
    if (!(Test-Path -LiteralPath 'deno-stage\deno.exe')) { throw 'Missing deno.exe' };
    Move-Item -LiteralPath 'deno-stage\deno.exe' -Destination 'deno.exe' -Force;
    Remove-Item -LiteralPath 'deno-stage','deno.zip','deno.sha256' -Recurse -Force
  };
  Write-Output 'Components ready.'; exit 0
} catch { Write-Output ('SETUP ERROR: '+$_.Exception.Message); exit 1 }
