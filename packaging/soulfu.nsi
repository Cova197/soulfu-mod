; soulfu.nsi - NSIS script for SoulFu installer

; Define installer name and output file
!ifdef OUTFILE
OutFile "${OUTFILE}"
!else
OutFile "soulfu_win32_${VERSION}.exe"
!endif
Name "SoulFu Mod"
!ifdef INSTDIR_NAME
InstallDir "$LOCALAPPDATA\Programs\SoulFu Mod"
!else
InstallDir "$LOCALAPPDATA\Programs\SoulFu Mod"
!endif

; Installed for the current user only, so no administrator rights are needed
RequestExecutionLevel user

; Add an icon to the installer
Icon "Chest.ico"

; Define the installer pages
Page license
Page directory
Page instfiles

; Define the uninstaller pages
UninstPage uninstConfirm
UninstPage instfiles

; License agreement
LicenseData "license.txt"

; Define the installation section
Section "Install"
    ; Create the installation directory
    SetOutPath "$INSTDIR"

    ; Add the application files
    File "soulfu.exe"
    File "datafile.sdf"
    File "Manual.htm"
    File "SDL2.dll"
    File "SDL2_net.dll"
    File "libogg-0.dll"
    File "libvorbis-0.dll"
    File "Chest.ico"
    File "soulfu.jpg"
    File "license.txt"

    ; Create a shortcut in the Start Menu
    CreateDirectory "$SMPROGRAMS\SoulFu Mod"
    CreateShortcut "$SMPROGRAMS\SoulFu Mod\SoulFu.lnk" "$INSTDIR\soulfu.exe" "" "$INSTDIR\Chest.ico"
    CreateShortcut "$SMPROGRAMS\SoulFu Mod\Manual.lnk" "$INSTDIR\Manual.htm"

    ; Create a desktop shortcut (optional)
    CreateShortcut "$DESKTOP\SoulFu Mod.lnk" "$INSTDIR\soulfu.exe" "" "$INSTDIR\Chest.ico"

    ; Write uninstaller information
    WriteUninstaller "$INSTDIR\Uninstall.exe"

    ; Add registry entry for uninstaller
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "DisplayName" "SoulFu Mod"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "DisplayIcon" '"$INSTDIR\Chest.ico"'
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "Publisher" "${PUBLISHER}"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "URLInfoAbout" "${HOMEPAGE}"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "HelpLink" "${HOMEPAGE}"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "URLUpdateInfo" "${HOMEPAGE}"
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "NoModify" 1
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod" "NoRepair" 1
SectionEnd

; Define the uninstallation section
Section "Uninstall"
    ; Remove installed files
    Delete "$INSTDIR\soulfu.exe"
    Delete "$INSTDIR\datafile.sdf"
    Delete "$INSTDIR\Manual.htm"
    Delete "$INSTDIR\SDL2.dll"
    Delete "$INSTDIR\SDL2_net.dll"
    Delete "$INSTDIR\libogg-0.dll"
    Delete "$INSTDIR\libvorbis-0.dll"
    Delete "$INSTDIR\Chest.ico"
    Delete "$INSTDIR\soulfu.jpg"
    Delete "$INSTDIR\license.txt"
    Delete "$INSTDIR\LOGFILE.TXT"
    Delete "$INSTDIR\Uninstall.exe"

    ; Remove shortcuts
    Delete "$SMPROGRAMS\SoulFu Mod\SoulFu.lnk"
    Delete "$SMPROGRAMS\SoulFu Mod\Manual.lnk"
    RMDir "$SMPROGRAMS\SoulFu Mod"

    ; Remove desktop shortcut (optional)
    Delete "$DESKTOP\SoulFu Mod.lnk"

    ; Remove the installation directory
    RMDir "$INSTDIR"

    ; Remove registry entry for uninstaller
    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\SoulFuMod"
SectionEnd
