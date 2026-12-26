param(
    [Parameter(Mandatory, Position = 0)]
    [string]$IsoPath
)

$ErrorActionPreference = 'Stop'
$iso = Get-Item -LiteralPath $IsoPath
if ($iso.PSIsContainer) { throw 'Expected an ISO file.' }

$vbox = New-Object -ComObject VirtualBox.VirtualBox
$probe = $vbox.CreateUnattendedInstaller()
$probe.IsoPath = $iso.FullName
$partial = $false
try {
    $probe.DetectIsoOS()
} catch {
    # VirtualBox maps S_FALSE from the Linux media reader to E_NOTIMPL.
    # An unreadable ISO can also return this HRESULT, so require usable results.
    if ($_.Exception.GetBaseException().HResult -ne 0x80004001) { throw }
    $partial = $true
}

$id = $probe.DetectedOSTypeId
$version = $probe.DetectedOSVersion
if (!$id -or !$version -or !$probe.DetectedOSFlavor) {
    throw "VirtualBox could not identify the distribution and version in $iso."
}
$guest = $vbox.GetGuestOSType($id)
if ($guest.FamilyId -ne 'Linux' -or !$guest.Is64Bit) {
    throw "Unexpected VOS guest type: $id"
}

[pscustomobject]@{
    VirtualBox = $vbox.Version
    GuestType = $id
    Distribution = $probe.DetectedOSFlavor.Trim()
    Version = $version
    DetectionStatus = if ($partial) { 'Partial (E_NOTIMPL)' } else { 'Complete' }
}
