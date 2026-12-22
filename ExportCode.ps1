# @Raddos copyright
<#
.SYNOPSIS
    Sakuplja sav izvorni kod ShadowMappingThesis projekta u jedan kod.txt fajl.

.DESCRIPTION
    Rekurzivno prolazi kroz projekat, preskace build/vendor/generisane foldere,
    i za svaki fajl koji odgovara filterima upisuje zaglavlje sa relativnom
    putanjom pa sadrzaj fajla. Korisno za brzo deljenje/pregled celog koda
    na jednom mestu (npr. za prilog uz rad).

.PARAMETER RootPath
    Koren projekta koji se skenira. Podrazumevano: folder u kom se nalazi
    ova skripta (stavi je u koren ShadowMappingThesis foldera).

.PARAMETER OutputFile
    Gde se pise rezultat. Podrazumevano: kod.txt pored ove skripte.

.EXAMPLE
    .\ExportCode.ps1
    Pokrece sa podrazumevanim vrednostima.
#>
param(
    [string]$RootPath = $PSScriptRoot,
    [string]$OutputFile = (Join-Path $PSScriptRoot "kod.txt")
)

# Ekstenzije/imena fajlova koje ukljucujemo.
$includeExtensions = @('.cpp', '.h', '.hpp', '.cmake', '.vert', '.frag', '.geom', '.glsl', '.json', '.md')
$includeNames       = @('CMakeLists.txt')

# Folderi koje preskacemo (build artefakti, IDE kes, vendor/generisano).
$excludePatterns = @(
    '\build\', '\out\', '\.vs\', '\.git\',
    '\vendor\glad\include\', '\vendor\glad\src\'
)

Write-Host "Skeniram: $RootPath"

$files = Get-ChildItem -Path $RootPath -Recurse -File | Where-Object {
    $included = ($includeExtensions -contains $_.Extension.ToLower()) -or ($includeNames -contains $_.Name)
    if (-not $included) { return $false }

    foreach ($pattern in $excludePatterns) {
        if ($_.FullName -like "*$pattern*") { return $false }
    }
    return $true
} | Sort-Object FullName

if ($files.Count -eq 0) {
    Write-Warning "Nijedan fajl nije pronadjen - proveri RootPath ($RootPath)."
    exit 1
}

$sb = New-Object System.Text.StringBuilder

foreach ($file in $files) {
    $relativePath = $file.FullName.Substring($RootPath.Length).TrimStart('\', '/')
    [void]$sb.AppendLine("===== $relativePath =====")
    [void]$sb.AppendLine()
    [void]$sb.AppendLine((Get-Content -Path $file.FullName -Raw))
    [void]$sb.AppendLine()
    [void]$sb.AppendLine()
}

Set-Content -Path $OutputFile -Value $sb.ToString() -Encoding UTF8

Write-Host "Gotovo: $($files.Count) fajlova upisano u $OutputFile"
