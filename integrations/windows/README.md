# Original Xbox controllers on Windows

An original Xbox controller measures the pressure of A, B, X, Y, black and white,
but Windows has no driver for it. This sets up WinUSB, a driver that comes with
Windows and lets a program talk to the controller directly.

1. Plug the controller in with an adapter from the Xbox plug to USB.
2. Put both `install-xbox-driver` files in one folder. Right-click
   `install-xbox-driver.bat` and choose **Run as administrator**. You need to be
   online.
3. Restart the PC, then open **Test controller** in NetCart Desktop.

**Not tried on a real PC with a real controller yet.** If it finds no
controller or fails, the by-hand way is `install drivers.bat` in the `x64` folder
of [Xb2XInput](https://github.com/emoose/Xb2XInput/releases).

**Do not run Xb2XInput.exe at the same time.** It holds the controller and turns
it into an Xbox 360 pad, which has no button pressure. Without it, other games
do not see the controller.

**To undo it:** in Device Manager, right-click the controller, choose **Uninstall
device**, and tick the box that removes the driver.

## Whose work this is

The scripts here are part of this project (MIT). They install with
`wdi-simple.exe` from [libwdi](https://github.com/pbatard/libwdi) by Pete Batard
(LGPL-3.0). It is not in this repository: the script downloads it from one fixed
version of [Xb2XInput](https://github.com/emoose/Xb2XInput) by emoose and refuses
any other file. The way to do it comes from Xb2XInput.
libwdi signs the driver package on your PC and adds that certificate to the ones
Windows trusts there.
