# group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$compiler = if ($env:CXX) { $env:CXX } else { 'g++' }
$compilerCommand = Get-Command $compiler -ErrorAction SilentlyContinue
if (-not $compilerCommand -and -not $env:CXX -and
    (Test-Path -LiteralPath 'C:\msys64\ucrt64\bin\g++.exe')) {
  $compiler = 'C:\msys64\ucrt64\bin\g++.exe'
  $compilerCommand = Get-Command $compiler
}
if (-not $compilerCommand) { throw 'g++ was not found; set CXX to a C++17 compiler path.' }
if ($compilerCommand.Source) {
  $compilerDirectory = Split-Path -Parent $compilerCommand.Source
  $env:PATH = $compilerDirectory + ';' + $env:PATH
}
$temp = Join-Path $root ('MT26009_MT26017_Test_' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $temp | Out-Null

function Assert-Build([string[]]$Arguments) {
  & $script:compiler @Arguments
  if ($LASTEXITCODE -ne 0) { throw "Compiler failed with exit code $LASTEXITCODE" }
}

function Normalize-Output([string]$Value) {
  $Value = $Value -replace "`r`n", "`n" -replace "`r", "`n"
  if ($Value.Length -gt 0 -and -not $Value.EndsWith("`n")) { $Value += "`n" }
  return $Value
}

function Invoke-InputFile([string]$ProgramPath, [string]$InputPath, [string]$WorkingDirectory) {
  $tag = [Guid]::NewGuid().ToString('N')
  $stdoutPath = Join-Path $WorkingDirectory ($tag + '.out')
  $stderrPath = Join-Path $WorkingDirectory ($tag + '.err')
  $command = '"' + $ProgramPath + '" < "' + $InputPath + '" > "' + $stdoutPath + '" 2> "' + $stderrPath + '"'
  Push-Location $WorkingDirectory
  try {
    & $env:ComSpec /d /s /c $command
    $exitCode = $LASTEXITCODE
  }
  finally {
    Pop-Location
  }
  $stdoutText = if (Test-Path -LiteralPath $stdoutPath) { [System.IO.File]::ReadAllText($stdoutPath) } else { '' }
  $stderrText = if (Test-Path -LiteralPath $stderrPath) { [System.IO.File]::ReadAllText($stderrPath) } else { '' }
  Remove-Item -LiteralPath $stdoutPath,$stderrPath -Force -ErrorAction SilentlyContinue
  return @{ ExitCode = $exitCode; Out = $stdoutText; Err = $stderrText }
}

function Assert-Output([string]$Actual, [string]$ExpectedPath, [string]$Label) {
  $expected = [System.IO.File]::ReadAllText($ExpectedPath)
  if ((Normalize-Output $Actual) -cne (Normalize-Output $expected)) {
    throw "Output mismatch for $Label`nExpected:`n$expected`nActual:`n$Actual"
  }
}

function Expected-Stderr([string]$ExpectedOutput) {
  $messages = @{
    E_PARSE = 'Invalid command syntax'
    E_DUPLICATE = 'Entity already exists'
    E_UNKNOWN_STUDENT = 'Student not found'
    E_UNKNOWN_COURSE = 'Course not found'
    E_COURSE_DEF = 'Invalid course definition'
    E_GRADE_SYMBOL = 'Invalid grade symbol'
    E_GRADE_TYPE = 'Grade does not match course type'
    E_NOT_REGISTERED = 'No matching registration'
    E_GRADE_FINAL = 'Grade is already final'
    E_THESIS_TRANSITION = 'Invalid thesis transition'
    E_THESIS_TERMINATED = 'Thesis is terminated'
    E_ALREADY_PASSED = 'Course already passed'
    E_DUP_REG = 'Registration is already open'
    E_PREREQ = 'Prerequisite not met'
    E_ANTIREQ = 'Anti-requisite already passed'
    E_CREDIT_LIMIT = 'Term credit limit exceeded'
    E_THESIS_NOT_ALLOWED = 'Thesis eligibility requirements not met'
    E_NO_GPA = 'No GPA eligible attempts'
    E_SAVE_IO = 'Could not write save file'
    E_LOAD_IO = 'Could not read save file'
    E_LOAD_FORMAT = 'Save file is invalid or incompatible'
    E_OPERATOR = 'Grade changes require the DEAN token'
    E_CORRECTION = 'Grade correction is not valid'
    E_NOT_FINAL = 'Only a final grade can be corrected'
  }
  $found = @()
  foreach ($line in (($ExpectedOutput -replace "`r", '').Split("`n"))) {
    if ($line -match '^ERROR \d+ (\S+)$') {
      $code = $Matches[1]
      if (-not $messages.ContainsKey($code)) { throw "No stderr expectation is defined for $code" }
      $found += $messages[$code]
    }
  }
  if ($found.Count -eq 0) { return '' }
  return (($found -join "`n") + "`n")
}

try {
  $flags = @('-std=c++17', '-Wall', '-Wextra', '-pedantic', '-Werror', '-O2')
  $binary = Join-Path $temp 'acaderp.exe'
  Assert-Build ($flags + @((Join-Path $root 'src\grp_20_AcadERP.cpp'), '-o', $binary))

  $unit = Join-Path $temp 'CourseMaterialCopy.exe'
  Assert-Build ($flags + @((Join-Path $root 'tests\grp_20_CourseMaterialCopy.cpp'), '-o', $unit))
  $unitProcess = Start-Process -FilePath $unit -PassThru -Wait -NoNewWindow
  if ($unitProcess.ExitCode -ne 0) { throw 'CourseMaterial deep-copy test failed' }

  $fixtures = Get-ChildItem (Join-Path $root 'tests') -Filter 'MT26009_MT26017_T*.in' | Sort-Object Name
  if ($fixtures.Count -ne 36) { throw "Expected 36 command fixtures; found $($fixtures.Count)" }
  foreach ($fixture in $fixtures) {
    $result = Invoke-InputFile $binary $fixture.FullName $temp
    if ($result.ExitCode -ne 0) { throw "$($fixture.Name): process exited $($result.ExitCode)" }
    $expected = [System.IO.Path]::ChangeExtension($fixture.FullName, '.out')
    Assert-Output $result.Out $expected $fixture.Name
    $expectedErr = Expected-Stderr ([System.IO.File]::ReadAllText($expected))
    if ((Normalize-Output $result.Err) -cne (Normalize-Output $expectedErr)) {
      throw "stderr mismatch for $($fixture.Name)`nExpected:`n$expectedErr`nActual:`n$($result.Err)"
    }
  }

  $badSave = Join-Path $temp 'MT26009_bad.save'
  [System.IO.File]::WriteAllText($badSave, "ACADERP_SAVE 1`nCOMMAND 3 `"STUDENT`" `"Z`" `"Bob`"`nCOMMAND 3 `"STUDENT`" `"Z`" `"Bob`"`n")
  $bonusInput = Join-Path $root 'tests\MT26009_MT26017_BonusRoundTrip.in'
  $bonus = Invoke-InputFile $binary $bonusInput $temp
  if ($bonus.ExitCode -ne 0) { throw 'Bonus integration process failed' }
  $bonusExpected = Join-Path $root 'tests\MT26009_MT26017_BonusRoundTrip.out'
  Assert-Output $bonus.Out $bonusExpected 'bonus integration'
  $bonusExpectedErr = Expected-Stderr ([System.IO.File]::ReadAllText($bonusExpected))
  if ((Normalize-Output $bonus.Err) -cne (Normalize-Output $bonusExpectedErr)) {
    throw "stderr mismatch for bonus integration`nExpected:`n$bonusExpectedErr`nActual:`n$($bonus.Err)"
  }

  Write-Output "PASS: warning-clean C++17 build; $($fixtures.Count) regression fixtures; bonus CHANGE/SAVE/LOAD; deep-copy unit."
}
finally {
  $resolvedTemp = [System.IO.Path]::GetFullPath($temp)
  $tempRoot = [System.IO.Path]::GetFullPath($root)
  if ($resolvedTemp.StartsWith($tempRoot, [System.StringComparison]::OrdinalIgnoreCase) -and
      (Test-Path -LiteralPath $resolvedTemp)) {
    Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
  }
}
