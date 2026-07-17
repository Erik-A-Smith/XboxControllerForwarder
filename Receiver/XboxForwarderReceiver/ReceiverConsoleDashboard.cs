using System.Net;

namespace XboxForwarderReceiver;

public sealed class ReceiverConsoleDashboard
{
    private const int AxisBarWidth = 36;

    public void Render(
        int port,
        bool virtualControllerConnected,
        bool timedOut,
        IPEndPoint? remoteEndPoint,
        XboxStatePacket? packet,
        string lastMessage)
    {
        Console.Clear();
        Console.WriteLine("Xbox Controller Forwarder - Receiver");
        Console.WriteLine(new string('-', 72));
        Console.WriteLine($"UDP Port: {port}");
        Console.WriteLine($"Remote:   {(remoteEndPoint is null ? "(waiting)" : remoteEndPoint)}");
        Console.WriteLine($"ViGEm:    {(virtualControllerConnected ? "connected" : "not connected")}");
        Console.WriteLine($"Stream:   {(timedOut ? "timeout - controller released" : packet.HasValue ? "receiving" : "waiting")}");
        Console.WriteLine($"Last:     {lastMessage}");
        Console.WriteLine(new string('-', 72));

        if (!packet.HasValue)
        {
            Console.WriteLine("Waiting for the first packet...");
            Console.WriteLine();
            Console.WriteLine("Press Ctrl+C to stop.");
            return;
        }

        var state = packet.Value;
        Console.WriteLine($"Sequence: {state.Sequence}");
        Console.WriteLine();
        RenderStick("Left Stick ", state.LeftStickX, state.LeftStickY);
        RenderStick("Right Stick", state.RightStickX, state.RightStickY);
        RenderTrigger("Left Trigger ", state.LeftTrigger);
        RenderTrigger("Right Trigger", state.RightTrigger);
        Console.WriteLine();
        RenderButtonGroup("Face Buttons", state.Buttons, new[]
        {
            (XboxButtons.A, "A"),
            (XboxButtons.B, "B"),
            (XboxButtons.X, "X"),
            (XboxButtons.Y, "Y")
        });
        RenderButtonGroup("Shoulders", state.Buttons, new[]
        {
            (XboxButtons.LeftBumper, "LB"),
            (XboxButtons.RightBumper, "RB")
        });
        RenderButtonGroup("Menu", state.Buttons, new[]
        {
            (XboxButtons.Back, "Back"),
            (XboxButtons.Start, "Start"),
            (XboxButtons.Guide, "Guide")
        });
        RenderButtonGroup("Stick Clicks", state.Buttons, new[]
        {
            (XboxButtons.LeftStick, "LS"),
            (XboxButtons.RightStick, "RS")
        });
        RenderButtonGroup("D-Pad", state.Buttons, new[]
        {
            (XboxButtons.DPadUp, "Up"),
            (XboxButtons.DPadDown, "Down"),
            (XboxButtons.DPadLeft, "Left"),
            (XboxButtons.DPadRight, "Right")
        });
        Console.WriteLine();
        Console.WriteLine($"Raw D-Pad: ({state.DPadX}, {state.DPadY})");
        Console.WriteLine();
        Console.WriteLine("Press Ctrl+C to stop.");
    }

    private static void RenderStick(string label, short x, short y)
    {
        Console.WriteLine(label);
        Console.WriteLine($"  X {x,7} {AxisBar(NormalizeAxis(x), AxisBarWidth)}");
        Console.WriteLine($"  Y {y,7} {AxisBar(NormalizeAxis(y), AxisBarWidth)}");
    }

    private static void RenderTrigger(string label, byte value)
    {
        Console.WriteLine($"{label}: {value,3} {AxisBar(value / 255.0, AxisBarWidth)}");
    }

    private static void RenderButtonGroup(string title, XboxButtons activeButtons, IEnumerable<(XboxButtons Button, string Label)> buttons)
    {
        var parts = buttons.Select(button => $"{button.Label} {Badge(activeButtons.HasFlag(button.Button))}");
        Console.WriteLine($"{title}: {string.Join("   ", parts)}");
    }

    private static string Badge(bool pressed)
    {
        return pressed ? "[*]" : "[ ]";
    }

    private static double NormalizeAxis(short value)
    {
        return value < 0 ? value / 32768.0 : value / 32767.0;
    }

    private static string AxisBar(double value, int width)
    {
        var clamped = Math.Clamp(value, -1.0, 1.0);
        var center = width / 2;
        var marker = Math.Clamp(center + (int)Math.Round(clamped * center), 0, width - 1);
        var chars = Enumerable.Repeat('-', width).ToArray();
        chars[center] = '|';
        chars[marker] = '#';
        return new string(chars);
    }
}
