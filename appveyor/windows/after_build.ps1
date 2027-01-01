
Set-Location src\release

# Copy dependencies
& windeployqt --release CheetahKit.exe

Copy-Item "c:\tools\vcpkg\installed\x64-windows\bin\gsl*.dll" .

# ReadMe, license and icon files
Copy-Item "..\Resources\win32\ReadMe.txt" .
"CheetahKit is licensed under the GNU General Public License v3" | Set-Content license.txt
Add-Content license.txt "" # echo. equivalent
Get-Content "..\..\COPYING" | Add-Content license.txt
Copy-Item "..\Resources\win32\gc.ico" .

# Installer script
Copy-Item "..\Resources\win32\CK1.0-Master-W64-QT6.nsi" .

# Copy the executable
Copy-Item "CheetahKit.exe" "..\..\CheetahKit.exe"

# Build the installer
& makensis .\CK1.0-Master-W64-QT6.nsi
Move-Item "CheetahKit_v1.0_64bit_Windows.exe" "..\..\CheetahKit_v1.0_x64.exe"

Set-Location ..\..
