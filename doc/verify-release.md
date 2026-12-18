# Verify release signatures

DroidDesk releases may be signed with an Authenticode certificate and publish
SHA-256 checksums alongside the release artifacts.

## Verify checksums

```bash
shasum -a 256 -c SHA256SUMS.txt
```

## Verify Windows Authenticode signatures

```powershell
Get-AuthenticodeSignature .\droiddesk.exe
Get-AuthenticodeSignature .\droiddesk-gui.exe
Get-AuthenticodeSignature .\DroidDesk-Setup-1.0.0.exe
```
