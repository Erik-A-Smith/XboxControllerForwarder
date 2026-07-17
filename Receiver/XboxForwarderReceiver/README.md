# Xbox Forwarder Receiver

Windows receiver for Xbox Controller Forwarder.

It listens for UDP packets from the Linux sender, decodes the controller state, and updates a ViGEmBus virtual Xbox 360 controller.

This receiver depends on ViGEmBus but does not bundle it. Install ViGEmBus separately before running the receiver.

## Requirements

- Windows x64
- ViGEmBus installed and running
- .NET 8 SDK/runtime, unless using a published self-contained `.exe`
- Inbound UDP allowed for the receiver port, default `26760`

## Development Run

```powershell
dotnet restore
dotnet run -- --port 26760
```

Silent mode:

```powershell
dotnet run -- --port 26760 --silent
```

## Built DLL

```powershell
dotnet build
dotnet .\bin\Debug\net8.0\XboxForwarderReceiver.dll --port 26760
```

## Published EXE

From the repository root on Linux:

```bash
./Receiver/PublishWindowsReceiver.sh
```

Silent-by-default executable:

```bash
./Receiver/PublishWindowsReceiverSilent.sh
```

Copy the output folder to Windows:

```text
dist/windows-receiver/
```

Run:

```powershell
.\XboxForwarderReceiver.exe --port 26760
```

Silent build:

```powershell
.\XboxForwarderReceiverSilent.exe --port 26760
```

## Behavior

- Creates one virtual Xbox 360 controller on startup.
- Applies each valid packet to the virtual controller.
- Shows a live terminal dashboard unless `--silent` is passed.
- Releases all virtual inputs if packets stop for about 250 ms.
- Releases all virtual inputs on shutdown.
