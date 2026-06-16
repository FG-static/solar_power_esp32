$ErrorActionPreference = "Stop"

$codexHome = Join-Path $env:USERPROFILE ".codex"
$configPath = Join-Path $codexHome "config.toml"
$authPath = Join-Path $codexHome "auth.json"
$cliPath = "C:\Users\ZhangJiale\AppData\Local\OpenAI\Codex\bin\fb2111b91430cb17\codex.exe"

if (-not (Test-Path -LiteralPath $cliPath)) {
  throw "Codex CLI not found: $cliPath"
}

function Get-CurrentBaseUrl {
  if (-not (Test-Path -LiteralPath $configPath)) {
    return $null
  }

  $line = Get-Content -LiteralPath $configPath |
    Where-Object { $_ -match '^\s*base_url\s*=' } |
    Select-Object -First 1

  if ($line -match '^\s*base_url\s*=\s*"([^"]+)"') {
    return $Matches[1]
  }

  return $null
}

function Set-BaseUrl {
  param([string] $Url)

  $lines = @()
  if (Test-Path -LiteralPath $configPath) {
    $lines = @(Get-Content -LiteralPath $configPath)
  }

  $out = New-Object System.Collections.Generic.List[string]
  $seen = $false

  foreach ($line in $lines) {
    if ($line -match '^\s*base_url\s*=') {
      if (-not $seen -and $Url) {
        $out.Add("base_url = `"$Url`"")
      }
      $seen = $true
    } else {
      $out.Add($line)
    }
  }

  if ($Url -and -not $seen) {
    $insertAt = 0
    while ($insertAt -lt $out.Count -and $out[$insertAt] -match '^\s*(model|model_reasoning_effort|personality)\s*=') {
      $insertAt++
    }
    $out.Insert($insertAt, "base_url = `"$Url`"")
  }

  Set-Content -LiteralPath $configPath -Value $out -Encoding UTF8
}

Write-Host "Codex CLI: $cliPath"
Write-Host "Config:    $configPath"
Write-Host "Auth:      $authPath"
Write-Host ""

$currentBaseUrl = Get-CurrentBaseUrl
if ($currentBaseUrl) {
  Write-Host "Current base_url: $currentBaseUrl"
} else {
  Write-Host "Current base_url: <OpenAI official default>"
}

Write-Host ""
Write-Host "Choose the API endpoint for this key:"
Write-Host "  1. Keep current base_url"
Write-Host "  2. Use OpenAI official default"
Write-Host "  3. Set custom base_url"
$choice = Read-Host "Selection [1]"
if ([string]::IsNullOrWhiteSpace($choice)) {
  $choice = "1"
}

switch ($choice) {
  "1" {
    Write-Host "Keeping current base_url."
  }
  "2" {
    Set-BaseUrl -Url $null
    Write-Host "Removed base_url; Codex will use OpenAI official default."
  }
  "3" {
    $customUrl = Read-Host "Enter base_url, for example https://api.example.com"
    if ([string]::IsNullOrWhiteSpace($customUrl)) {
      throw "Custom base_url cannot be empty."
    }
    Set-BaseUrl -Url $customUrl.TrimEnd("/")
    Write-Host "Updated base_url."
  }
  default {
    throw "Invalid selection: $choice"
  }
}

Write-Host ""
Write-Host "Paste the API key. Input is hidden."
$secure = Read-Host "API key" -AsSecureString
$bstr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)

try {
  $plain = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($bstr)
  if ([string]::IsNullOrWhiteSpace($plain)) {
    throw "API key cannot be empty."
  }

  $plain.Trim() | & $cliPath login --with-api-key
} finally {
  if ($bstr -ne [IntPtr]::Zero) {
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($bstr)
  }
  $plain = $null
}

Write-Host ""
& $cliPath login status

if (Test-Path -LiteralPath $authPath) {
  $auth = Get-Content -Raw -LiteralPath $authPath | ConvertFrom-Json
  Write-Host "auth_mode=$($auth.auth_mode) stored_api_key=$($null -ne $auth.OPENAI_API_KEY)"
}
