$input = "016490OENL2C5A6M2E5L6L2I0ASSEP4>)*4/*4502011"
$hexOnly = $input -replace '[^0-9A-F]', ''
$bytes = @()
for($i = 0; $i -lt $hexOnly.Length - 1; $i += 2) {
    $bytes += [Convert]::ToByte($hexOnly.Substring($i, 2), 16)
}
$hexArray = $bytes | ForEach-Object { "0x{0:X2}" -f $_ }
Write-Output "unsigned char data[] = { $($hexArray -join ', ') };"