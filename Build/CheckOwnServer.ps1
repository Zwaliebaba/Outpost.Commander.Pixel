# The game starts its own server, makes an account with a passkey, and leaves no server behind (ADR-031, ADR-036).
# For a computer that nobody is playing on, such as the one of the workflow: it starts the real game twice, and kills it once.
# It plays a copy of the game, in a folder that it throws away. A stand-in for Windows Hello is beside that copy, and nowhere else.
param([Parameter(Mandatory)][string]$Game)

$ErrorActionPreference = 'Stop'
$documents = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'OutpostCommander'
$log = Join-Path $documents 'fight-log.txt'
$commanders = Join-Path $documents 'Server'
$copy = Join-Path ([IO.Path]::GetTempPath()) "OutpostCheck-$PID"
$ENTER = 0x0D

Add-Type -Namespace Check -Name Keys -MemberDefinition @'
[DllImport("user32.dll", SetLastError = true)] public static extern bool PostMessageW(IntPtr window, uint message, IntPtr key, IntPtr how);
'@

function Wait-Until([string]$What, [int]$Seconds, [scriptblock]$Test) {
  $end = (Get-Date).AddSeconds($Seconds)
  while (-not (& $Test)) {
    if ((Get-Date) -gt $end) {
      if (Test-Path $log) { Get-Content $log -Tail 40 | Write-Output }
      if (Test-Path $commanders) { Get-ChildItem $commanders | Format-Table Name, Length | Out-String | Write-Output }
      Get-Process OutpostCommander, OutpostServer -ErrorAction SilentlyContinue | Format-Table Id, ProcessName, StartTime, MainWindowTitle | Out-String | Write-Output
      throw "$What did not happen within $Seconds seconds."
    }
    Start-Sleep -Milliseconds 200
  }
  Write-Output "Yes: $What"
}
# What is on the screen, to look at after the run. A runner without a screen is no mistake of the game.
function Save-Picture([string]$Name) {
  try {
    Add-Type -AssemblyName System.Windows.Forms, System.Drawing
    $bounds = [Windows.Forms.Screen]::PrimaryScreen.Bounds
    $picture = [Drawing.Bitmap]::new($bounds.Width, $bounds.Height)
    [Drawing.Graphics]::FromImage($picture).CopyFromScreen($bounds.Location, [Drawing.Point]::Empty, $bounds.Size)
    New-Item -ItemType Directory pictures -Force | Out-Null
    $picture.Save((Join-Path $PWD "pictures\$Name.png"))
  } catch { Write-Output "No picture of ${Name}: $_" }
}
function Get-Servers { @(Get-Process OutpostServer -ErrorAction SilentlyContinue) }
function Test-Log([string]$Text) { (Test-Path $log) -and (Select-String -Path $log -Pattern $Text -SimpleMatch -Quiet) }
function Get-Accounts {
  # The server can be replacing a file at this moment. Then the next look finds it.
  @(Get-ChildItem $commanders -Filter *.json -ErrorAction SilentlyContinue | ForEach-Object {
    try { (Get-Content $_.FullName -Raw | ConvertFrom-Json).account } catch { $null }
  } | Where-Object { $_ })
}
# The runner draws on its processor, so a picture can take a while. Each key is down for some of them.
function Send-Keys([Diagnostics.Process]$To, [int[]]$Keys) {
  $To.Refresh()
  if ($To.MainWindowHandle -eq 0) { throw 'The game has no window yet.' } # Windows would take the keys and throw them away.
  Start-Sleep -Seconds 1 # The screen takes none while it asks the server how things stand.
  foreach ($key in $Keys) {
    if (-not [Check.Keys]::PostMessageW($To.MainWindowHandle, 0x0100, $key, 0)) { throw 'The window of the game takes no keys.' }
    Start-Sleep -Milliseconds 300
    [void][Check.Keys]::PostMessageW($To.MainWindowHandle, 0x0101, $key, 0)
    Start-Sleep -Milliseconds 300
  }
}
function Start-Game { Start-Process (Join-Path $copy 'OutpostCommander.exe') -ArgumentList '--server', $address -PassThru }

# An address of this computer in its network, as 10.0.0.127 is on the real one. 127.0.0.1 would hide mistakes.
$address = @(Get-NetIPAddress -AddressFamily IPv4 | Where-Object { $_.IPAddress -notlike '127.*' -and $_.IPAddress -notlike '169.254.*' -and $_.AddressState -eq 'Preferred' })[0].IPAddress
if (-not $address) { throw 'This computer has no address in a network.' }
Write-Output "The server is at $address"

# A webauthn.dll beside a program goes before the one of Windows.
New-Item -ItemType Directory $copy | Out-Null
$from = Split-Path $Game
Copy-Item (Join-Path $from '*') $copy -Include *.exe, *.dll
Copy-Item (Join-Path $from 'Assets') $copy -Recurse
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$devcmd = Join-Path (& $vswhere -latest -products * -property installationPath) 'Common7\Tools\VsDevCmd.bat'
$compile = "cl /nologo /LD /MT /EHsc /std:c++latest /W4 /WX `"$PSScriptRoot\TestPasskey.cpp`" /Fe:webauthn.dll /link /DEF:`"$PSScriptRoot\TestPasskey.def`" bcrypt.lib ole32.lib"
Push-Location $copy
cmd /c "`"$devcmd`" -arch=amd64 -host_arch=amd64 -no_logo && $compile"
$hasCompiled = $LASTEXITCODE -eq 0
Pop-Location
if (-not $hasCompiled) { throw 'The stand-in for the passkey does not compile.' }

try {
  $first = Start-Game
  Wait-Until 'the game starts its server, which wants a passkey' 90 { Test-Log 'The server wants a passkey first' }
  $servers = Get-Servers
  if ($servers.Count -ne 1) { throw "Expected one server, found $($servers.Count)." }
  $firstServer = $servers[0].Id

  Send-Keys $first (@([int][char]'1') + @([int[]][char[]]'TESTER') + $ENTER)
  Wait-Until 'the first player has an account with a passkey and a recovery code, and is the owner' 30 {
    $accounts = @(Get-Accounts)
    $accounts.Count -eq 1 -and $accounts[0].passkeys.Count -eq 1 -and $accounts[0].code -and $accounts[0].owner
  }
  Start-Sleep -Seconds 2
  Send-Keys $first $ENTER
  Wait-Until 'the game plays on the server that it has started' 30 { (Test-Log "The game plays on the server at $address") -and (Test-Log 'this game has started') }

  # Another player as far as the server knows, until the passkey says otherwise. Its own server finds the other one and ends at once.
  $second = Start-Game
  Wait-Until 'a second game is asked for a passkey' 60 {
    (Test-Log 'The server wants a passkey first') -and -not (Test-Log 'this game has started') # Or it is still the log of the first game.
  }
  Send-Keys $second ([int][char]'2')
  Wait-Until 'the second game signs in with the same passkey' 30 { $accounts = @(Get-Accounts); $accounts.Count -eq 1 -and $accounts[0].computers.Count -eq 2 }
  Wait-Until 'the second game plays' 30 { Test-Log "The game plays on the server at $address" }
  $servers = Get-Servers
  if ($second.HasExited -or $servers.Count -ne 1 -or $servers[0].Id -ne $firstServer) { throw 'The second game does not play on the server of the first.' }
  Write-Output 'Yes: on the server of the first game'

  Save-Picture 'playing'
  Stop-Process -Id $first.Id -Force # As when it crashes.
  foreach ($number in 1..4) {
    Start-Sleep -Milliseconds 700
    Save-Picture "connection-lost-$number"
  }
  Wait-Until 'the server of a game that was killed stops by itself' 10 { -not (Get-Process -Id $firstServer -ErrorAction SilentlyContinue) }
  Wait-Until 'the game that is left starts a server, and plays there without a passkey' 40 { (Get-Servers).Count -eq 1 -and (Test-Log 'this game has started') }
  Start-Sleep -Seconds 5
  if ((Get-Servers).Count -ne 1) { throw 'That server did not stay.' }

  [void]$second.CloseMainWindow()
  Wait-Until 'the game closes' 15 { $second.HasExited }
  Wait-Until 'no server is left' 5 { (Get-Servers).Count -eq 0 }
}
finally {
  Get-Process OutpostCommander, OutpostServer -ErrorAction SilentlyContinue | Stop-Process -Force
  Start-Sleep -Seconds 1
  Remove-Item $copy -Recurse -Force -ErrorAction SilentlyContinue
}
