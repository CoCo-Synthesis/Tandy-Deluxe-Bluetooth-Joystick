# Tandy-Deluxe-Bluetooth-Joystick
Convert your Tandy Deluxe or IBM PC Jr. Joystick to work as a Wireless Bluetooth Game Controller
![Before and After Bluetooth Conversion](Supporting%20Images/TDJ%20Before%20vs%20After.jpg)

## Parts Needed
- Tandy Deluxe Joystick or [IBM PCjr Joystick](https://www.ebay.com/itm/326563388981)
- [FireBeetle 2 ESP32-C6 IoT 4MB](https://www.dfrobot.com/product-2771.html)
- [Type-C Chassis 2 Pin Type-C Socket Connector Waterproof Jack](https://www.amazon.com/dp/B0C88S67Q7)
- [18500 Rechargeable Lithium Battery](https://ebay.io/m/TFQPhz)
- [Double Sided Tape](https://www.amazon.com/dp/B0B2P69ZB3)

## Configuring the FireBeetle 2 ESP32-C6 
  Installing [ESP32_BLE_Gamepad_PCB.ino](ESP32_BLE_Gamepad_PCB.ino) onto a FireBeetle 2 ESP32-C6
  
  What You'll Need:
  - FireBeetle 2 ESP32-C6
  - USB-C data cable (not a charge-only cable)
  - Windows PC
  
  ### Step 1 – Install Arduino IDE
  - Download the latest Arduino IDE 2.x from the [Arduino website](https://www.arduino.cc/en/software/).
  - Install it using the default options.
  - After installation, launch Arduino IDE.
  
  ### Step 2 – Install ESP32 Board Support
  - Arduino does not include ESP32 support by default.
  - In Arduino IDE:
    
    - File → Preferences
    
    - Locate:
    
      **Additional Boards Manager URLs**
    
    - Add:
    
      https://espressif.github.io/arduino-esp32/package_esp32_index.json
    
    - Click OK.
  
  ### Step 3 – Install the ESP32 Package
  - Select:
  
    **Tools → Board → Boards Manager**
  - Search for:
  
    **ESP32**
  - Install:
  
    **ESP32 by Espressif Systems**

    This download is fairly large and may take several minutes.
  
  ### Step 4 – Install the Required Library
  
  This sketch requires the BleGamepad library.
  
  - Select:
  
    **Sketch → Include Library → Manage Libraries**
  - Search for:
  
    **BleGamepad**
  - Install:
  
    **ESP32 BLE Gamepad by lemmingDev**
  
    Wait for the installation to complete.
  
  ### Step 5 – Connect the FireBeetle
  
  - Connect the FireBeetle to your computer using the USB-C cable.
  
  - Wait a few seconds for Windows to recognize the board.
  
  ### Step 6 – Select the Board
  
  - Select:
  
    **Tools → Board**
  
  - Choose:
  
    **DFRobot FireBeetle 2 ESP32-C6**
  
  If your version of the ESP32 package does not list that exact board, select:
  
  **ESP32C6 Dev Module**
  
  Both should work correctly.
  
  ### Step 7 – Select the COM Port
  
  - Select:
  
    **Tools → Port**
  
  - Choose the COM port assigned to the FireBeetle.
  
    - Example:
  
      **COM6**
  
    - If no COM port appears:
  
      Verify you are using a USB data cable.
      Disconnect and reconnect the board.
      Restart Arduino IDE.
  ### Step 8 – Verify Board Settings
  
  - The defaults are generally fine, but verify these settings:

    | **Setting** | **Value** |
    |:---|:---|
    | **USB CDC On Boot** | Enabled |
    | **Flash Size** | 4MB |
    | **Upload Speed** | 921600 (or Default) |
    | **Port** | _Your COM Port_ |

    Everything else can remain at its default value.
  
  ### Step 9 – Open the Sketch
  
  - Select:
  
    **File → Open**
  
  - Open:
  
    **[ESP32_BLE_Gamepad_PCB.ino](ESP32_BLE_Gamepad_PCB.ino)**
  
    Arduino will automatically open the sketch.
  
  ### Step 10 – Compile the Sketch
  
  - Click the Verify button (✓).
  
  - The IDE will compile the project.
  
  - If everything is installed correctly, compilation should complete without errors.
  
  - If you receive an error such as:
  
      **BleGamepad.h: No such file or directory**
  
    the BleGamepad library was not installed correctly.
  
  ### Step 11 – Upload the Sketch
  
  - Click the Upload button (→).
  
  - Arduino will:
  
    - Compile the sketch
    - Connect to the FireBeetle
    - Upload the firmware
    - Restart the board
  
  - When complete, you'll see:
  
    **Done uploading.**
  
    The program begins running immediately.
  
  ### Step 12 – Verify Operation
  
  - Once the sketch is running, the FireBeetle advertises itself over Bluetooth as:
  
    **Tandy Deluxe Joystick**



## Joystick Modifications
- ### Removing the Joystick Cable
  So you want a bluetooth joystick?  That means no wires, so you need to remove that big ugly cable that connects the joystick to your computer.
  - Unscrew the bottom from the top of the joystick case to reveal the cable connection into the joystick.
  
    ![Before Cable Removal](Supporting%20Images/Joystick%20Cable%20to%20Remove.jpg)
  - You will need to unsolder all the wires that run directly from the cable to the various hardware contacts on the joystick, then remove the cable.  You can keep it for later if you ever decide to go back to a wired joystick.  (I saved mine for a future project where I am converting a single button Deluxe Joystick to a two button Deluxe Joystick.)
  
    The following reference image is showing the cable connections on an IBM PCjr Joystick.  A Tandy Deluxe Joystick will have the cable wired to slightly different locations.  But you still want to disconnect those locations so you can remove the cable.
    
    ![Connection Points to unsolder](Supporting%20Images/PCjr%20Wire%20Removal.jpg)

    If you are modifying an IBM PCjr Joystick, be sure to remove **both** red wire connections from the potentiometer lead in the diagram above, not just the wire running from the input cable. The section that covers wiring the ESP32 will explain how to reconnect the wiring to the ESP32.
    
- ### Installing the USB Port
  - In order to install a USB Power Port that will be used to recharge the battery on the wireless joystick, we will be modifying the existing cutout on the joystick case that was used for the input cable. 
  
    ![Existing Joystick Cable Opening](Supporting%20Images/Existing%20Cable%20Opening.jpg)
  - Using a rectangular hand file, add a rectangular notch to the existing cable cutout.  The notch should be horizontally centered on the existing cutout, and should increase the height of the existing cutout so that the cutout is 12mm in total, and the extension notch should be 4 mm in width.
  
    ![Cable Opening Modified for USB Port](Supporting%20Images/USB%20Cutout%20Dimensions.png)
  - Trim off one of the locking fingers on the USB Power Port Connector as shown.
  
    ![Modified USB Power Port Connector](Supporting%20Images/USB%20Power%20Port%20Connector%20clipped.jpg)
  - The USB Power Port Connector should now fit snuggly into the modified port hole you created.  The side of the connector that no longer has the locking finger should be on the open end of the hole, while the side with the locking finger helps keep the port snug against the rectangular portion of the port hole.
  
    ![USB Power Port Installed](Supporting%20Images/USB%20Port%20Installed.jpg)
- ### Wiring the Joystick, USB Port and Battery to the ESP32
  Below is the wiring diagram that shows you how the wiring of all the components connect to each other and the ESP32 Firebeetle 2.0.  (Your wire colors may vary.)
  
  ![Wiring Diagram](Supporting%20Images/Wiring%20Diagram%20sideways%20-%20with%20connections%20drawn.png)
- ### Securing the ESP32
  Secure your wired ESP32 in the location indicated in the image below.  I used a piece of double sided tape to secure the ESP32 to the side of the case.
  
  ![Before and After Bluetooth Conversion](Supporting%20Images/ESP%20Board%20Placement.jpg)
- ### Installing the Battery
  Secure the 18500 Battery to the location indicated in the image below.  I used a piece of double sided tape to secure the battery to the corner of the case.  You want it as far into the corner as possible.  I also used some transparent tape to secure the battery wires  to the case so that they don't interfere with the Joystick internals.

  There are different ways to secure the wiring to the battery.  You can find 18500s that have leads, some that already have wires that terminate to a plug that may fit the ESP, and some that are flat on both the + and - terminal tops. One option is to solder the wiring to small electroconductive magnets that can stick to the flat sides of the battery.  You can also solder directly to the battery, but that can be tricky unless you have a battery that has leads for the terminals. Whatever option you go with, just be mindful not to mix your positive and negative when you connect it to the ESP, as that can quickly heat things up... with negative consequences.

  In the photo below, I soldered the wire directly to the + terminal button, but used the magnet method for the negative terminal top.  The magnet method works best on a flat top, not so well on a button top.
  
  ![Before and After Bluetooth Conversion](Supporting%20Images/18500%20Battery%20Placement.jpg)

## Using Your new Joystick
- ### Bluetooth Pairing
  On Windows:
  
  - Open Settings.
  - Select Bluetooth & devices.
  - Turn Bluetooth on (if it isn't already).
  - Click Add device.
  - Select Bluetooth.
  - Choose **Tandy Deluxe Joystick** from the list.
  - Complete the pairing process.
  
  Once paired, Windows should recognize it as a Bluetooth game controller.

- ### Battery Charging
  Use the USB C port on the Joystick to keep the battery charged when not in use. When the battery is charging you should be able to see a red LED glow from inside the joystick when you look into the Y axis adjustment wheel. 
  
  If the indicator does not immediately light up, it could simply mean that the battery has a sufficient charge at the moment.
  
  ![Charging Indicator](Supporting%20Images/Charging%20Indicator.jpg)

## Wish List
Here are some opportunities to improve this project
- ### Charging LED Indicator - 
  An LED indicator that is visible on the surface of the joystick, instead of inside the joystick.
- ### ESP32 Reset button - 
  A way to press the reset button on the ESP32 without having to open the case.
- ### Sketch Loading using the USB Port - 
  Install a USB port that can handle both power and data so that it can be used to update the ESP without opening the joystick case.
