# Privileged broker and sandboxed worker

This console sample demonstrates a small broker/worker security boundary:

- The broker creates a temporary AppContainer profile with no capabilities.
- The executable is copied into the AppContainer's private data folder and
  launched there as the worker.
- The worker receives only two explicitly inherited anonymous-pipe handles.
- Creation-time policies prohibit dynamic code, disable legacy extension
  points, and prevent child-process creation.
- A job object limits the worker tree to one process and terminates it if the
  broker exits.
- The worker cannot directly open a broker-owned file in the broker's temp
  directory.
- The worker can request one semantic operation, `ReadGreeting`, over the
  private IPC channel. The broker performs that operation through its existing
  file handle and returns the result.

The broker is "privileged" relative to the worker. It does not require
elevation and does not run as an administrator.

## Build and run

From a Developer PowerShell for Visual Studio:

```powershell
msbuild .\src\PrivilegedBrokerWorker\PrivilegedBrokerWorker.vcxproj '/p:Configuration=Debug;Platform=x64'
.\src\PrivilegedBrokerWorker\x64\Debug\PrivilegedBrokerWorker.exe
```

Expected output resembles:

```text
Broker PID 1000 launched AppContainer worker PID 2000.
Worker token: AppContainer=yes, integrity RID=0x1000, capabilities=none.
Direct worker access to the broker's temp file was denied (ERROR_ACCESS_DENIED).
Broker serviced the fixed ReadGreeting operation: Broker-owned value generated for worker PID isolation demo.
Worker exited successfully; temporary profile removed.
```

The sample creates a uniquely named AppContainer profile and deletes it after
the worker exits. If the broker is forcibly terminated before cleanup, its
temporary profile may remain and can be removed with
`DeleteAppContainerProfile` or the corresponding Windows profile-management
tooling.

## Source layout

`main.cpp` imports the C++20 module `PrivilegedBrokerWorker`, whose only
export is `PrivilegedBrokerWorker::RunApplication`. The `Broker` and `Worker`
partitions implement the two modes and share the `Pipe` and `Protocol`
partitions. `WorkerProcess` configures and launches the worker, `Sandbox`
checks its token, and `AppContainerProfile` manages the temporary profile.
The remaining partitions provide error handling, handle ownership, and the
Win32 SDK bindings.

## Security properties being demonstrated

The anonymous-pipe handles are capabilities: the worker can use them because
the broker explicitly granted them during process creation. The broker does
not expose an arbitrary file-open operation or accept a path from the worker.
It recognizes a small, ordered protocol and performs only the predefined
`ReadGreeting` operation.

The AppContainer has no declared network, device, or user-data capabilities.
It can still execute Windows system code and access its own isolated profile
storage. "No capabilities" therefore does not mean that the process literally
has no operating-system access.

## Production gaps

This is an experiment rather than a production sandbox:

- A production design would normally use separate broker and worker binaries,
  sign them, and apply an App Control policy.
- A real protocol needs explicit serialization, bounded message sizes,
  compatibility handling, timeouts, cancellation, rate limits, and fuzzing.
- A long-lived or externally reachable IPC endpoint must authenticate clients.
  This sample instead uses private handles inherited directly by the one worker.
- Brokers should split unrelated authorities and avoid accepting generic
  filesystem paths, registry paths, commands, or network destinations.
- The broker and any watchdog should have independent logging and monitoring.
- AppContainer compatibility and the required capabilities must be tested
  against the actual worker workload.

See also:

- [AppContainer isolation](https://learn.microsoft.com/windows/win32/secauthz/appcontainer-isolation)
- [CreateAppContainerProfile](https://learn.microsoft.com/windows/win32/api/userenv/nf-userenv-createappcontainerprofile)
- [UpdateProcThreadAttribute](https://learn.microsoft.com/windows/win32/api/processthreadsapi/nf-processthreadsapi-updateprocthreadattribute)
