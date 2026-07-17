using Nefarius.ViGEm.Client;
using Nefarius.ViGEm.Client.Targets;
using Nefarius.ViGEm.Client.Targets.Xbox360;

namespace XboxForwarderReceiver;

public sealed class VirtualXboxController : IDisposable
{
    private static readonly Xbox360Button[] AllButtons =
    {
        Xbox360Button.Up,
        Xbox360Button.Down,
        Xbox360Button.Left,
        Xbox360Button.Right,
        Xbox360Button.Start,
        Xbox360Button.Back,
        Xbox360Button.LeftThumb,
        Xbox360Button.RightThumb,
        Xbox360Button.LeftShoulder,
        Xbox360Button.RightShoulder,
        Xbox360Button.Guide,
        Xbox360Button.A,
        Xbox360Button.B,
        Xbox360Button.X,
        Xbox360Button.Y
    };

    private readonly ViGEmClient _client;
    private readonly IXbox360Controller _controller;
    private bool _disposed;

    public VirtualXboxController()
    {
        _client = new ViGEmClient();
        _controller = _client.CreateXbox360Controller();
        _controller.Connect();
        ReleaseAll();
    }

    public void Apply(XboxStatePacket packet)
    {
        SetButton(Xbox360Button.Up, packet.Buttons.HasFlag(XboxButtons.DPadUp));
        SetButton(Xbox360Button.Down, packet.Buttons.HasFlag(XboxButtons.DPadDown));
        SetButton(Xbox360Button.Left, packet.Buttons.HasFlag(XboxButtons.DPadLeft));
        SetButton(Xbox360Button.Right, packet.Buttons.HasFlag(XboxButtons.DPadRight));
        SetButton(Xbox360Button.Start, packet.Buttons.HasFlag(XboxButtons.Start));
        SetButton(Xbox360Button.Back, packet.Buttons.HasFlag(XboxButtons.Back));
        SetButton(Xbox360Button.LeftThumb, packet.Buttons.HasFlag(XboxButtons.LeftStick));
        SetButton(Xbox360Button.RightThumb, packet.Buttons.HasFlag(XboxButtons.RightStick));
        SetButton(Xbox360Button.LeftShoulder, packet.Buttons.HasFlag(XboxButtons.LeftBumper));
        SetButton(Xbox360Button.RightShoulder, packet.Buttons.HasFlag(XboxButtons.RightBumper));
        SetButton(Xbox360Button.Guide, packet.Buttons.HasFlag(XboxButtons.Guide));
        SetButton(Xbox360Button.A, packet.Buttons.HasFlag(XboxButtons.A));
        SetButton(Xbox360Button.B, packet.Buttons.HasFlag(XboxButtons.B));
        SetButton(Xbox360Button.X, packet.Buttons.HasFlag(XboxButtons.X));
        SetButton(Xbox360Button.Y, packet.Buttons.HasFlag(XboxButtons.Y));

        _controller.SetAxisValue(Xbox360Axis.LeftThumbX, packet.LeftStickX);
        _controller.SetAxisValue(Xbox360Axis.LeftThumbY, InvertYAxis(packet.LeftStickY));
        _controller.SetAxisValue(Xbox360Axis.RightThumbX, packet.RightStickX);
        _controller.SetAxisValue(Xbox360Axis.RightThumbY, InvertYAxis(packet.RightStickY));
        _controller.SetSliderValue(Xbox360Slider.LeftTrigger, packet.LeftTrigger);
        _controller.SetSliderValue(Xbox360Slider.RightTrigger, packet.RightTrigger);
        _controller.SubmitReport();
    }

    public void ReleaseAll()
    {
        foreach (var button in AllButtons)
        {
            SetButton(button, false);
        }

        _controller.SetAxisValue(Xbox360Axis.LeftThumbX, 0);
        _controller.SetAxisValue(Xbox360Axis.LeftThumbY, 0);
        _controller.SetAxisValue(Xbox360Axis.RightThumbX, 0);
        _controller.SetAxisValue(Xbox360Axis.RightThumbY, 0);
        _controller.SetSliderValue(Xbox360Slider.LeftTrigger, 0);
        _controller.SetSliderValue(Xbox360Slider.RightTrigger, 0);
        _controller.SubmitReport();
    }

    public void Dispose()
    {
        if (_disposed)
        {
            return;
        }

        ReleaseAll();
        _controller.Disconnect();
        _client.Dispose();
        _disposed = true;
    }

    private void SetButton(Xbox360Button button, bool pressed)
    {
        _controller.SetButtonState(button, pressed);
    }

    private static short InvertYAxis(short value)
    {
        return value == short.MinValue ? short.MaxValue : (short)-value;
    }
}
