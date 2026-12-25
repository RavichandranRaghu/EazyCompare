# Security

## Report a problem

**Do not open a public issue.** Use the private form: [Report a vulnerability](https://github.com/RavichandranRaghu/EazyCompare/security/advisories/new).

Please include:

- the Eazy Compare and Windows versions
- the steps, and a small sample file if one is needed
- what an attacker could do with it

We will answer there, agree on a date to publish the details, and credit you if you wish. This is a volunteer project, so there is no guaranteed response time and no reward.

## Supported versions

Only the newest finished version and the newest [beta](Docs/VERSIONS.md#beta-versions) get security fixes.

## Problems in WinMerge or a bundled program

If the problem is also in WinMerge, please tell the [WinMerge project](https://github.com/WinMerge/winmerge) as well. Bundled programs are listed in [NOTICE.md](NOTICE.md).

## Checking a download

Each version comes with `SHA256.txt`, which lists all its installers and ZIPs. Compare the line of your file with the result of this command, with the name of your file:

```powershell
Get-FileHash .\EazyCompare-1.0.0-x64-Setup.exe
```

Download Eazy Compare only from this repository. The packages are not digitally signed yet, so Windows may show a warning.
