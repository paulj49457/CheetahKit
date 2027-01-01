
$gcconfig = "src\ckconfig.pri"
Copy-Item "src\ckconfig.pri.in" $gcconfig

# Function to replace text in a file
function Replace-InFile {
    param (
        [string]$File,
        [string]$Pattern,
        [string]$Replacement
    )
    (Get-Content $File) -replace $Pattern, $Replacement | Set-Content $File
}

# 1. App Name
Replace-InFile $gcconfig "#APP_NAME = " "APP_NAME = CheetahKit"

# 2. Config Release
Replace-InFile $gcconfig "#CONFIG \+= release" "CONFIG += release"

# 3. Disable strerror deprecation warning
Add-Content $gcconfig "`nDEFINES += _CRT_SECURE_NO_WARNINGS"

# 4. lrelease
Replace-InFile $gcconfig "#QMAKE_LRELEASE = /usr/bin/lrelease" "QMAKE_LRELEASE = lrelease"

# 5. Lex/Yacc
Replace-InFile $gcconfig "CONFIG \+= lex" "CONFIG += lex"
Replace-InFile $gcconfig "CONFIG \+= yacc" "CONFIG += yacc"
Replace-InFile $gcconfig "#QMAKE_LEX  = win_flex --wincompat" "QMAKE_LEX  = c:\libs\win_flex --wincompat"
Replace-InFile $gcconfig "#QMAKE_YACC = win_bison --file-prefix=y -t" "QMAKE_YACC = c:\libs\win_bison --file-prefix=y -t"

# Add target_predeps for lex/yacc
Add-Content $gcconfig "lex.CONFIG += target_predeps"
Add-Content $gcconfig "yacc_impl.CONFIG += target_predeps"
Add-Content $gcconfig "yacc_decl.CONFIG += target_predeps"

# 14. GSL Support
Replace-InFile $gcconfig "#  GSL_INCLUDES = c:\\vcpkg\\installed\\x64-windows\\include" "GSL_INCLUDES = c:\tools\vcpkg\installed\x64-windows\include"
Replace-InFile $gcconfig "#  GSL_LIBS = -LC:\\vcpkg\\installed\\x64-windows\\lib -lgsl -lgslcblas" "GSL_LIBS = -Lc:\tools\vcpkg\installed\x64-windows\lib -lgsl -lgslcblas"

# 18. Math Defines and Nominmax
Add-Content $gcconfig "DEFINES += _MATH_DEFINES_DEFINED"
Replace-InFile $gcconfig "#DEFINES \+= NOMINMAX" "DEFINES += NOMINMAX"

Add-Content $gcconfig "CONFIG += lex"
Add-Content $gcconfig "CONFIG += yacc"
