using System.Buffers.Binary;
using System.Text;

namespace XboxForwarderReceiver;

[Flags]
public enum XboxButtons : uint
{
    None = 0,
    DPadUp = 1u << 0,
    DPadDown = 1u << 1,
    DPadLeft = 1u << 2,
    DPadRight = 1u << 3,
    Start = 1u << 4,
    Back = 1u << 5,
    LeftStick = 1u << 6,
    RightStick = 1u << 7,
    LeftBumper = 1u << 8,
    RightBumper = 1u << 9,
    Guide = 1u << 10,
    A = 1u << 12,
    B = 1u << 13,
    X = 1u << 14,
    Y = 1u << 15
}

public readonly record struct XboxStatePacket(
    uint Magic,
    ushort Version,
    ushort Size,
    uint Sequence,
    XboxButtons Buttons,
    short LeftStickX,
    short LeftStickY,
    short RightStickX,
    short RightStickY,
    byte LeftTrigger,
    byte RightTrigger,
    sbyte DPadX,
    sbyte DPadY);

public static class Protocol
{
    public const uint Magic = 0x58465031; // XFP1
    public const ushort Version = 1;
    public const ushort PacketSize = 34;

    public static bool TryParse(ReadOnlySpan<byte> data, out XboxStatePacket packet, out string error)
    {
        packet = default;
        error = string.Empty;

        if (data.Length != PacketSize)
        {
            error = $"unexpected size {data.Length}";
            return false;
        }

        var magic = BinaryPrimitives.ReadUInt32LittleEndian(data[0..4]);
        var version = BinaryPrimitives.ReadUInt16LittleEndian(data[4..6]);
        var size = BinaryPrimitives.ReadUInt16LittleEndian(data[6..8]);

        if (magic != Magic)
        {
            error = $"bad magic 0x{magic:X8}";
            return false;
        }

        if (version != Version)
        {
            error = $"unsupported version {version}";
            return false;
        }

        if (size != PacketSize)
        {
            error = $"bad packet size field {size}";
            return false;
        }

        packet = new XboxStatePacket(
            magic,
            version,
            size,
            BinaryPrimitives.ReadUInt32LittleEndian(data[8..12]),
            (XboxButtons)BinaryPrimitives.ReadUInt32LittleEndian(data[12..16]),
            BinaryPrimitives.ReadInt16LittleEndian(data[16..18]),
            BinaryPrimitives.ReadInt16LittleEndian(data[18..20]),
            BinaryPrimitives.ReadInt16LittleEndian(data[20..22]),
            BinaryPrimitives.ReadInt16LittleEndian(data[22..24]),
            data[24],
            data[25],
            unchecked((sbyte)data[26]),
            unchecked((sbyte)data[27]));

        return true;
    }

    public static string FormatButtons(XboxButtons buttons)
    {
        if (buttons == XboxButtons.None)
        {
            return "(none)";
        }

        var builder = new StringBuilder();
        AppendIfSet(builder, buttons, XboxButtons.A, "A");
        AppendIfSet(builder, buttons, XboxButtons.B, "B");
        AppendIfSet(builder, buttons, XboxButtons.X, "X");
        AppendIfSet(builder, buttons, XboxButtons.Y, "Y");
        AppendIfSet(builder, buttons, XboxButtons.LeftBumper, "LB");
        AppendIfSet(builder, buttons, XboxButtons.RightBumper, "RB");
        AppendIfSet(builder, buttons, XboxButtons.Back, "Back");
        AppendIfSet(builder, buttons, XboxButtons.Start, "Start");
        AppendIfSet(builder, buttons, XboxButtons.Guide, "Guide");
        AppendIfSet(builder, buttons, XboxButtons.LeftStick, "LS");
        AppendIfSet(builder, buttons, XboxButtons.RightStick, "RS");
        AppendIfSet(builder, buttons, XboxButtons.DPadUp, "DPadUp");
        AppendIfSet(builder, buttons, XboxButtons.DPadDown, "DPadDown");
        AppendIfSet(builder, buttons, XboxButtons.DPadLeft, "DPadLeft");
        AppendIfSet(builder, buttons, XboxButtons.DPadRight, "DPadRight");

        return builder.ToString();
    }

    private static void AppendIfSet(StringBuilder builder, XboxButtons buttons, XboxButtons flag, string label)
    {
        if (!buttons.HasFlag(flag))
        {
            return;
        }

        if (builder.Length > 0)
        {
            builder.Append(", ");
        }

        builder.Append(label);
    }
}
