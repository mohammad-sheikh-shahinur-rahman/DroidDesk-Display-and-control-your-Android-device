; DroidDesk Windows Installer (NSIS)
; Build with: release/build_installer.sh

Unicode true

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"

!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!ifndef DIST_DIR
  !define DIST_DIR "release/work/build-win64/dist"
!endif
!ifndef APP_DIR
  !define APP_DIR "app"
!endif
!ifndef OUT_FILE
  !define OUT_FILE "release/output/DroidDesk-Setup-${VERSION}.exe"
!endif

Name "DroidDesk ${VERSION}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\DroidDesk"
InstallDirRegKey HKLM "Software\DroidDesk" "InstallDir"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

VIProductVersion "${VERSION}.0.0"
VIAddVersionKey "ProductName" "DroidDesk"
VIAddVersionKey "CompanyName" "Itamadersomajinc"
VIAddVersionKey "FileDescription" "DroidDesk Installer"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Itamadersomajinc"

!define MUI_ABORTWARNING
!define MUI_ICON "${APP_DIR}/data/icon.ico"
!define MUI_UNICON "${APP_DIR}/data/icon.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\droiddesk-gui.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Launch DroidDesk"
!define MUI_FINISHPAGE_LINK "DroidDesk on GitHub"
!define MUI_FINISHPAGE_LINK_LOCATION "https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${APP_DIR}/../LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

Section "DroidDesk" SecMain
  SectionIn RO
  SetOutPath "$INSTDIR"
  File /r "${DIST_DIR}/*"
  File "/oname=README.txt" "${APP_DIR}/../README.md"

  WriteUninstaller "$INSTDIR\Uninstall.exe"

  CreateDirectory "$SMPROGRAMS\DroidDesk"
  CreateShortcut "$SMPROGRAMS\DroidDesk\DroidDesk.lnk" "$INSTDIR\droiddesk-gui.exe" "" "$INSTDIR\droiddesk-gui.exe" 0
  CreateShortcut "$SMPROGRAMS\DroidDesk\DroidDesk (Console).lnk" "$INSTDIR\droiddesk.exe" "" "$INSTDIR\droiddesk.exe" 0
  CreateShortcut "$SMPROGRAMS\DroidDesk\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\DroidDesk.lnk" "$INSTDIR\droiddesk-gui.exe" "" "$INSTDIR\droiddesk-gui.exe" 0

  ; Registry entries (Add/Remove Programs)
  WriteRegStr HKLM "Software\DroidDesk" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "DisplayName" "DroidDesk"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "Publisher" "Itamadersomajinc"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "DisplayIcon" "$INSTDIR\droiddesk-gui.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "Comments" "Display and control your Android device"
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "NoRepair" 1

  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $0 "0x%08X" $0
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk" "EstimatedSize" "$0"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\DroidDesk.lnk"
  RMDir /r "$SMPROGRAMS\DroidDesk"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DroidDesk"
  DeleteRegKey HKLM "Software\DroidDesk"
SectionEnd
