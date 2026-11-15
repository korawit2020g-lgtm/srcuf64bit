param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'TestRanLifePartyCombatBoundary.ps1') -Architecture $Architecture -Fixture RanLifeRealtimePartySupportTests
