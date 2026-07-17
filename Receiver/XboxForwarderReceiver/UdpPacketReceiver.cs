using System.Net;
using System.Net.Sockets;

namespace XboxForwarderReceiver;

public sealed class UdpPacketReceiver : IDisposable
{
    private readonly UdpClient _client;

    public UdpPacketReceiver(int port)
    {
        _client = new UdpClient(new IPEndPoint(IPAddress.Any, port));
    }

    public async Task<UdpReceiveResult> ReceiveAsync(CancellationToken cancellationToken)
    {
        return await _client.ReceiveAsync(cancellationToken);
    }

    public void Dispose()
    {
        _client.Dispose();
    }
}
