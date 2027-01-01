# The game starts its own server, plays on it, and leaves none behind (Design/ADR/ADR-030-own-server.md).
# For a computer that nobody is playing on, such as the one of the workflow: it starts the real game twice, and kills it once.
param([Parameter(Mandatory)][string]$Game)

$ErrorActionPreference = 'Stop'
$log = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'OutpostCommander\fight-log.txt'

function Wait-Until([string]$What, [int]$Seconds, [scriptblock]$Test) {
  $end = (Get-Date).AddSeconds($Seconds)
  while (-not (& $Test)) {
    if ((Get-Date) -gt $end) {
      if (Test-Path $log) { Get-Content $log -Tail 40 | Write-Output }
      Get-Process OutpostCommander, OutpostServer -ErrorAction SilentlyContinue | Format-Table Id, ProcessName, StartTime, MainWindowTitle | Out-String | Write-Output
      throw "$What did not happen within $Seconds seconds."
    }
    Start-Sleep -Milliseconds 200
  }
  Write-Output "Yes: $What"
}
function Get-Servers { @(Get-Process OutpostServer -ErrorAction SilentlyContinue) }

try {
  $first = Start-Process $Game -PassThru
  Wait-Until 'the game starts its server and hears from it' 90 {
    (Test-Path $log) -and (Select-String $log -Pattern 'has started its own server' -Quiet) -and (Select-String $log -Pattern 'plays on the own server' -Quiet)
  }
  $servers = Get-Servers
  if ($servers.Count -ne 1) { throw "Expected one server, found $($servers.Count)." }
  $firstServer = $servers[0].Id

  # Its own server finds the other one and ends at once. It must not take the other one along either.
  $second = Start-Process $Game -PassThru
  Start-Sleep -Seconds 15
  $servers = Get-Servers
  if ($second.HasExited -or $servers.Count -ne 1 -or $servers[0].Id -ne $firstServer) { throw 'The second game does not play on the server of the first.' }
  Write-Output 'Yes: a second game joins the same server'

  Stop-Process -Id $first.Id -Force # As when it crashes.
  Wait-Until 'the server of a game that was killed stops by itself' 10 { -not (Get-Process -Id $firstServer -ErrorAction SilentlyContinue) }
  Wait-Until 'the game that is left starts a server of its own' 40 { (Get-Servers).Count -eq 1 }
  Start-Sleep -Seconds 5
  if ((Get-Servers).Count -ne 1) { throw 'That server did not stay.' }

  # The server remembers both, and each game has its key only once.
  $folder = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'OutpostCommander'
  if (-not (Test-Path (Join-Path $folder 'servers.json'))) { throw 'The game kept no key.' }
  $commanders = @(Get-ChildItem (Join-Path $folder 'Server') -Filter *.json)
  if ($commanders.Count -ne 2) { throw "Expected two commanders on the server, found $($commanders.Count)." }
  Write-Output 'Yes: the server remembers two different commanders'

  [void]$second.CloseMainWindow()
  Wait-Until 'the game closes' 15 { $second.HasExited }
  Wait-Until 'no server is left' 5 { (Get-Servers).Count -eq 0 }
}
finally {
  Get-Process OutpostCommander, OutpostServer -ErrorAction SilentlyContinue | Stop-Process -Force
}
