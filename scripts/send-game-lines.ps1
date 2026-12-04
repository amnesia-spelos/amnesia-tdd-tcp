[CmdletBinding()]
param(
    # The lines to send, in order, as the Controller would send typed lines.
    [Parameter(Mandatory, Position = 0)]
    [string[]]$Line,

    [string]$GameHost = '127.0.0.1',

    [int]$Port = 5150,

    # How long to wait for each line's RESPONSE. The game answers only while its window has input focus.
    [int]$TimeoutSeconds = 15
)

# Sends lines to a running game over one Session and prints every received line with a timestamp,
# so an agent can drive a real-game check while the maintainer acts in the game.
# Examples, run from the repository root:
#   scripts/send-game-lines.ps1 'exec:Print("CHECK " + GetLocalVarFloat("Elapsed") + "\n");'
#   scripts/send-game-lines.ps1 'protocol 2 localpose', 'localpose subscribe 2'

$ErrorActionPreference = 'Stop'

function Write-Timestamped([string]$Direction, [string]$Text) {
    Write-Output ('{0:HH:mm:ss.fff} {1,-8} {2}' -f (Get-Date), $Direction, $Text)
}

$client = New-Object System.Net.Sockets.TcpClient
$client.Connect($GameHost, $Port)
try {
    $stream = $client.GetStream()
    $writer = New-Object System.IO.StreamWriter($stream)
    $writer.NewLine = "`n"
    $writer.AutoFlush = $true
    $reader = New-Object System.IO.StreamReader($stream)
    $pending = $reader.ReadLineAsync()
    $failed = $false

    foreach ($text in $Line) {
        $writer.WriteLine($text)
        Write-Timestamped 'sent' $text

        # Wait for this line's response; greetings and events received meanwhile are printed too
        $answered = $false
        $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
        while (-not $answered -and (Get-Date) -lt $deadline) {
            if (-not $pending.Wait(100)) { continue }
            $received = $pending.Result
            if ($null -eq $received) { throw 'The game closed the connection.' }
            Write-Timestamped 'received' $received
            $answered = $received -match '^RESPONSE[: ]'
            $pending = $reader.ReadLineAsync()
        }
        if (-not $answered) {
            Write-Timestamped 'timeout' "No RESPONSE within $TimeoutSeconds s. Does the game window have input focus?"
            $failed = $true
        }
    }
}
finally {
    $client.Close()
}

if ($failed) { exit 1 }
