using XboxForwarderReceiver;

var options = Options.Parse(args);
using var receiver = new UdpPacketReceiver(options.Port);
using var virtualController = new VirtualXboxController();
using var cancellation = new CancellationTokenSource();
var dashboard = new ReceiverConsoleDashboard();

Console.CancelKeyPress += (_, eventArgs) =>
{
    eventArgs.Cancel = true;
    cancellation.Cancel();
};

uint? previousSequence = null;
var lastPacketAt = DateTimeOffset.MinValue;
var timedOut = false;
var lastPacket = (XboxStatePacket?)null;
var lastRemoteEndPoint = (System.Net.IPEndPoint?)null;
var lastMessage = "Waiting for packets.";
var timeoutTask = MonitorTimeoutAsync(
    virtualController,
    () => lastPacketAt,
    () => timedOut,
    value =>
    {
        timedOut = value;
        if (value)
        {
            lastMessage = "Packet timeout. Released virtual controller state.";
            if (!options.Silent)
            {
                dashboard.Render(options.Port, true, timedOut, lastRemoteEndPoint, lastPacket, lastMessage);
            }
        }
    },
    cancellation.Token);
if (!options.Silent)
{
    dashboard.Render(options.Port, true, timedOut, lastRemoteEndPoint, lastPacket, lastMessage);
}

try
{
    while (!cancellation.IsCancellationRequested)
    {
        var result = await receiver.ReceiveAsync(cancellation.Token);
        if (!Protocol.TryParse(result.Buffer, out var packet, out var error))
        {
            lastRemoteEndPoint = result.RemoteEndPoint;
            lastMessage = $"Ignoring packet: {error}";
            if (!options.Silent)
            {
                dashboard.Render(options.Port, true, timedOut, lastRemoteEndPoint, lastPacket, lastMessage);
            }
            continue;
        }

        var gap = string.Empty;
        if (previousSequence.HasValue && packet.Sequence != previousSequence.Value + 1)
        {
            gap = $" gap={packet.Sequence - previousSequence.Value - 1}";
        }

        previousSequence = packet.Sequence;
        lastPacketAt = DateTimeOffset.UtcNow;
        lastPacket = packet;
        lastRemoteEndPoint = result.RemoteEndPoint;

        if (timedOut)
        {
            timedOut = false;
            lastMessage = "Packet stream recovered.";
        }
        else
        {
            lastMessage = gap.Length == 0 ? "Receiving packets." : $"Sequence{gap}.";
        }

        virtualController.Apply(packet);
        if (!options.Silent)
        {
            dashboard.Render(options.Port, true, timedOut, lastRemoteEndPoint, lastPacket, lastMessage);
        }
    }
}
catch (OperationCanceledException)
{
}
finally
{
    cancellation.Cancel();
    virtualController.ReleaseAll();

    try
    {
        await timeoutTask;
    }
    catch (OperationCanceledException)
    {
    }
}

static async Task MonitorTimeoutAsync(
    VirtualXboxController controller,
    Func<DateTimeOffset> getLastPacketAt,
    Func<bool> getTimedOut,
    Action<bool> setTimedOut,
    CancellationToken cancellationToken)
{
    var timeout = TimeSpan.FromMilliseconds(250);

    while (!cancellationToken.IsCancellationRequested)
    {
        await Task.Delay(50, cancellationToken);

        var lastPacketAt = getLastPacketAt();
        if (lastPacketAt == DateTimeOffset.MinValue || getTimedOut())
        {
            continue;
        }

        if (DateTimeOffset.UtcNow - lastPacketAt <= timeout)
        {
            continue;
        }

        controller.ReleaseAll();
        setTimedOut(true);
    }
}

internal sealed record Options(int Port, bool Silent)
{
    public static Options Parse(string[] args)
    {
        var port = 26760;
#if SILENT_DEFAULT
        var silent = true;
#else
        var silent = false;
#endif

        for (var index = 0; index < args.Length; index++)
        {
            switch (args[index])
            {
                case "--port" when index + 1 < args.Length:
                    port = ParsePort(args[++index]);
                    break;
                case "--silent":
                    silent = true;
                    break;
                case "--help":
                case "-h":
                    PrintUsage();
                    Environment.Exit(0);
                    break;
                default:
                    throw new ArgumentException($"Unknown or incomplete argument: {args[index]}");
            }
        }

        return new Options(port, silent);
    }

    private static int ParsePort(string value)
    {
        if (!int.TryParse(value, out var port) || port <= 0 || port > 65535)
        {
            throw new ArgumentException("Port must be between 1 and 65535.");
        }

        return port;
    }

    private static void PrintUsage()
    {
        Console.WriteLine("Usage: XboxForwarderReceiver [--port 26760] [--silent]");
    }
}
