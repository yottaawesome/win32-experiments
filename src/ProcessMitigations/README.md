# Process mitigations

This console sample demonstrates three complementary Windows process mitigations:

- **Control Flow Guard (CFG):** the project is compiled and linked with `/guard:cf`. The process also enables strict CFG, which rejects executable DLLs that were not built with CFG.
- **Binary signature policy:** only images signed by Microsoft, the Microsoft Store, or WHQL may subsequently be mapped into the process.
- **Dynamic code policy:** the process cannot allocate executable memory or change writable memory to executable memory.

The sample reads the effective policies back with `GetProcessMitigationPolicy`, verifies that executable-memory operations are blocked, loads a Microsoft-signed DLL from System32, and performs an indirect call protected by CFG.

## Build and run

From a Developer PowerShell for Visual Studio:

```powershell
msbuild .\src\ProcessMitigations\ProcessMitigations.vcxproj '/p:Configuration=Debug;Platform=x64'
.\src\ProcessMitigations\x64\Debug\ProcessMitigations.exe
```

To see whether the signature policy permits a particular DLL, provide an absolute path:

```powershell
.\src\ProcessMitigations\x64\Debug\ProcessMitigations.exe --try-load C:\full\path\Example.dll
```

An unsigned DLL or a DLL signed only with an ordinary third-party Authenticode certificate should normally fail with error 577 (`ERROR_INVALID_IMAGE_HASH`). A load can also fail for unrelated reasons such as architecture mismatch or missing dependencies.

Verify the executable's CFG metadata with:

```powershell
dumpbin /headers /loadconfig .\src\ProcessMitigations\x64\Debug\ProcessMitigations.exe
```

Look for `Guard`, `CF Instrumented`, and `FID table present`.

## Important compatibility and deployment notes

These policies are deliberately strict. They are unsuitable for a process that needs a JIT compiler, runtime-generated thunks, third-party plug-ins, non-CFG DLLs, injected accessibility components, profilers, or similar instrumentation. Debuggers and endpoint-security tools can also affect the result.

The signature policy does **not** provide an allowlist for your own signing certificate. Use [App Control for Business](https://learn.microsoft.com/windows/security/application-security/application-control/app-control-for-business/) when an organization-specific publisher or file policy is required.

A process that applies mitigations to itself has already loaded its executable, imports, and C/C++ runtime. A security-sensitive application can obtain earlier and stronger enforcement by having a small launcher or broker create its worker process with `PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY`.

## Security scope and important gaps

Together, these mitigations substantially increase the difficulty of turning a memory-corruption vulnerability into reliable arbitrary code execution. They are post-exploitation barriers, however, and do not fix the original vulnerability or make a process a complete security boundary.

- **Self-applied policies start after process initialization.** The main executable, imported DLLs, and C/C++ runtime are loaded before `wmain`. Apply policies during process creation when those earlier loads are part of the threat model.
- **CFG is not complete control-flow integrity.** It primarily validates indirect calls. An attacker may reuse valid CFG targets, use return-oriented or jump-oriented programming, or perform a data-only attack. Hardware-enforced stack protection (CET shadow stacks) provides additional return-address protection.
- **Dynamic-code restrictions do not prevent code reuse.** They stop new executable memory and executable-page modification, but an attacker may still invoke existing code or corrupt security-sensitive data.
- **Signature policy trusts signing categories, not application intent.** A permitted Microsoft, Store, or WHQL image may still contain a vulnerability or be loaded from an unintended location. The policy does not validate scripts, configuration, document content, or other non-image data.
- **The process keeps its existing authority.** A compromise still exposes everything available through the process token, including accessible files, network resources, handles, and in-memory secrets.
- **Do not assume child processes have equivalent protection.** Configure and verify the required mitigations for every process in the application architecture.
- **Compatibility failures can be environment-specific.** Test with supported accessibility software, endpoint security, debuggers, profilers, overlays, plug-ins, and deployment configurations before enforcement.

## Suggestions for stronger coverage

Use these mitigations as one layer in a broader design:

- Apply mitigations at creation time with `PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY`, especially for processes that parse untrusted content.
- Separate privileged operations into a small broker and handle untrusted input in an AppContainer or restricted-token worker with narrowly defined IPC.
- Run with the least privileges possible and minimize inherited handles, filesystem access, network access, and secrets held in memory.
- Enable applicable compiler and platform protections such as DEP, ASLR, `/GS`, CFG, CET compatibility, and `/guard:ehcont`.
- Use safe DLL loading, image-load restrictions, disabled legacy extension points, and child-process restrictions where the application's behavior permits them.
- Continue normal vulnerability prevention: strict input validation, fuzzing, code review, dependency updates, and prompt security patching.
- Protect the software supply chain with secure build and update signing, controlled release infrastructure, and rollback protection.
- Use audit modes and representative compatibility testing before enforcing additional mitigations across deployed systems.

## Further reading

- [SetProcessMitigationPolicy](https://learn.microsoft.com/windows/win32/api/processthreadsapi/nf-processthreadsapi-setprocessmitigationpolicy)
- [PROCESS_MITIGATION_DYNAMIC_CODE_POLICY](https://learn.microsoft.com/windows/win32/api/winnt/ns-winnt-process_mitigation_dynamic_code_policy)
- [PROCESS_MITIGATION_BINARY_SIGNATURE_POLICY](https://learn.microsoft.com/windows/win32/api/winnt/ns-winnt-process_mitigation_binary_signature_policy)
- [PROCESS_MITIGATION_CONTROL_FLOW_GUARD_POLICY](https://learn.microsoft.com/windows/win32/api/winnt/ns-winnt-process_mitigation_control_flow_guard_policy)
- [Control Flow Guard](https://learn.microsoft.com/windows/win32/secbp/control-flow-guard)
- [UpdateProcThreadAttribute](https://learn.microsoft.com/windows/win32/api/processthreadsapi/nf-processthreadsapi-updateprocthreadattribute)
- [AppContainer isolation](https://learn.microsoft.com/windows/win32/secauthz/appcontainer-isolation)
- [Dynamic-link library security](https://learn.microsoft.com/windows/win32/dlls/dynamic-link-library-security)
- [Exploit protection reference](https://learn.microsoft.com/defender-endpoint/exploit-protection-reference)
