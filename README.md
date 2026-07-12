# Tandy-Deluxe-Bluetooth-Joystick
Convert your Tandy Deluxe or IBM PC Jr. Joystick to work as a Wireless Bluetooth Game Controller
![Before and After Bluetooth Conversion](Supporting%20Images/TDJ%20Before%20vs%20After.jpg)

## Parts Needed
- Tandy Deluxe Joystick or [IBM PCjr Joystick](https://www.ebay.com/itm/326563388981)
- [FireBeetle 2 ESP32-C6 IoT 4MB](https://www.dfrobot.com/product-2771.html)
- [Type-C Chassis 2 Pin Type-C Socket Connector Waterproof Jack](https://www.amazon.com/dp/B0C88S67Q7)
- [18500 Rechargeable Lithium Battery](https://ebay.io/m/TFQPhz)
- [Double Sided Tape](https://www.amazon.com/dp/B0B2P69ZB3)

## Configuring the ESP32 
## Joystick Modifications
- ### Removing the Joystick Cable
  So you want a bluetooth joystick?  That means no wires, so you need to remove that big ugly cable that connects the joystick to your computer.
  - Unscrew the bottom from the top of the joystick case to reveal the cable connection into the joystick.
    ![Before Cable Removal](Supporting%20Images/Joystick%20Cable%20to%20Remove.jpg)
  - You will need to unsolder all the wires that run directly from the cable to the various hardware contacts on the joystick, then remove the cable.  You can keep it for later if you ever decide to go back to a wired joystick.  (I saved mine for a future project where I am converting a single button Deluxe Joystick to a two button Deluxe Joystick.)
  
    The following reference image is showing the cable connections for an IBM PCjr Joystick.  A Tandy Deluxe Joystick will have the cable wired to slightly different locations.  But you still want to disconnect those locations so you can remove the cable.
    ![Connection Points to unsolder](Supporting%20Images/PCjr%20Wire%20Removal.jpg)

    If you are modifying an IBM PCjr Joystick, be sure to remove **both** red wire connections from the potentiometer lead in the diagram above, not just the wire running from the input cable. The section that covers wiring the ESP32 will explain how to connect the wiring to the ESP32.
    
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
  ![Before and After Bluetooth Conversion](Supporting%20Images/18500%20Battery%20Placement.jpg)

## Using Your new Joystick
- ### Bluetooth Pairing
- ### Battery Charging

## Wish List
Here are some opportunities to improve this project
- ### Charging LED Indicator
- ### ESP32 Reset button
- ### Sketch Loading using the USB Port
